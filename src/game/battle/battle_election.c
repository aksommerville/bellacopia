/* battle_election.c
 * Stuff a ballot box against Mayor Cat, with help from your endorsers.
 */

#include "game/bellacopia.h"

#define PLAYER_LIMIT 8
#define MAYOR_PERIOD      0.700
#define PERIOD_FUZZ       1.125 /* >1. */
#define ARM_TIME          0.250
#define BALLOT_LIMIT 32
#define BALLOT_TIME 0.500
#define BALLOT_HEIGHT 50.0
#define SPINNER_DT_MIN 3.500
#define SPINNER_DT_MAX 3.500
#define SPINNER_RANGE_MIN 1.200
#define SPINNER_RANGE_MAX 1.200
#define SCORE_LIMIT 100

struct battle_election {
  struct battle hdr;
  int choice;
  int scorev[2];
  
  /* Unlike most battles, our (playerv) includes others, the endorsers.
   */
  struct player {
    int who; // My index in this list.
    int party; // 0,1 = left,right
    int human; // 0 for CPU partisan, >0 for the input index, or <0 for CPU endorsers.
    double skill; // 0..1, reverse of each other.
    int dstx,dsty;
    uint8_t tileid;
    uint8_t xform;
    double periodlo,periodhi; // CPU only.
    double throwclock; // CPU only, counts down.
    int pvinput; // Human only.
    double armclock; // Counts down while showing arm in the air.
    double spinnert; // Radians. Only relevant for (human>=0).
    double spinnerdt; // Rad/sec. ''
    double spinnerrange; // Radians.
    double spinnerhighlight;
    uint32_t color;
    uint32_t highlight;
    int reportc; // Human players, we'll show how many votes they cast at the end of each cycle.
    double reportclock; // ...fading out.
    int report_collect;
  } playerv[PLAYER_LIMIT];
  int playerc;
  
  struct ballot {
    double startx,starty;
    double ttl;
    int party;
  } ballotv[BALLOT_LIMIT];
  int ballotc;
};

#define BATTLE ((struct battle_election*)battle)

/* Delete.
 */
 
static void _election_del(struct battle *battle) {
}

/* Count members of a party.
 */
 
static int election_count_party(const struct battle *battle,int party) {
  const struct player *player=BATTLE->playerv;
  int i=BATTLE->playerc,c=0;
  for (;i-->0;player++) if (player->party==party) c++;
  return c;
}

/* Init player.
 */
 
static struct player *player_add(struct battle *battle,int human,int face,int party,double skill) {
  if (BATTLE->playerc>=PLAYER_LIMIT) return 0;
  struct player *player=BATTLE->playerv+BATTLE->playerc++;
  player->who=BATTLE->playerc-1;
  player->skill=skill;
  player->report_collect=-1;
  
  if (player->party=party) { // Right.
    player->dstx=(FBW*2)/3;
    player->dsty=120;
    player->xform=EGG_XFORM_XREV;
  } else { // Left.
    player->dstx=FBW/3;
    player->dsty=120;
  }
  
  player->human=human;
  if (player->human>0) { // Human.
    player->periodlo=1.0; // Won't be used, just don't let it be zero.
  } else if (player->human<0) { // Endorser.
    player->periodlo=1.0; // Will get overwritten after.
    switch (election_count_party(battle,party)) { // Me and the Principal both count, so the minimum is 2.
      case 2: player->dstx-=20; player->dsty-=10; break;
      case 3: player->dstx+=20; player->dsty-=10; break;
      case 4:                   player->dsty-=20; break;
      case 5: player->dstx-=20; player->dsty+=10; break;
      case 6: player->dstx+=20; player->dsty+=10; break;
      case 7:                   player->dsty+=20; break;
    }
  } else { // CPU player.
    player->periodlo=MAYOR_PERIOD;
  }
  player->periodhi=player->periodlo*PERIOD_FUZZ;
  player->periodlo/=PERIOD_FUZZ;
  player->throwclock=((rand()&0xffff)*player->periodhi)/65535.0; // Random phase.
  player->pvinput=EGG_BTN_SOUTH;
  player->spinnert=((rand()&0xffff)*M_PI*2.0)/65535.0; // Random phase.
  player->spinnerdt=SPINNER_DT_MAX*(1.0-player->skill)+SPINNER_DT_MIN*player->skill;
  player->spinnerrange=SPINNER_RANGE_MIN*player->skill+SPINNER_RANGE_MAX*(1.0-player->skill);
  
  player->color=0x808080ff;
  switch (face) {
    case NS_face_dot: player->tileid=0x00; player->color=0x411775ff; break;
    case NS_face_monster: // We don't have a Princess face, she doesn't play this game, so give her Mayor Cat instead.
    case NS_face_princess: player->tileid=0x20; player->color=0xc76f15ff; break;
    case NS_fld_endorse_food: player->tileid=0x40; break;
    case NS_fld_endorse_public: player->tileid=0x60; break;
    case NS_fld_endorse_athlete: player->tileid=0x80; break;
    case NS_fld_endorse_hospital: player->tileid=0xa0; break;
    case NS_fld_endorse_casino: player->tileid=0xc0; break;
    case NS_fld_endorse_labor: player->tileid=0xe0; break;
  }
  {
    uint8_t r=player->color>>24,g=player->color>>16,b=player->color>>8;
    r+=(0xff-r)>>1;
    g+=(0xff-g)>>1;
    b+=(0xff-b)>>1;
    player->highlight=(r<<24)|(g<<16)|(b<<8)|0xff;
  }
  
  return player;
}

/* Render order for players.
 */
 
static int election_player_cmp(const void *a,const void *b) {
  const struct player *A=a,*B=b;
  if (A->dsty<B->dsty) return -1;
  if (A->dsty>B->dsty) return 1;
  return 0; // Same row, don't care.
}

/* New.
 */
 
static int _election_init(struct battle *battle) {

  /* When we play in story mode, the actual election, flags control the endorsers, and bias is taken literally by each player.
   * Power Glove and Goodluck *do* affect elections.
   * If we enter some other way, eg Arcade Mode, bias turns into the endorser apportionment, and all player biases are fixed at 0.5.
   */
  int story_mode=0;
  double lskill=0.5,rskill=0.5;
  if ((battle->args.lctl==1)&&(battle->args.rctl==0)&&!battle->args.no_store) {
    story_mode=1;
    lskill=1.0-(double)battle->args.bias/255.0;
    rskill=(double)battle->args.bias/255.0;
  }

  // Add the principals first.
  player_add(battle,battle->args.lctl,battle->args.lface,0,lskill);
  player_add(battle,battle->args.rctl,battle->args.rface,1,rskill);
  
  /* Flag-driven endorsers, in story mode.
   */
  if (story_mode) {
    #define add1(tag) { \
      int endorsed=store_get_fld(NS_fld_endorse_##tag); \
      player_add(battle,-1,NS_fld_endorse_##tag,endorsed?0:1,endorsed?lskill:rskill); \
    }
    add1(food)
    add1(public)
    add1(athlete)
    add1(hospital)
    add1(casino)
    add1(labor)
    #undef add1
    
  /* Any other arrangement, apportion endorsers per bias.
   * It is not possible to simulate the powerglove or goodluck cases in Debug Mode.
   */
  } else {
    // Don't overthink the order. Start with any order, then randomly swap pairs like a hundred times.
    #define ENDORSER_COUNT 6
    int facev[ENDORSER_COUNT]={
      NS_fld_endorse_food,
      NS_fld_endorse_public,
      NS_fld_endorse_athlete,
      NS_fld_endorse_hospital,
      NS_fld_endorse_casino,
      NS_fld_endorse_labor,
    };
    int randi=100;
    while (randi-->0) {
      int a=rand()%ENDORSER_COUNT;
      int b=rand()%ENDORSER_COUNT;
      if (a!=b) {
        int tmp=facev[a];
        facev[a]=facev[b];
        facev[b]=tmp;
      }
    }
    // Threshold the counts such that Debug Mode's quantized biases select them.
    // Quoth modal_arcade: const uint8_t snap[]={0x00,0x10,0x40,0x80,0xa0,0xc0,0xff};
    int lec;
         if (battle->args.bias>=0xf0) lec=0;
    else if (battle->args.bias>=0xc0) lec=1;
    else if (battle->args.bias>=0xa0) lec=2;
    else if (battle->args.bias>=0x80) lec=3;
    else if (battle->args.bias>=0x40) lec=4;
    else if (battle->args.bias>=0x10) lec=5;
    else                              lec=6;
    int rec=ENDORSER_COUNT-lec;
    int i;
    const int *face=facev;
    for (i=lec;i-->0;face++) player_add(battle,-1,*face,0,0.5);
    for (i=rec;i-->0;face++) player_add(battle,-1,*face,1,0.5);
  }
  
  /* Now sort (playerv) in render order.
   */
  qsort(BATTLE->playerv,BATTLE->playerc,sizeof(struct player),election_player_cmp);
  
  /* Tuning has been a challenge, so I'm putting a new thumb on the scale:
   * Adjust endorsers' period based on their apportionment.
   */
  {
    int lec=0;
    struct player *player=BATTLE->playerv;
    int i=BATTLE->playerc;
    for (;i-->0;player++) if ((player->human<0)&&!player->party) lec++;
    double per0=1.000,per1=1.000;
    switch (lec) {
      case 0: per0=1.000; per1=0.300; break; // per0 not relevant.
      case 1: per0=1.500; per1=0.400; break;
      case 2: per0=2.000; per1=0.500; break;
      case 3: per0=2.000; per1=2.000; break;
      case 4: per0=1.200; per1=0.700; break;
      case 5: per0=1.700; per1=0.500; break;
      case 6: per0=1.000; per1=1.000; break; // per1 not relevant.
    }
    for (player=BATTLE->playerv,i=BATTLE->playerc;i-->0;player++) {
      if (player->human>=0) continue;
      if (player->party) player->periodlo=per1;
      else player->periodlo=per0;
      player->periodhi=player->periodlo*PERIOD_FUZZ;
      player->periodlo/=PERIOD_FUZZ;
      player->throwclock=((rand()&0xffff)*player->periodhi)/65535.0; // Random phase.
    }
  }
  /* ==== Measured Outcomes ====
   * EC/BIAS | INTENT                   | ACTUAL
   * --------|--------------------------|-------
   * 0 0xff  | Impossible.              | ok
   * 1 0xc0  | Impossible.              | ok
   * 2 0xa0  | Impossible.              | ok. ha ha ha even the frame-perfect script can't win it
   * 3 0x80  | 3 per cycle.             | ok. It tolerates some 2, but must be mostly 3.
   * 4 0x40  | 2 per cycle.             | ok
   * 5 0x10  | 1 per cycle.             | ok
   * 6 0x00  | Can't lose.              | ok
   * These aren't actual rules of course. Sometimes you meet the requirement but still lose.
   * The critical threshold is 3 endorsers: I want that to be possible but very difficult.
   */
  
  return 0;
}

/* Throw a ballot.
 */
 
static void player_throw(struct battle *battle,struct player *player) {

  // Stop when the score limit is reached, including those in flight.
  if (BATTLE->scorev[0]+BATTLE->scorev[1]+BATTLE->ballotc>=SCORE_LIMIT) {
    return;
  }
  
  // Humans are subject to a spinner.
  if (player->human>0) {
    if ((player->spinnert<player->spinnerrange*-0.5)||(player->spinnert>player->spinnerrange*0.5)) {
      bm_sound_pan(RID_sound_reject,0.0);
      return;
    }
    bm_sound_pan(RID_sound_throw,player->who?PLAYER_PAN:-PLAYER_PAN);
    player->report_collect++;
  }
  
  if (BATTLE->ballotc>=BALLOT_LIMIT) return;
  struct ballot *ballot=BATTLE->ballotv+BATTLE->ballotc++;
  
  ballot->ttl=BALLOT_TIME;
  ballot->party=player->party;
  ballot->startx=player->dstx;
  ballot->starty=player->dsty-8.0;
  
  if (player->xform) ballot->startx-=16.0;
  else ballot->startx+=16.0;

  player->armclock=ARM_TIME;
  player->spinnerhighlight=0.500;
}

/* Update human player.
 */
 
static void player_update_man(struct battle *battle,struct player *player,double elapsed,int input) {

  /* When the active period ends, report collected votes.
   */
  if (player->reportclock>0.0) player->reportclock-=elapsed;
  if ((player->report_collect>=0)&&(player->spinnert>player->spinnerrange*0.5)) {
    player->reportc=player->report_collect;
    player->reportclock=0.500;
    player->report_collect=-1;
  } else if ((player->report_collect<0)&&(player->spinnert<0.0)&&(player->spinnert>=player->spinnerrange*-0.5)) {
    player->report_collect=0;
  }

  if (input!=player->pvinput) {
    if ((input&EGG_BTN_SOUTH)&&!(player->pvinput&EGG_BTN_SOUTH)) {
      player_throw(battle,player);
    } else if (!(input&EGG_BTN_SOUTH)&&(player->pvinput&EGG_BTN_SOUTH)) { // Drop my arm when the key is released.
      player->armclock=0.0;
    }
    player->pvinput=input;
  }
}

/* Update CPU player.
 */
 
static void player_update_cpu(struct battle *battle,struct player *player,double elapsed) {
  if ((player->throwclock-=elapsed)<=0.0) {
    player->throwclock=player->periodlo+((rand()&0xffff)*(player->periodhi-player->periodlo))/65535.0;
    player_throw(battle,player);
  }
}

/* Update endorser.
 */
 
static void player_update_endorser(struct battle *battle,struct player *player,double elapsed) {
  if ((player->throwclock-=elapsed)<=0.0) {
    player->throwclock=player->periodlo+((rand()&0xffff)*(player->periodhi-player->periodlo))/65535.0;
    player_throw(battle,player);
  }
}

/* Update all players, after specific controller.
 */
 
static void player_update_common(struct battle *battle,struct player *player,double elapsed) {
  if (player->armclock>0.0) {
    player->armclock-=elapsed;
  }
  if (player->spinnerhighlight>0.0) {
    player->spinnerhighlight-=elapsed;
  }
  if (player->human>0) { // Humans and CPU players have a spinner. Endorsers don't.
    player->spinnert+=player->spinnerdt*elapsed;
    if (player->spinnert>M_PI) player->spinnert-=M_PI*2.0;
  }
}

/* Update one ballot.
 * Return >0 if still running or 0 to eliminate.
 */
 
static int ballot_update(struct battle *battle,struct ballot *ballot,double elapsed) {
  if ((ballot->ttl-=elapsed)<=0.0) {
    bm_sound_pan(RID_sound_vote,0.0);
    if ((ballot->party>=0)&&(ballot->party<2)) {
      BATTLE->scorev[ballot->party]++;
    }
    return 0;
  }
  return 1;
}

/* Update.
 */
 
static void _election_update(struct battle *battle,double elapsed) {
  if (battle->outcome>-2) return;
  
  struct player *player=BATTLE->playerv;
  int i=BATTLE->playerc;
  for (;i-->0;player++) {
    if (player->human>0) player_update_man(battle,player,elapsed,g.input[player->human]);
    else if (player->human<0) player_update_endorser(battle,player,elapsed);
    else player_update_cpu(battle,player,elapsed);
    player_update_common(battle,player,elapsed);
  }
  
  struct ballot *ballot=BATTLE->ballotv+BATTLE->ballotc-1;
  for (i=BATTLE->ballotc;i-->0;ballot--) {
    if (!ballot_update(battle,ballot,elapsed)) {
      BATTLE->ballotc--;
      memmove(ballot,ballot+1,sizeof(struct ballot)*(BATTLE->ballotc-i));
    }
  }
  
  if (!BATTLE->ballotc&&(BATTLE->scorev[0]+BATTLE->scorev[1]>=SCORE_LIMIT)) {
    if (BATTLE->scorev[0]<BATTLE->scorev[1]) {
      battle->outcome=-1;
    } else if (BATTLE->scorev[0]>BATTLE->scorev[1]) {
      battle->outcome=1;
    } else {
      battle->outcome=0;
    }
  }
}

/* Render player or endorser.
 */
 
static void player_render(struct battle *battle,struct player *player) {
  const int ht=NS_sys_tilesize>>1;
  int frame=0;
  if (player->armclock>0.0) frame=1;
  uint8_t tileidnw=player->tileid+frame*2;
  uint8_t tileidne,tileidsw,tileidse;
  if (player->xform) {
    tileidne=tileidnw;
    tileidnw=tileidne+1;
  } else {
    tileidne=tileidnw+1;
  }
  tileidsw=tileidnw+0x10;
  tileidse=tileidne+0x10;
  graf_tile(&g.graf,player->dstx-ht,player->dsty-ht,tileidnw,player->xform);
  graf_tile(&g.graf,player->dstx+ht,player->dsty-ht,tileidne,player->xform);
  graf_tile(&g.graf,player->dstx-ht,player->dsty+ht,tileidsw,player->xform);
  graf_tile(&g.graf,player->dstx+ht,player->dsty+ht,tileidse,player->xform);
}

/* Spinner, under certain players.
 */
 
static void spinner_render(struct battle *battle,struct player *player) {
  int x=player->dstx;
  int y=player->dsty+50;
  uint32_t bgtint=0;
  if (player->spinnerhighlight>0.0) {
    bgtint=(int)((player->spinnerhighlight*255.0)/0.500);
    if (bgtint>0xff) bgtint=0xff;
    bgtint|=0x00ff0000;
  }
  uint32_t bgprimary=player->color;
  uint32_t thumbprimary=0x808080ff;
  if ((player->spinnert>player->spinnerrange*-0.5)&&(player->spinnert<player->spinnerrange*0.5)) {
    bgprimary=player->highlight;
    thumbprimary=0xffff00ff;
  }
  graf_fancy(&g.graf,x,y,0x2a,0,0,NS_sys_tilesize,bgtint,bgprimary);
  graf_fancy(&g.graf,x,y,0x2b,0,(int8_t)((player->spinnert*128.0)/M_PI),NS_sys_tilesize,0,thumbprimary);
  
  /* Also the report card.
   */
  if (player->reportclock>0.0) {
    uint8_t tileid;
    if (player->reportc>9) tileid=0x3e;
    else tileid=0x34+player->reportc;
    int alpha=(int)((player->reportclock*255.0)/0.500);
    if (alpha>0) {
      if (alpha>0xff) alpha=0xff;
      uint32_t primary=(player->color&0xffffff00)|alpha;
      graf_fancy(&g.graf,x,y-NS_sys_tilesize,tileid,0,0,NS_sys_tilesize,0,primary);
    }
  }
}

/* One flying ballot.
 */
 
static void ballot_render(struct battle *battle,struct ballot *ballot) {
  double t=ballot->ttl/BALLOT_TIME; // 0..1 = box..start
  if (t<0.0) t=0.0; else if (t>1.0) t=1.0;
  
  const double midx=FBW*0.5;
  double x=midx*(1.0-t)+ballot->startx*t;
  
  const double midy=FBH*0.5;
  const double peaky=midy-BALLOT_HEIGHT;
  double y;
  if (t>=0.5) { // peak..start
    double subt=(t-0.5)*2.0;
    y=peaky+(subt*subt)*(ballot->starty-peaky);
  } else { // box..peak
    double subt=1.0-t*2.0;
    y=peaky+(subt*subt)*(midy-peaky);
  }
  y+=20;
  
  graf_tile(&g.graf,(int)x,(int)y,ballot->party?0x29:0x28,0);
}

/* Render.
 */
 
static void _election_render(struct battle *battle) {
  graf_set_image(&g.graf,RID_image_election);
  graf_decal(&g.graf,0,0,64,64,160,180);
  graf_decal_xform(&g.graf,159,0,64,64,160,180,EGG_XFORM_XREV); // Pull right right half left by 1 pixel so the 2-pixel stipple works out.
  
  /* Scoreboard.
   */
  int scorescale=BATTLE->scorev[0]+BATTLE->scorev[1];
  if (scorescale<SCORE_LIMIT) scorescale=SCORE_LIMIT;
  int scorew=(FBW*3)/4;
  int scoreh=30;
  int scorex=(FBW>>1)-(scorew>>1);
  int scorey=20;
  int lw=(BATTLE->scorev[0]*scorew)/scorescale;
  int rw=(BATTLE->scorev[1]*scorew)/scorescale;
  if (BATTLE->scorev[0]+BATTLE->scorev[1]>=SCORE_LIMIT) { // Don't let rounding leave a gap when it's finished.
    rw=scorew-lw;
  }
  graf_fill_rect(&g.graf,scorex-1,scorey-1,scorew+2,scoreh+2,0x000000ff);
  graf_fill_rect(&g.graf,scorex,scorey,scorew,scoreh,0x606060ff);
  graf_fill_rect(&g.graf,scorex,scorey,lw,scoreh,0x411775ff);
  graf_fill_rect(&g.graf,scorex+scorew-rw,scorey,rw,scoreh,0xc76f15ff);
  graf_fill_rect(&g.graf,FBW>>1,scorey,1,scoreh,0xffffff80);
  
  // Players.
  graf_set_image(&g.graf,RID_image_election);
  struct player *player=BATTLE->playerv;
  int i=BATTLE->playerc;
  for (;i-->0;player++) {
    player_render(battle,player);
  }
  
  // Ballot box.
  int bby=(FBH>>1)+20;
  graf_tile(&g.graf,(FBW>>1)-(NS_sys_tilesize>>1),bby,0x08,0);
  graf_tile(&g.graf,(FBW>>1)+(NS_sys_tilesize>>1),bby,0x09,0);
  graf_tile(&g.graf,(FBW>>1)-(NS_sys_tilesize>>1),bby+NS_sys_tilesize,0x18,0);
  graf_tile(&g.graf,(FBW>>1)+(NS_sys_tilesize>>1),bby+NS_sys_tilesize,0x19,0);
  
  // Ballots.
  struct ballot *ballot=BATTLE->ballotv;
  for (i=BATTLE->ballotc;i-->0;ballot++) {
    ballot_render(battle,ballot);
  }
  
  // Spinners for human and cpu.
  // Don't render these during the players pass because endorsers might occlude it, and also it would break the tile batch.
  for (player=BATTLE->playerv,i=BATTLE->playerc;i-->0;player++) {
    if (player->human<=0) continue;
    spinner_render(battle,player);
  }
}

/* Type definition.
 */
 
const struct battle_type battle_type_election={
  .name="election",
  .objlen=sizeof(struct battle_election),
  .id=21,
  .strix_name=112,
  .no_article=0,
  .no_contest=1,
  .support_pvp=1,
  .support_cvc=1,
  .input=battle_input_a,
  .del=_election_del,
  .init=_election_init,
  .update=_election_update,
  .render=_election_render,
};
