#include "hero_internal.h"

/* Nonzero if a given item in progress should prevent us from walking.
 */
 
static int item_prevents_motion(uint8_t itemid) {
  switch (itemid) {
    case NS_itemid_wand:
    case NS_itemid_fishpole:
    case NS_itemid_hookshot:
    case NS_itemid_potion:
    case NS_itemid_telescope:
    case NS_itemid_busstop:
    case NS_itemid_marionette:
    case NS_itemid_snowglobe:
    case NS_itemid_stick:
    case NS_itemid_shovel:
      return 1;
  }
  return 0;
}

/* Enter or exit walking state.
 * Caller must check and don't call if redundant.
 */
 
static void hero_begin_walk(struct sprite *sprite) {
  SPRITE->walking=1;
  SPRITE->walkanimclock=0.0;
  SPRITE->walkanimframe=0;
}
 
static void hero_end_walk(struct sprite *sprite) {
  SPRITE->walking=0;
}

/* Poll dpad.
 * Fires state changes as warranted.
 */
 
static void hero_motion_update_input(struct sprite *sprite) {

  /* Is an item suppressing motion? If so, end walking and get out.
   */
  if (SPRITE->itemid_in_progress&&item_prevents_motion(SPRITE->itemid_in_progress)) {
    if (SPRITE->walking) hero_end_walk(sprite);
    return;
  }
  
  /* Poll dpad.
   */
  int nindx=0,nindy=0;
  switch (g.input[0]&(EGG_BTN_LEFT|EGG_BTN_RIGHT)) {
    case EGG_BTN_LEFT: nindx=-1; break;
    case EGG_BTN_RIGHT: nindx=1; break;
  }
  switch (g.input[0]&(EGG_BTN_UP|EGG_BTN_DOWN)) {
    case EGG_BTN_UP: nindy=-1; break;
    case EGG_BTN_DOWN: nindy=1; break;
  }
  
  /* Dpad clear, we are not walking.
   */
  if (!nindx&&!nindy) {
    SPRITE->indx=SPRITE->indy=0;
    if (SPRITE->walking) hero_end_walk(sprite);
    return;
  }
  
  /* Ensure (faced) agrees with (nind).
   * A fresh stroke on the dpad should always change direction.
   * And she must never face a direction not held, unless nothing is held.
   */
  if (nindx&&(nindx!=SPRITE->indx)) {
    SPRITE->facedx=nindx;
    SPRITE->facedy=0;
  } else if (nindy&&(nindy!=SPRITE->indy)) {
    SPRITE->facedx=0;
    SPRITE->facedy=nindy;
  } else if (!nindx) {
    SPRITE->facedx=0;
    SPRITE->facedy=nindy;
  } else if (!nindy) {
    SPRITE->facedx=nindx;
    SPRITE->facedy=0;
  } else if (nindx&&(nindx==-SPRITE->facedx)) { // I don't think these clauses will be necessary. Just for safety.
    SPRITE->facedx=nindx;
  } else if (nindy&&(nindy==-SPRITE->facedy)) {
    SPRITE->facedy=nindy;
  }
  if (SPRITE->facedx) SPRITE->broomdx=SPRITE->facedx;
  
  /* Commit the new state, and begin walking if we aren't yet.
   */
  SPRITE->indx=nindx;
  SPRITE->indy=nindy;
  if (!SPRITE->walking) hero_begin_walk(sprite);
}

/* Off-axis correction, when walking is fully prevented.
 */
 
#define FUDGE_TOLERANCE 0.333
#define FUDGE_SPEED 1.000
 
static int hero_fudge_horz(struct sprite *sprite,double elapsed) {
  int moved=0;
  double whole,fract;
  fract=modf(sprite->x,&whole);
  double dx=0.5-fract;
  if (dx<-FUDGE_TOLERANCE) return 0;
  if (dx>FUDGE_TOLERANCE) return 0;
  double target=whole+0.5;
  if (dx<0.0) {
    moved=sprite_move(sprite,-FUDGE_SPEED*elapsed,0.0);
    if (sprite->x<target) { sprite->x=target; moved=0; }
  } else if (dx>0.0) {
    moved=sprite_move(sprite,FUDGE_SPEED*elapsed,0.0);
    if (sprite->x>target) { sprite->x=target; moved=0; }
  }
  return moved;
}
 
static int hero_fudge_vert(struct sprite *sprite,double elapsed) {
  int moved=0;
  double whole,fract;
  fract=modf(sprite->y,&whole);
  double dy=0.5-fract;
  if (dy<-FUDGE_TOLERANCE) return 0;
  if (dy>FUDGE_TOLERANCE) return 0;
  double target=whole+0.5;
  if (dy<0.0) {
    moved=sprite_move(sprite,0.0,-FUDGE_SPEED*elapsed);
    if (sprite->y<target) { sprite->y=target; moved=0; }
  } else if (dy>0.0) {
    moved=sprite_move(sprite,0.0,FUDGE_SPEED*elapsed);
    if (sprite->y>target) { sprite->y=target; moved=0; }
  }
  return moved;
}

/* Hero has bumped something and is standing on a door.
 * Return nonzero if we should trigger the door.
 * (x,y) and (blx,bly) are relative to (map).
 */
 
static int hero_allow_reverse_door_mitigation(struct sprite *sprite,const struct map *map,int x,int y,int blx,int bly) {

  // Either point OOB, shouldn't happen, but decline and abort.
  if ((blx<0)||(blx>=NS_sys_mapw)||(bly<0)||(bly>=NS_sys_maph)) return 0;
  if ((x<0)||(x>=NS_sys_mapw)||(y<0)||(y>=NS_sys_maph)) return 0;
  
  // The thing we bumped into must be solid. Not, eg, the bus.
  uint8_t physics=map->physics[map->v[bly*NS_sys_mapw+blx]];
  switch (physics) {
    case NS_physics_solid:
    case NS_physics_grabbable:
      break;
    default: return 0;
  }
  
  // The opposite side must be passable. We only want the inside of the door, not its frame.
  int opx=x-(blx-x);
  int opy=y-(bly-y);
  if ((opx>=0)&&(opy>=0)&&(opx<NS_sys_mapw)&&(opy<NS_sys_maph)) {
    physics=map->physics[map->v[opy*NS_sys_mapw+opx]];
    switch (physics) {
      case NS_physics_vacant:
      case NS_physics_safe:
      case NS_physics_ice:
        break;
      default: return 0;
    }
  }

  return 1;
}

/* Just collided with a wall.
 * Scan for any bump activities and trigger them.
 */
 
static void hero_check_bumps(struct sprite *sprite) {

  /* We are checking a rectangle, not just one cell.
   * It should end up 1 cell wide in the facing axis, and 2 in the other (or 1 if you're cell-aligned).
   * Clamp to map boundaries as an optimization. We'll avoid bump triggers on map edges.
   */
  int wl,wt,wr,wb; // In world meters.
  if (SPRITE->facedx) {
    wl=wr=(int)(sprite->x+SPRITE->facedx);
    wt=(int)(sprite->y+sprite->hbt);
    wb=(int)(sprite->y+sprite->hbb);
    int mt=wt/NS_sys_maph;
    int mb=wb/NS_sys_maph;
    if (mt!=mb) wt=wb=(int)sprite->y;
  } else {
    wl=(int)(sprite->x+sprite->hbl);
    wr=(int)(sprite->x+sprite->hbr);
    wt=wb=(int)(sprite->y+SPRITE->facedy);
    int ml=wl/NS_sys_mapw;
    int mr=wr/NS_sys_maph;
    if (ml!=mr) ml=mr=(int)sprite->x;
  }
  
  struct map *map=map_by_sprite_position(wl,wt,sprite->z);
  if (!map) return;
  int ml=wl%NS_sys_mapw;
  int mr=wr%NS_sys_mapw;
  int mt=wt%NS_sys_maph;
  int mb=wb%NS_sys_maph;
  int mex=((int)sprite->x)%NS_sys_mapw;
  int mey=((int)sprite->y)%NS_sys_maph;
  
  struct cmdlist_reader reader={.v=map->cmd,.c=map->cmdc};
  struct cmdlist_entry cmd;
  while (cmdlist_reader_next(&cmd,&reader)>0) {
    switch (cmd.opcode) {
      case CMD_map_bump: {
          if ((cmd.arg[0]<ml)||(cmd.arg[0]>mr)) break;
          if ((cmd.arg[1]<mt)||(cmd.arg[1]>mb)) break;
          int activity=(cmd.arg[2]<<8)|cmd.arg[3];
          int rid=(cmd.arg[4]<<8)|cmd.arg[5];
          int strix=(cmd.arg[6]<<8)|cmd.arg[7];
          if (activity) {
            game_begin_activity(activity,rid,0);
          } else {
            int speakerx=(int)((sprite->x+SPRITE->facedx)*NS_sys_tilesize)-g.camera.rx;
            int speakery=(int)((sprite->y+SPRITE->facedy)*NS_sys_tilesize)-g.camera.ry;
            struct modal_args_dialogue args={
              .rid=rid,
              .strix=strix,
              .speakerx=speakerx,
              .speakery=speakery,
            };
            modal_spawn(&modal_type_dialogue,&args,sizeof(args));
          }
        } break;
      case CMD_map_busstop: {
          if ((cmd.arg[0]<ml)||(cmd.arg[0]>mr)) break;
          if ((cmd.arg[1]<mt)||(cmd.arg[1]>mb)) break;
          int busstop=(cmd.arg[2]<<8)|cmd.arg[3];
          game_begin_activity(NS_activity_busstop,busstop,0);
        } break;
      case CMD_map_door:
      case CMD_map_burieddoor: {
          if (cmd.arg[0]!=mex) break;
          if (cmd.arg[1]!=mey) break;
          int rid=(cmd.arg[2]<<8)|cmd.arg[3];
          int dstx=cmd.arg[4];
          int dsty=cmd.arg[5];
          int fld=(cmd.arg[6]<<8)|cmd.arg[7];
          if ((cmd.opcode==CMD_map_burieddoor)&&!store_get_fld(fld)) break;
          int blx=cmd.arg[0]+SPRITE->facedx;
          int bly=cmd.arg[1]+SPRITE->facedy;
          if (hero_allow_reverse_door_mitigation(sprite,map,mex,mey,blx,bly)) {
            SPRITE->ignoreqx=SPRITE->ignoreqy=-1;
            _hero_tread_poi(sprite,cmd.opcode,cmd.arg,cmd.argc);
          }
        } break;
      case CMD_map_flammable: { // Bump into a flammable with a match burning, it burns and your match goes out.
          if (SPRITE->matchclock<=0.0) break;
          if ((cmd.arg[0]<ml)||(cmd.arg[0]>mr)) break;
          if ((cmd.arg[1]<mt)||(cmd.arg[1]>mb)) break;
          int fldid=(cmd.arg[2]<<8)|cmd.arg[3];
          store_set_fld(fldid,1);
          g.camera.mapsdirty=1;
          SPRITE->matchclock=0.0;
          sprite_group_remove(GRP(light),sprite);
        } break;
      case CMD_map_flammable2: { // flammable2 same as flammable, but a wider range.
          if (SPRITE->matchclock<=0.0) break;
          if ((cmd.arg[0]<ml-1)||(cmd.arg[0]>mr)) break;
          if ((cmd.arg[1]<mt)||(cmd.arg[1]>mb)) break;
          int fldid=(cmd.arg[2]<<8)|cmd.arg[3];
          store_set_fld(fldid,1);
          g.camera.mapsdirty=1;
          SPRITE->matchclock=0.0;
          sprite_group_remove(GRP(light),sprite);
        } break;
    }
  }
}

/* Update motion, main entry point.
 */
 
void hero_motion_update(struct sprite *sprite,double elapsed) {

  /* Sliding?
   * Do update input, do let the face direction change. But then immediately nix (walking).
   */
  if (SPRITE->sliding) {
    hero_motion_update_input(sprite);
    SPRITE->walking=0;
    double speed=8.0*elapsed;
    if (!sprite_move(sprite,SPRITE->slidedx*speed,SPRITE->slidedy*speed)) {
      SPRITE->sliding=0;
      SPRITE->blocked=1;
      if (SPRITE->slidetime>=0.250) {
        bm_sound(RID_sound_bump);
        hero_check_bumps(sprite);
      }
    } else {
      SPRITE->slidetime+=elapsed;
    }
    return;
  }

  hero_motion_update_input(sprite);
  if (!SPRITE->walking) {
    SPRITE->blocked=0;
    return;
  }
  
  if (SPRITE->onice&&!SPRITE->blocked&&(SPRITE->itemid_in_progress!=NS_itemid_broom)) {
    SPRITE->sliding=1;
    SPRITE->slidedx=SPRITE->facedx;
    SPRITE->slidedy=SPRITE->facedy;
    SPRITE->slidetime=0.0;
    SPRITE->walking=0;
    return;
  }
  
  if ((SPRITE->walkanimclock-=elapsed)<=0.0) {
    SPRITE->walkanimclock+=0.150;
    if (++(SPRITE->walkanimframe)>=4) SPRITE->walkanimframe=0;
  }
  
  double speed=6.0*elapsed;
  if (SPRITE->itemid_in_progress==NS_itemid_broom) {
    speed=12.0*elapsed;
  }
  if (!sprite_move(sprite,SPRITE->indx*speed,SPRITE->indy*speed)) {
    // If she's trying to move cardinally, perform an off-axis correction.
    int fudged=0;
    if (SPRITE->indx&&!SPRITE->indy) fudged=hero_fudge_vert(sprite,elapsed);
    else if (!SPRITE->indx&&SPRITE->indy) fudged=hero_fudge_horz(sprite,elapsed);
    if (!SPRITE->blocked) {
      bm_sound(RID_sound_bump);
      SPRITE->blocked=1;
      hero_check_bumps(sprite);
    }
  } else {
    if (SPRITE->blocked) {
      SPRITE->blocked=0;
    }
  }
}
