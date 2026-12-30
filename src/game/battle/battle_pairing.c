/* battle_pairing.c
 */

#include "game/batsup/battle_internal.h"

// Size of each player's field.
#define COLC 3
#define ROWC 3

#define ORPHAN_LIMIT 7 /* Must be <=COLC*ROWC. We'll divide by zero to remind you, if you change and break that. */

struct battle_pairing {
  struct battle hdr;
  
  struct player {
    int who; // My index in this list.
    int human; // 0 for CPU, or the input index.
    double skill; // 0..1, reverse of each other.
    uint32_t color;
    uint8_t fld[COLC*ROWC]; // tileid in image:battle_underground; zero if empty.
    int fldp;
    int blackout;
    int fldx,fldy,fldw,fldh;
    int score;
    double penaltyclock; // Counts down after a wrong choice; can't interact while counting down.
    double penaltytime; // Constant.
    double cputimelo,cputimehi;
    double cpuclock;
    int cpunextp;
    
    struct orphan {
      uint8_t tileid;
      int matched;
    } orphanv[ORPHAN_LIMIT];
    int orphanc; // Established at init, doesn't change.
    int ox,oy,ow,oh; // Well for orphans, above play field.
  } playerv[2];
};

#define BATTLE ((struct battle_pairing*)battle)

/* Delete.
 */
 
static void _pairing_del(struct battle *battle) {
}

/* Init player.
 */
 
static void player_init(struct battle *battle,struct player *player,int human,int face) {
  
  // A few initial things. (fldy) is deferred until we prep the orphan well.
  player->fldw=32*COLC;
  player->fldh=32*ROWC;
  if (player==BATTLE->playerv) { // Left.
    player->who=0;
    player->fldx=(FBW>>1)-30-player->fldw;
  } else { // Right.
    player->who=1;
    player->fldx=(FBW>>1)+30;
  }
  
  player->penaltytime=1.000*(1.0-player->skill)+0.400*player->skill;
  player->orphanc=lround(6.0*(1.0-player->skill)+4.0*player->skill); // We can go wider. I tried 3..7 and it's cool but I think too disparate.
  if (player->orphanc<1) player->orphanc=1;
  else if (player->orphanc>ORPHAN_LIMIT) player->orphanc=ORPHAN_LIMIT;
  
  player->fldp=(ROWC>>1)*COLC+(COLC>>1);
  if (player->human=human) { // Human.
    player->blackout=1;
  } else { // CPU.
    player->cputimehi=1.500*(1.0-player->skill)+0.700*player->skill;
    if (!battle->args.lctl&&!battle->args.rctl) {
      // Reverse CPU penalty: When they're both CPU, speed them up a little.
      player->cputimehi*=0.750;
    }
    player->cputimelo=player->cputimehi*0.5;
    player->cpunextp=-1;
    player->cpuclock=1.000;
  }
  
  switch (face) {
    case NS_face_monster: {
        player->color=0x1fab10ff;
      } break;
    case NS_face_dot: {
        player->color=0x411775ff;
      } break;
    case NS_face_princess: {
        player->color=0x0d3ac1ff;
      } break;
  }
  
  /* Select 9 of the 18 socks for our field. Do not duplicate any.
   */
  uint8_t unused[]={
    0x70,0x80,0x90,0xa0,0xb0,0xc0,0xd0,0xe0,0xf0,
    0x71,0x81,0x91,0xa1,0xb1,0xc1,0xd1,0xe1,0xf1,
  };
  int unusedc=sizeof(unused);
  uint8_t *dst=player->fld;
  int i=COLC*ROWC;
  for (;i-->0;dst++) {
    int p=rand()%unusedc;
    *dst=unused[p];
    unusedc--;
    memmove(unused+p,unused+p+1,unusedc-p);
  }
  
  /* Select randomly from my field, for the orphans.
   * Again, no duplicates.
   */
  uint8_t avail[COLC*ROWC];
  int availc=COLC*ROWC;
  for (dst=avail,i=availc;i-->0;dst++) *dst=i;
  struct orphan *orphan=player->orphanv;
  for (i=player->orphanc;i-->0;orphan++) {
    int p=rand()%availc;
    orphan->tileid=player->fld[avail[p]];
    orphan->matched=0;
    availc--;
    memmove(avail+p,avail+p+1,availc-p);
  }
  
  /* Orphan well centers horizontally on the play field, and they collectively center vertically.
   */
  player->oh=NS_sys_tilesize+4;
  const int vspacing=4;
  const int ocolw=20;
  int totalh=player->oh+vspacing+player->fldh;
  player->oy=(FBH>>1)-(totalh>>1);
  player->fldy=player->oy+player->oh+vspacing;
  player->ow=player->orphanc*ocolw;
  player->ox=player->fldx+(player->fldw>>1)-(player->ow>>1);
}

/* New.
 */
 
static int _pairing_init(struct battle *battle) {
  battle_normalize_bias(&BATTLE->playerv[0].skill,&BATTLE->playerv[1].skill,battle);
  player_init(battle,BATTLE->playerv+0,battle->args.lctl,battle->args.lface);
  player_init(battle,BATTLE->playerv+1,battle->args.rctl,battle->args.rface);
  return 0;
}

/* Activate.
 */
 
static void player_activate(struct battle *battle,struct player *player) {
  if ((player->fldp<0)||(player->fldp>=COLC*ROWC)) return; // Not possible but stay safe.
  if (player->penaltyclock>0.0) return;
  uint8_t tileid=player->fld[player->fldp];
  if (!tileid) { // Selected an empty slot.
    bm_sound_pan(RID_sound_reject,player->who?PLAYER_PAN:-PLAYER_PAN);
    return;
  }
  struct orphan *orphan=player->orphanv;
  int i=player->orphanc;
  for (;i-->0;orphan++) {
    if (!orphan->matched&&(orphan->tileid==tileid)) {
      orphan->matched=1;
      bm_sound_pan(RID_sound_collect,player->who?PLAYER_PAN:-PLAYER_PAN);
      player->score++;
      player->fld[player->fldp]=0;
      return;
    }
  }
  // Wrong sock.
  bm_sound_pan(RID_sound_reject,player->who?PLAYER_PAN:-PLAYER_PAN);
  player->penaltyclock=player->penaltytime;
}

/* Move cursor.
 */
 
static void player_move(struct battle *battle,struct player *player,int dx,int dy) {
  if (player->penaltyclock>0.0) return;
  int x=player->fldp%COLC+dx; if (x<0) x=COLC-1; else if (x>=COLC) x=0;
  int y=player->fldp/COLC+dy; if (y<0) y=ROWC-1; else if (y>=ROWC) y=0;
  player->fldp=y*COLC+x;
  bm_sound_pan(RID_sound_uimotion,player->who?PLAYER_PAN:-PLAYER_PAN);
}

/* Update human player.
 */
 
static void player_update_man(struct battle *battle,struct player *player,double elapsed,int input,int pvinput) {
  if ((input&EGG_BTN_LEFT)&&!(pvinput&EGG_BTN_LEFT)) player_move(battle,player,-1,0);
  if ((input&EGG_BTN_RIGHT)&&!(pvinput&EGG_BTN_RIGHT)) player_move(battle,player,1,0);
  if ((input&EGG_BTN_UP)&&!(pvinput&EGG_BTN_UP)) player_move(battle,player,0,-1);
  if ((input&EGG_BTN_DOWN)&&!(pvinput&EGG_BTN_DOWN)) player_move(battle,player,0,1);
  if ((input&EGG_BTN_SOUTH)&&!(pvinput&EGG_BTN_SOUTH)) player_activate(battle,player);
}

/* Update CPU player.
 */
 
static void player_update_cpu(struct battle *battle,struct player *player,double elapsed) {

  /* Regulate timing. We act at specific intervals, random each time.
   */
  if (player->penaltyclock>0.0) return;
  if (player->cpuclock>0.0) {
    player->cpuclock-=elapsed;
    return;
  }
  double n=(rand()&0xffff)/65535.0;
  player->cpuclock+=player->cputimelo*(1.0-n)+player->cputimehi*n;
  
  /* If we don't have a "next" selection, find one.
   */
  if ((player->cpunextp<0)||(player->cpunextp>=COLC*ROWC)) {
    int candidatev[COLC*ROWC];
    int candidatec=0;
    const struct orphan *orphan=player->orphanv;
    int i=player->orphanc;
    for (;i-->0;orphan++) { // orphan tileid are all unique; we depend on that here.
      if (orphan->matched) continue;
      int j=COLC*ROWC; while (j-->0) {
        if (player->fld[j]==orphan->tileid) {
          candidatev[candidatec++]=j;
        }
      }
    }
    if (candidatec<1) { // oops?
      player->cpuclock=30.0;
      return;
    }
    player->cpunextp=candidatev[rand()%candidatec];
  }
  
  /* Which way do we have to move to reach (cpunextp)?
   * We won't use wall warp.
   * If both axes need motion, pick one randomly.
   */
  int dx=(player->cpunextp%COLC)-(player->fldp%COLC);
  int dy=(player->cpunextp/COLC)-(player->fldp/COLC);
  if (dx&&dy) {
    if (rand()&1) dx=0; else dy=0;
  }
  if (dx) {
    player_move(battle,player,dx,0);
    return;
  }
  if (dy) {
    player_move(battle,player,0,dy);
    return;
  }
  
  /* Check that it's still orphaned.
   * If so, activate.
   * Then either way, blank (cpunextp).
   */
  uint8_t tileid=player->fld[player->fldp];
  int still_orphaned=0;
  const struct orphan *orphan=player->orphanv;
  int i=player->orphanc;
  for (;i-->0;orphan++) {
    if (orphan->matched) continue;
    if (orphan->tileid==tileid) {
      still_orphaned=1;
      break;
    }
  }
  if (still_orphaned) {
    player_activate(battle,player);
  }
  player->cpunextp=-1;
}

/* Update all players, after specific controller.
 */
 
static void player_update_common(struct battle *battle,struct player *player,double elapsed) {
  if (player->penaltyclock>0.0) {
    player->penaltyclock-=elapsed;
  }
}

/* Update.
 */
 
static void _pairing_update(struct battle *battle,double elapsed) {
  if (battle->outcome>-2) return;
  
  struct player *player=BATTLE->playerv;
  int i=2;
  for (;i-->0;player++) {
    if (player->human) player_update_man(battle,player,elapsed,g_input[player->human],g_pvinput[player->human]);
    else player_update_cpu(battle,player,elapsed);
    player_update_common(battle,player,elapsed);
  }
  
  /* Game ends when one player matches all his socks.
   * Ties are just barely possible, if they match their final socks on the same frame.
   */
  struct player *l=BATTLE->playerv;
  struct player *r=l+1;
  int ldone=(l->score>=l->orphanc);
  int rdone=(r->score>=r->orphanc);
  if (ldone||rdone) {
    if (!rdone) battle->outcome=1;
    else if (!ldone) battle->outcome=-1;
    else battle->outcome=0;
  }
}

/* Render bits.
 */
 
static void pairing_render_field(struct battle *battle,struct player *player) {
  int x0=player->fldx+16,y=player->fldy+16;
  const uint8_t *tileid=player->fld;
  int yi=ROWC; for (;yi-->0;y+=32) {
    int x=x0,xi=COLC; for (;xi-->0;x+=32,tileid++) {
      if (!*tileid) continue; // Zero is an empty slot. It's a real tileid, but not for this battle.
      graf_tile(g_graf,x,y,*tileid,0);
    }
  }
  // Also the orphans:
  const int ospacing=20;
  y=player->oy+(player->oh>>1);
  int x=player->ox+(ospacing>>1);
  const struct orphan *orphan=player->orphanv;
  int i=player->orphanc;
  for (;i-->0;orphan++,x+=ospacing) {
    if (orphan->matched) {
      graf_tile(g_graf,x-2,y,orphan->tileid,0);
      graf_tile(g_graf,x+2,y,orphan->tileid,0);
    } else {
      graf_tile(g_graf,x,y,orphan->tileid,0);
    }
  }
}

static void pairing_render_cursor(struct battle *battle,struct player *player) {
  if (player->penaltyclock>0.0) return;
  int col=player->fldp%ROWC;
  int row=player->fldp/ROWC;
  int x1=player->fldx+16+32*col;
  int y1=player->fldy+16+32*row;
  int x0=x1-NS_sys_tilesize;
  int x2=x1+NS_sys_tilesize;
  int y0=y1-NS_sys_tilesize;
  int y2=y1+NS_sys_tilesize;
  graf_fancy(g_graf,x0,y0,0xfa,0,0,NS_sys_tilesize,0,player->color);
  graf_fancy(g_graf,x1,y0,0xfb,0,0,NS_sys_tilesize,0,player->color);
  graf_fancy(g_graf,x2,y0,0xfa,EGG_XFORM_XREV,0,NS_sys_tilesize,0,player->color);
  graf_fancy(g_graf,x0,y1,0xfb,EGG_XFORM_SWAP,0,NS_sys_tilesize,0,player->color);
  graf_fancy(g_graf,x2,y1,0xfb,EGG_XFORM_SWAP|EGG_XFORM_YREV,0,NS_sys_tilesize,0,player->color);
  graf_fancy(g_graf,x0,y2,0xfa,EGG_XFORM_YREV,0,NS_sys_tilesize,0,player->color);
  graf_fancy(g_graf,x1,y2,0xfb,EGG_XFORM_YREV,0,NS_sys_tilesize,0,player->color);
  graf_fancy(g_graf,x2,y2,0xfa,EGG_XFORM_XREV|EGG_XFORM_YREV,0,NS_sys_tilesize,0,player->color);
}

/* Render.
 */
 
static void _pairing_render(struct battle *battle) {
  struct player *l=BATTLE->playerv;
  struct player *r=l+1;

  /* Fill the background and wells.
   */
  graf_fill_rect(g_graf,0,0,FBW,FBH,battle->ctab[BATTLE_COLOR_SKY]);
  graf_fill_rect(g_graf,l->fldx,l->fldy,l->fldw,l->fldh,0xffffff80);
  graf_fill_rect(g_graf,r->fldx,r->fldy,r->fldw,r->fldh,0xffffff80);
  graf_fill_rect(g_graf,l->ox,l->oy,l->ow,l->oh,0xffff0080);
  graf_fill_rect(g_graf,r->ox,r->oy,r->ow,r->oh,0xffff0080);
  
  /* Then tiles for all the socks.
   */
  graf_set_image(g_graf,RID_image_battle_underground);
  pairing_render_field(battle,l);
  pairing_render_field(battle,r);
  
  /* Then a cursor for each player.
   * These are separated so we hopefully get just one batch of tiles and one of fancies.
   * (not that that makes even the slightest difference).
   */
  pairing_render_cursor(battle,l);
  pairing_render_cursor(battle,r);
}

/* Type definition.
 */
 
const struct battle_type battle_type_pairing={
  .name="pairing",
  .objlen=sizeof(struct battle_pairing),
  .id=120,
  .strix_name=400,
  .no_article=0,
  .no_contest=0,
  .no_timeout=0,
  .support_pvp=1,
  .support_cvc=1,
  .update_during_report=0,
  .input=battle_input_dpad_a,
  .imageid_default=RID_image_caves,
  .del=_pairing_del,
  .init=_pairing_init,
  .update=_pairing_update,
  .render=_pairing_render,
};
