/* sprite_npc.c
 * Stationary sprite that triggers an activity on contact.
 * I've unwisely overloaded this with a lot of extra behavior -- avoid adding new ones.
 */

#include "game/bellacopia.h"
#include "game/race/race.h"

#define COOLDOWN 0.500

struct sprite_npc {
  struct sprite hdr;
  int activity;
  int activity_arg;
  int noxform;
  double cooldown;
  int store_listener;
  uint8_t tileid0;
  int target_princess;
  int animate;
  double animclock;
};

#define SPRITE ((struct sprite_npc*)sprite)

/* Delete.
 */
 
static void _npc_del(struct sprite *sprite) {
  store_unlisten(SPRITE->store_listener);
}

/* Prepare Moon Song.
 * Set her tile if won, and if not, install a listener in case it changes.
 * Our nature is that we will always be present when that field gets set.
 */
 
static void npc_moonsong_cb(char type,int id,int value,void *userdata) {
  struct sprite *sprite=userdata;
  if ((type=='f')&&value&&(id==race_fld_by_id(SPRITE->activity_arg))) {
    sprite->tileid=SPRITE->tileid0+1;
  }
}
 
static void npc_prepare_moonsong(struct sprite *sprite) {
  int fld=race_fld_by_id(SPRITE->activity_arg);
  if (!fld) return;
  if (store_get_fld(fld)) {
    sprite->tileid=SPRITE->tileid0+1;
  } else {
    SPRITE->store_listener=store_listen('f',npc_moonsong_cb,sprite);
  }
}

/* Mr and Mrs Rabbit.
 * Similar to Moon Song, we're very likely to be present when our flag changes.
 * Can't imagine why a user would do this, but they can undo and turn the flag off, be ready for it.
 */
 
static void npc_mr_mrs_rabbit_reunited(struct sprite *sprite) {
  if (sprite->tileid==SPRITE->tileid0) {
    sprite->tileid=SPRITE->tileid0+0x10;
    if (SPRITE->activity_arg==2) { // mrs
      sprite->x-=0.5;
      struct sprite *heart=sprite_spawn(sprite->x-0.5,sprite->y-1.0,RID_sprite_heart_ornament,0,0,0,0,0);
    } else { // mr
      sprite->x+=0.5;
    }
  }
}

static void npc_mr_mrs_rabbit_tragically_torn_asunder(struct sprite *sprite) {
  if (sprite->tileid==SPRITE->tileid0+0x10) {
    sprite->tileid=SPRITE->tileid0;
    if (SPRITE->activity_arg==2) {
      sprite->x+=0.5;
      // Remove the heart ornament if we find one.
      struct sprite **otherp=GRP(visible)->sprv;
      int otheri=GRP(visible)->sprc;
      for (;otheri-->0;otherp++) {
        struct sprite *other=*otherp;
        if (other->rid==RID_sprite_heart_ornament) {
          sprite_kill_soon(other);
        }
      }
    } else {
      sprite->x-=0.5;
    }
  }
}
 
static void npc_mr_mrs_rabbit_cb(char type,int id,int value,void *userdata) {
  struct sprite *sprite=userdata;
  if ((type=='f')&&(id==NS_fld_surveyor_complete)) {
    if (value) npc_mr_mrs_rabbit_reunited(sprite);
    else npc_mr_mrs_rabbit_tragically_torn_asunder(sprite);
  }
}

static void npc_prepare_mr_mrs_rabbit(struct sprite *sprite) {
  if (store_get_fld(NS_fld_surveyor_complete)) {
    npc_mr_mrs_rabbit_reunited(sprite);
  } else {
    SPRITE->store_listener=store_listen('f',npc_mr_mrs_rabbit_cb,sprite);
  }
}

/* Spawn the reward for walking the Princess.
 * These are highly transient. If you don't pick it up during this visit, you don't get it.
 * There must be a battlemark command with id 1, we'll put the treasure there.
 */
 
static uint8_t npc_princess_reward_args[4]={0,0,NS_fld_alsozero>>8,NS_fld_alsozero};
 
static void npc_princess_spawn_reward(struct sprite *sprite,int fldid) {

  switch (fldid) {
    case NS_fld_walk1: npc_princess_reward_args[0]=NS_itemid_greenfish; npc_princess_reward_args[1]=10; break;
    case NS_fld_walk2: npc_princess_reward_args[0]=NS_itemid_vanishing; npc_princess_reward_args[1]= 5; break;
    case NS_fld_walk3: npc_princess_reward_args[0]=NS_itemid_bomb;      npc_princess_reward_args[1]= 5; break;
    case NS_fld_walk4: npc_princess_reward_args[0]=NS_itemid_redfish;   npc_princess_reward_args[1]= 5; break;
    case NS_fld_walk5: npc_princess_reward_args[0]=NS_itemid_gold;      npc_princess_reward_args[1]=40; break;
    default: return;
  }

  const struct map *map=map_by_sprite_position(sprite->x,sprite->y,sprite->z);
  if (!map) return;
  struct cmdlist_reader reader={.v=map->cmd,.c=map->cmdc};
  struct cmdlist_entry cmd;
  while (cmdlist_reader_next(&cmd,&reader)>0) {
    switch (cmd.opcode) {
      case CMD_map_battlemark: {
          int bmid=(cmd.arg[2]<<8)|cmd.arg[3];
          if (bmid==1) {
            double x=map->lng*NS_sys_mapw+cmd.arg[0]+0.5;
            double y=map->lat*NS_sys_maph+cmd.arg[1]+0.5;
            sprite_spawn(x,y,RID_sprite_treasure,npc_princess_reward_args,4,0,0,0);
            return;
          }
        } break;
    }
  }
}

/* princess_home: Hide if not rescued yet.
 * Important that we hide, and not destroy, since she does get delivered while this sprite is present.
 */
 
static void npc_princess_home_cb(char type,int id,int value,void *userdata) {
  struct sprite *sprite=userdata;
  if ((type=='f')&&(id==NS_fld_rescued_princess)&&value) {
    sprite_group_add(GRP(visible),sprite);
    sprite_group_add(GRP(solid),sprite);
    sprite_group_add(GRP(grabbable),sprite);
    sprite_group_add(GRP(moveable),sprite);
  }
}
 
static int npc_prepare_princess_home(struct sprite *sprite) {

  if (store_get_fld(NS_fld_princess_in_well)) return -1; // Nope, I'm not here.

  int rescued=store_get_fld(NS_fld_rescued_princess);

  /* If there's a princess sprite in play, Dot was taking her for a walk.
   * Kill that princess and let me take over.
   * If the walk was successful, set the appropriate flag.
   */
  if (rescued) {
    struct sprite **otherp=GRP(update)->sprv;
    int i=GRP(update)->sprc;
    for (;i-->0;otherp++) {
      struct sprite *other=*otherp;
      if (other->type==&sprite_type_princess) {
        int fldid=sprite_princess_get_target_if_successful(other);
        if (fldid) {
          store_set_fld(fldid,1);
          npc_princess_spawn_reward(sprite,fldid);
        }
        sprite_kill_soon(other);
        hero_dont_respawn_princess();
      }
    }
  }

  if (rescued) {
    // We're already rescued, great, we're just a regular NPC now.
  } else {
    // Not rescued yet. Install a listener and neutralize until it fires.
    SPRITE->store_listener=store_listen('f',npc_princess_home_cb,sprite);
    sprite_group_remove(GRP(visible),sprite);
    sprite_group_remove(GRP(solid),sprite);
    sprite_group_remove(GRP(grabbable),sprite);
    sprite_group_remove(GRP(moveable),sprite);
  }
  return 0;
}

/* Init.
 */
 
static int _npc_init(struct sprite *sprite) {
  SPRITE->tileid0=sprite->tileid;
  SPRITE->activity=(sprite->arg[0]<<8)|sprite->arg[1];
  SPRITE->activity_arg=(sprite->arg[2]<<8)|sprite->arg[3];
  if (game_activity_sprite_should_abort(SPRITE->activity,SPRITE->activity_arg,sprite->type)) return -1;
  
  /* Added a wee convenience so NPC sprites can use the `monster` command and take no args from the spawn point.
   * So we can copy a monster sprite and just change its type.
   */
  if (!SPRITE->activity) {
    struct cmdlist_reader reader;
    if (sprite_reader_init(&reader,sprite->cmd,sprite->cmdc)>=0) {
      struct cmdlist_entry cmd;
      while (cmdlist_reader_next(&cmd,&reader)>0) {
        switch (cmd.opcode) {
          case CMD_sprite_monster: {
              int battleid=(cmd.arg[0]<<8)|cmd.arg[1];
              int name=(cmd.arg[4]<<8)|cmd.arg[5]; // Can we get this out to modal_battle?
              SPRITE->activity=NS_activity_battle;
              SPRITE->activity_arg=battleid;
            } break;
        }
      }
    }
  }
  
  /* Certain activities imply tileid+1 when some flag is set, or a similar change.
   */
  switch (SPRITE->activity) {
    // If we know the flag won't change while the sprite is alive, keep it simple:
    case NS_activity_logproblem1: if (store_get_fld(NS_fld_mayor)) sprite->tileid+=1; break;
    case NS_activity_logproblem2: if (store_get_fld(NS_fld_mayor)) sprite->tileid+=1; break;
    // But most such sprites should prepare to react to flag changes on the fly:
    case NS_activity_moonsong: npc_prepare_moonsong(sprite); break;
    case NS_activity_mr_mrs_rabbit: npc_prepare_mr_mrs_rabbit(sprite); break;
    case NS_activity_princess_home: if (npc_prepare_princess_home(sprite)<0) return -1; break;
  }
  
  struct cmdlist_reader reader;
  if (sprite_reader_init(&reader,sprite->cmd,sprite->cmdc)>=0) {
    struct cmdlist_entry cmd;
    while (cmdlist_reader_next(&cmd,&reader)>0) {
      switch (cmd.opcode) {
        case CMD_sprite_noxform: SPRITE->noxform=1; break;
      }
    }
  }
  
  /* A few extra concerns for the handmaiden.
   */
  if (sprite->rid==RID_sprite_handmaiden) {
    SPRITE->target_princess=1;
    SPRITE->animate=1;
    sprite->y-=3.0/16.0;
  }
  
  return 0;
}

/* If there's a princess, set my xform to look at her.
 * Otherwise, pull me from the solid and visible groups.
 */
 
static void npc_target_princess(struct sprite *sprite) {
  struct sprite *princess=0;
  struct sprite **otherp=GRP(solid)->sprv;
  int otheri=GRP(solid)->sprc;
  for (;otheri-->0;otherp++) {
    struct sprite *other=*otherp;
    if (other->type==&sprite_type_npc) {
      struct sprite_npc *OTHER=(struct sprite_npc*)other;
      if (OTHER->activity==NS_activity_princess_home) {
        princess=other;
        break;
      }
    }
  }
  if (!princess) {
    sprite_group_remove(GRP(solid),sprite);
    sprite_group_remove(GRP(visible),sprite);
  } else {
    sprite_group_add(GRP(solid),sprite);
    sprite_group_add(GRP(visible),sprite);
    if (princess->x<sprite->x) sprite->xform=EGG_XFORM_XREV;
    else sprite->xform=0;
  }
}

/* Update.
 */
 
static void _npc_update(struct sprite *sprite,double elapsed) {
  if (SPRITE->cooldown>0.0) {
    SPRITE->cooldown-=elapsed;
  }
  if (SPRITE->animate) {
    if ((SPRITE->animclock-=elapsed)<=0.0) {
      SPRITE->animclock+=0.200;
      if (sprite->tileid==SPRITE->tileid0) sprite->tileid++;
      else sprite->tileid--;
    }
  }
  if (SPRITE->target_princess) {
    npc_target_princess(sprite);
  } else if (!SPRITE->noxform) {
    if (GRP(hero)->sprc>0) {
      struct sprite *hero=GRP(hero)->sprv[0];
      double dx=hero->x-sprite->x;
      if (dx<-0.5) sprite->xform=EGG_XFORM_XREV;
      else if (dx>0.5) sprite->xform=0;
    }
  }
}

/* Collide.
 */
 
static void _npc_collide(struct sprite *sprite,struct sprite *other) {
  if (SPRITE->cooldown>0.0) return;
  if (other->type==&sprite_type_hero) {
    game_begin_activity(SPRITE->activity,SPRITE->activity_arg,sprite);
    SPRITE->cooldown=COOLDOWN;
    sprite_hero_unanimate(other);
  }
}

/* Type definition.
 */
 
const struct sprite_type sprite_type_npc={
  .name="npc",
  .objlen=sizeof(struct sprite_npc),
  .del=_npc_del,
  .init=_npc_init,
  .update=_npc_update,
  .collide=_npc_collide,
};

/* Public accessors.
 */
 
int sprite_npc_get_activity(const struct sprite *sprite) {
  if (!sprite||(sprite->type!=&sprite_type_npc)) return 0;
  return SPRITE->activity;
}
