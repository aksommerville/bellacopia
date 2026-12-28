/* battle_flipping.c
 */

#include "game/batsup/battle_internal.h"
#include "game/batsup/batsup_visbits.h"

#define GROUNDY 160
#define YBASE (GROUNDY-28.0) /* For a hero standing limply on the trampoline. */

struct battle_flipping {
  struct battle hdr;
  double catchupclock; // After the first player completes, the other has so long to complete before forfeiting.
  int forceterm; // Nonzero after (catchupclock) expires; no more bouncing.
  
  struct player {
    int who; // My index in this list.
    int human; // 0 for CPU, or the input index.
    double skill; // 0..1, reverse of each other.
    uint32_t color;
    uint8_t tileid; // 1x2
    uint8_t xform;
    int x; // Center of sprite and trampoline, constant.
    double y; // Also framebuffer pixels but volatile.
    double dy;
    double t;
    int indt;
    
    int done; // <0 if faulted, >0 if completed a flip
    int seated;
    double seatp;
    double seatmag;
    
    double turnspeed;
    double gravity;
    double termvel;
    double bouncelo,bouncehi; // Multipliers.
    double tipt; // Positive radians.
    double cputhresh;
    double winrange; // 0..pi; must be so close to upright after a flip, to win.
    double loserange; // 0..pi; if *outside* this range on landing, it's a fault.
    double interactrange; // s
    
    int cpuwait; // Nonzero when seated, when seated turns off, examine velocity and decide whether to go for it.
    int cputurn; // -1,0,1: The decision.
    double cputarget;
    
    double landingq; // 0..1, straightness of final landing.
    double interacttime; // Total time spent turning.
    double landingq_display;
    
  } playerv[2];
};

#define BATTLE ((struct battle_flipping*)battle)

/* Delete.
 */
 
static void _flipping_del(struct battle *battle) {
}

/* Init player.
 */
 
static void player_init(struct battle *battle,struct player *player,int human,int face) {
  if (player==BATTLE->playerv) { // Left.
    player->who=0;
    player->x=(FBW>>1)-40;
  } else { // Right.
    player->who=1;
    player->x=(FBW>>1)+40;
    player->xform=EGG_XFORM_XREV;
  }
  player->y=YBASE-25.0;
  
  player->turnspeed=5.000*(1.0-player->skill)+7.000*player->skill; // rad/sec. 5 feels good.
  player->gravity=300.0; // px/sec**2
  player->termvel=200.0; // px/sec
  player->bouncelo=0.800*(1.0-player->skill)+0.900*player->skill;
  player->bouncehi=1.200*(1.0-player->skill)+1.250*player->skill;
  player->tipt=M_PI*0.250;
  // (winrange,loserange,interactrange) are candidates for skill scaling, but I'm not sure we need to.
  player->winrange= 0.100*(1.0-player->skill)+0.100*player->skill;
  player->loserange=0.100*(1.0-player->skill)+0.100*player->skill;
  player->winrange*=M_PI;
  player->loserange*=M_PI;
  player->interactrange=2.000*(1.0-player->skill)+2.000*player->skill;
  
  if (player->human=human) { // Human.
  } else { // CPU.
    player->cpuwait=1; // Always hit the trampoline first before deciding anything.
    player->cputhresh=-170.0;
    player->bouncehi*=0.950; // Mild CPU penalty.
  }
  switch (face) {
    case NS_face_monster: {
        player->color=0xd9ccb1ff; // Skin color. Feathers would be more fitting, but they're too close to Dot.
        player->tileid=0x50;
      } break;
    case NS_face_dot: {
        player->color=0x411775ff;
        player->tileid=0x10;
      } break;
    case NS_face_princess: {
        player->color=0x0d3ac1ff;
        player->tileid=0x30;
      } break;
  }
}

/* New.
 */
 
static int _flipping_init(struct battle *battle) {
  battle_normalize_bias(&BATTLE->playerv[0].skill,&BATTLE->playerv[1].skill,battle);
  player_init(battle,BATTLE->playerv+0,battle->args.lctl,battle->args.lface);
  player_init(battle,BATTLE->playerv+1,battle->args.rctl,battle->args.rface);
  return 0;
}

/* Update human player.
 */
 
static void player_update_man(struct battle *battle,struct player *player,double elapsed,int input) {
  switch (input&(EGG_BTN_LEFT|EGG_BTN_RIGHT)) {
    case EGG_BTN_LEFT: player->indt=-1; break;
    case EGG_BTN_RIGHT: player->indt=1; break;
    default: player->indt=0; break;
  }
}

/* Update CPU player.
 */
 
static void player_update_cpu(struct battle *battle,struct player *player,double elapsed) {

  /* If we're seated, set some flags and wait.
   */
  player->indt=0;
  if (player->seated) {
    player->cpuwait=1;
    player->cputurn=0;
    return;
  }

  /* If we've decided to turn, do it until we cross the target.
   */
  if (player->cputurn<0) {
    if (player->t<=player->cputarget) player->indt=0;
    else player->indt=-1;
    return;
  } else if (player->cputurn>0) {
    if (player->t>=player->cputarget) player->indt=0;
    else player->indt=1;
    return;
  }
  
  /* First update after (seated) goes off, check our velocity.
   * If it's sufficiently negative, let's rock and roll.
   */
  if (player->cpuwait) {
    player->cpuwait=0;
    if (player->dy<player->cputhresh) {
      player->cputurn=(rand()&1)?-1:1;
      double error=0.100+(1.0-player->skill)*0.300; // radians
      error+=((rand()&0xffff)*0.040)/65535.0-0.020; // Some random fuzz.
      player->cputarget=player->cputurn*M_PI*2.0;
      if (rand()&1) player->cputarget+=error;
      else player->cputarget-=error;
    }
  }
}

/* Negative if fatal, positive if victory, zero to continue bouncing.
 * If >0, it's the quality of landing in 0..1.
 */
 
static double flipping_assess_attack_angle(struct battle *battle,struct player *player,double t) {
  int flipped=0;
  if (t>M_PI*1.800) flipped=1;
  else if (t<M_PI*-1.800) flipped=1;
  while (t<-M_PI) t+=M_PI*2.0;
  while (t>M_PI) t-=M_PI*2.0;
  if (flipped) {
    if ((t>-player->winrange)&&(t<player->winrange)) {
      double q=t/player->winrange;
      if (q<0.0) q=-q;
      q=1.0-q;
      if (q<0.001) q=0.001;
      else if (q>1.0) q=1.0;
      return q;
    }
  }
  if (BATTLE->forceterm) return -1.0;
  if ((t<-player->loserange)||(t>player->loserange)) return -1.0;
  return 0.0;
}

/* Update all players, after specific controller.
 */
 
static void player_update_common(struct battle *battle,struct player *player,double elapsed) {

  /* Once faulted or flipped, we're done.
   * Just advance landingq_display toward landingq.
   */
  if (player->done) {
    if ((player->landingq_display+=1.000*elapsed)>=player->landingq) {
      player->landingq_display=player->landingq;
    }
    return;
  }
  
  /* If seated, touching the dpad causes a fault, and we tick a timer or something to the next bounce.
   */
  if (player->seated) {
    player->seatp+=elapsed*3.000;
    if (player->seatp>=1.0) { // Bounce complete. (dy) was already updated at the start, so just release (seated) and carry on.
      player->seated=0;
    } else {
      return;
    }
  }
  
  /* Turn?
   */
  if (player->indt) {
    player->interacttime+=elapsed;
    player->t+=player->turnspeed*player->indt*elapsed;
    // Do not wrap! When she lands, we're going to check like ">pi*2" for a full turn.
  }
  
  /* Apply gravity or bounce.
   */
  player->dy+=player->gravity*elapsed;
  if (player->dy>player->termvel) player->dy=player->termvel;
  player->y+=player->dy*elapsed;
  if (player->y>=YBASE) {
    if (battle->outcome>-2) { // Other player must have ended it. Just stop.
      player->done=1;
      player->t=0.0;
      player->y=YBASE;
      return;
    }
    double assess=flipping_assess_attack_angle(battle,player,player->t);
    if (assess<0.0) { // Fault!
      bm_sound_pan(RID_sound_ouch,player->who?PLAYER_PAN:-PLAYER_PAN);
      player->done=-1;
      player->t=0.0;
      player->y=YBASE;
      return;
    }
    if (assess>0.0) { // Win!
      bm_sound_pan(RID_sound_collect,player->who?PLAYER_PAN:-PLAYER_PAN);
      player->landingq=assess;
      player->done=1;
      player->t=0.0;
      player->y=YBASE;
      BATTLE->catchupclock=10.000;
      return;
    }
    while (player->t<-M_PI) player->t+=M_PI*2.0;
    while (player->t>M_PI) player->t-=M_PI*2.0;
    if (player->t<0.0) player->t=-player->t;
    double n=player->t/player->tipt;
    if (n<0.0) n=0.0; else if (n>1.0) n=1.0;
    n=player->bouncelo*n+player->bouncehi*(1.0-n);
    player->t=0.0;
    player->y=YBASE;
    player->seatmag=player->dy/30.0;
    if (player->seatmag<1.0) player->seatmag=1.0;
    else if (player->seatmag>6.0) player->seatmag=6.0;
    player->dy=-player->dy*n;
    if (player->dy>-50.0) {
      player->dy=-50.0;
    }
    player->seated=1;
    player->seatp=0.0;
    bm_sound_pan(RID_sound_jump,player->who?PLAYER_PAN:-PLAYER_PAN);
  }
}

/* Compute one player's score.
 */
 
static double flipping_compute_score(struct battle *battle,struct player *player) {
  if (player->done<=0) return -1.0; // Losing is just losing. And so is errors that reach us when incomplete.
  double score=player->landingq;
  // Was planning to adjust per (interacttime) but now I don't think we need to.
  return score;
}

/* Update.
 */
 
static void _flipping_update(struct battle *battle,double elapsed) {

  /* When (catchupclock) expires, we set (forceterm) and then there's no more bouncing.
   */
  if (BATTLE->catchupclock>0.0) {
    if ((BATTLE->catchupclock-=elapsed)<=0.0) {
      BATTLE->forceterm=1;
    }
  }
  
  struct player *player=BATTLE->playerv;
  int i=2;
  for (;i-->0;player++) {
    if (player->human) player_update_man(battle,player,elapsed,g_input[player->human]);
    else player_update_cpu(battle,player,elapsed);
    player_update_common(battle,player,elapsed);
  }
  
  /* Wait for both players to finish.
   */
  if (battle->outcome==-2) {
    struct player *l=BATTLE->playerv;
    struct player *r=l+1;
         if ((l->done>0)&&(l->landingq_display<l->landingq)) ; // wait for meter to catch up
    else if ((r->done>0)&&(r->landingq_display<r->landingq)) ; // ''
    if (l->done&&r->done) {
      double lscore=flipping_compute_score(battle,l);
      double rscore=flipping_compute_score(battle,r);
      if (lscore<rscore) battle->outcome=-1;
      else if (lscore>rscore) battle->outcome=1;
      else battle->outcome=0;
    }
  }
}

/* Render player.
 */
 
static void player_render(struct battle *battle,struct player *player) {
  const int ht=NS_sys_tilesize>>1;
  
  // Trampoline.
  int distension=0;
  if (player->seated&&!player->done) {
    double p=(player->seatp-0.5)*2.0;
    p=1.0-p*p;
    distension=lround(p*player->seatmag);
    if (distension<0) distension=0;
    else if (distension>5) distension=5;
  }
  int trampy=GROUNDY-ht;
  uint8_t tramptile=0x11+0x10*distension;
  graf_tile(g_graf,player->x-ht,trampy,tramptile,0);
  graf_tile(g_graf,player->x+ht,trampy,tramptile+1,0);
  
  // Hero.
  int srcx=(player->tileid&0x0f)*NS_sys_tilesize;
  int srcy=(player->tileid>>4)*NS_sys_tilesize;
  int dstx=player->x;
  int dsty=(int)player->y+distension;
  double t=player->t;
  if (player->done<0) { // Faulted. Lie on your back.
    if (player->who) {
      t=M_PI*0.5;
      dstx+=10;
    } else {
      t=M_PI*-0.5;
      dstx-=10;
    }
    dsty+=12;
  }
  graf_set_filter(g_graf,1);
  batsup_render_decal(dstx,dsty,srcx,srcy,NS_sys_tilesize,NS_sys_tilesize*2.0,player->xform,t,1.0);
  graf_set_filter(g_graf,0);
  
  /* Scoreboard.
   * Inner bars are 21x4.
   * Offsets from (sbx0,sby): 0,-5 ; 0,1
   */
  int sbx0=player->x-(NS_sys_tilesize>>1);
  int sbx1=sbx0+NS_sys_tilesize;
  int sby=GROUNDY+10;
  graf_tile(g_graf,sbx0,sby,0xed,0);
  graf_tile(g_graf,sbx1,sby,0xee,0);
  graf_set_input(g_graf,0);
  int barw=(int)((21.0*player->interacttime)/player->interactrange);
  if (barw>0) {
    if (barw>21) barw=21;
    graf_fill_rect(g_graf,sbx0,sby-5,barw,4,0xff0000ff);
  }
  barw=(int)(21.0*player->landingq_display);
  if (barw>0) {
    if (barw>21) barw=21;
    graf_fill_rect(g_graf,sbx0,sby+1,barw,4,0x008000ff);
  }
  graf_set_image(g_graf,RID_image_battle_desert);
}

/* Render.
 */
 
static void _flipping_render(struct battle *battle) {

  graf_fill_rect(g_graf,0,0,FBW,FBH,battle->ctab[BATTLE_COLOR_SKY]);
  graf_fill_rect(g_graf,0,GROUNDY,FBW,FBH-GROUNDY,battle->ctab[BATTLE_COLOR_GROUND]);
  graf_fill_rect(g_graf,0,GROUNDY,FBW,1,0x000000ff);
  
  // Players, main stuff.
  struct player *l=BATTLE->playerv;
  struct player *r=l+1;
  graf_set_image(g_graf,RID_image_battle_desert);
  player_render(battle,l);
  player_render(battle,r);
  
  // Catchupclock above one player's head, when applicable.
  if ((BATTLE->catchupclock>0.0)&&(BATTLE->catchupclock<5.0)) {
    struct player *player=l->done?r:l;
    if (!player->done) {
      int s=1+(int)BATTLE->catchupclock;
      if (s<1) s=1; else if (s>9) s=9;
      graf_set_image(g_graf,RID_image_fonttiles);
      graf_set_tint(g_graf,battle->ctab[BATTLE_COLOR_SKY_TEXT]);
      graf_tile(g_graf,player->x,player->y-20,'0'+s,0);
      graf_set_image(g_graf,RID_image_battle_desert);
      graf_set_tint(g_graf,0);
    }
  }
}

/* Type definition.
 */
 
const struct battle_type battle_type_flipping={
  .name="flipping",
  .objlen=sizeof(struct battle_flipping),
  .id=95,
  .strix_name=318,
  .no_article=0,
  .no_contest=0,
  .no_timeout=0,
  .support_pvp=1,
  .support_cvc=1,
  .update_during_report=1,
  .input=battle_input_horz,
  .imageid_default=RID_image_desert,
  .del=_flipping_del,
  .init=_flipping_init,
  .update=_flipping_update,
  .render=_flipping_render,
};
