/* sprite_battlepass.c
 * NPC that triggers a battle on contact, and once defeated, moves aside.
 * We use the "monster" command to configure the battle (radius and speed are ignored).
 * And the "battlepass" command to configure dialogue and flag.
 */
 
#include "game/bellacopia.h"

struct sprite_battlepass {
  struct sprite hdr;
  
  int battleid; // Zero is legal for no battle, maybe you just want a blockage that talks and moves with a flag.
  int strix_name; // strings:battle
  int fldid;
  int strix_prompt; // strings:dialogue; zero means no prompt
  int strix_after; // strings:dialogue; if (fldid) set
  int strix_fight; // strings:dialogue; zero means no options
  int strix_cancel; // strings:dialogue
  int windx,windy; // Move so far, when field is set.
  
  double x0,y0;
  int listener;
  int won; // State of my flag.
};

#define SPRITE ((struct sprite_battlepass*)sprite)

/* Cleanup.
 */
 
static void _battlepass_del(struct sprite *sprite) {
  store_unlisten(SPRITE->listener);
}

/* Store callback.
 */
 
static void battlepass_cb_store(char type,int id,int value,void *userdata) {
  struct sprite *sprite=userdata;
  if ((type=='f')&&(id==SPRITE->fldid)) {
    sprite->x=SPRITE->x0;
    sprite->y=SPRITE->y0;
    if (SPRITE->won=value) {
      sprite->x+=SPRITE->windx;
      sprite->y+=SPRITE->windy;
    }
  }
}

/* Init.
 */
 
static int _battlepass_init(struct sprite *sprite) {
  SPRITE->x0=sprite->x;
  SPRITE->y0=sprite->y;
  
  /* Read commands.
   */
  struct cmdlist_reader reader;
  if (sprite_reader_init(&reader,sprite->cmd,sprite->cmdc)>=0) {
    struct cmdlist_entry cmd;
    while (cmdlist_reader_next(&cmd,&reader)>0) {
      switch (cmd.opcode) {
        case CMD_sprite_monster: {
            SPRITE->battleid=(cmd.arg[0]<<8)|cmd.arg[1];
            SPRITE->strix_name=(cmd.arg[4]<<8)|cmd.arg[5];
          } break;
        case CMD_sprite_battlepass: {
            SPRITE->fldid=(cmd.arg[0]<<8)|cmd.arg[1];
            SPRITE->strix_prompt=(cmd.arg[2]<<8)|cmd.arg[3];
            SPRITE->strix_after=(cmd.arg[4]<<8)|cmd.arg[5];
            SPRITE->strix_fight=(cmd.arg[6]<<8)|cmd.arg[7];
            SPRITE->strix_cancel=(cmd.arg[8]<<8)|cmd.arg[9];
            SPRITE->windx=(int8_t)(cmd.arg[10]);
            SPRITE->windy=(int8_t)(cmd.arg[11]);
          } break;
      }
    }
  }
  
  /* If we have a field, set up the listener and apply initial state if already set.
   */
  if (SPRITE->fldid) {
    if ((SPRITE->listener=store_listen('f',battlepass_cb_store,sprite))<1) return -1;
    if (store_get_fld(SPRITE->fldid)) battlepass_cb_store('f',SPRITE->fldid,1,sprite);
  }
  
  return 0;
}

/* Update.
 */
 
static void _battlepass_update(struct sprite *sprite,double elapsed) {
  if (GRP(hero)->sprc>=1) {
    struct sprite *hero=GRP(hero)->sprv[0];
    double dx=hero->x-sprite->x;
    if (dx<=-0.5) sprite->xform=EGG_XFORM_XREV;
    else if (dx>=0.5) sprite->xform=0;
  }
}

/* Callback from battle.
 */
 
static void battlepass_cb_battle(struct modal *modal,int outcome,void *userdata) {
  struct sprite *sprite=userdata;
  if (outcome<0) {
    modal_battle_add_consequence(modal,NS_itemid_heart,-1);
  } else if (outcome>0) {
    if (SPRITE->fldid) store_set_fld(SPRITE->fldid,1);
    //TODO We can award prizes here, no problemo. Not sure whether we want to.
  }
}
 
static void battlepass_cb_final(struct modal *modal,int outcome,void *userdata) {
  struct sprite *sprite=userdata;
  if (outcome<0) {
    game_hurt_hero();
  }
}

/* Begin battle.
 */
 
static void battlepass_begin_battle(struct sprite *sprite) {

  // No battle configured, that's fine, just don't do anything.
  if (!SPRITE->battleid) return;
  
  struct modal_args_battle args={
    .battle=SPRITE->battleid,
    .args={
      .difficulty=0x80,
      .bias=bm_battle_bias(SPRITE->battleid),
      .lctl=1,
      .rctl=0,
      .lface=NS_face_dot,
      .rface=NS_face_monster,
      .imageid=0, // Ask the camera.
      .no_store=0,
    },
    .cb=battlepass_cb_battle,
    .cb_final=battlepass_cb_final,
    .userdata=sprite,
    .left_name=0, // See lctl.
    .right_name=SPRITE->strix_name,
    .skip_prompt=0,
    .nameless_prompt=0,
    .skip_outtro=0,
  };
  struct modal *modal=modal_spawn(&modal_type_battle,&args,sizeof(args));
  if (!modal) return;
}

/* Callback from initial dialogue.
 */
 
static int battlepass_cb_prompt(int optionid,void *userdata) {
  struct sprite *sprite=userdata;
  if (optionid==SPRITE->strix_fight) {
    battlepass_begin_battle(sprite);
  }
  return 0;
}

/* Collide.
 */
 
static void _battlepass_collide(struct sprite *sprite,struct sprite *hero) {
  if (!hero||(hero->type!=&sprite_type_hero)) return;
  
  /* If we have a prompt, open a dialogue modal.
   */
  int strix_prompt=SPRITE->won?SPRITE->strix_after:SPRITE->strix_prompt;
  if (strix_prompt) {
    struct modal_args_dialogue args={
      .rid=RID_strings_dialogue,
      .strix=strix_prompt,
      .speaker=sprite,
      .cb=battlepass_cb_prompt,
      .userdata=sprite,
    };
    struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
    if (!modal) return;
    // Options are optional:
    if (SPRITE->strix_fight) modal_dialogue_add_option_string(modal,RID_strings_dialogue,SPRITE->strix_fight);
    if (SPRITE->strix_cancel) modal_dialogue_add_option_string(modal,RID_strings_dialogue,SPRITE->strix_cancel);
    return;
  }
  
  /* No prompt, go straight to battle.
   * This will gently noop if no battle is configured (which is perfectly legal).
   */
  battlepass_begin_battle(sprite);
}

/* Type definition.
 */
 
const struct sprite_type sprite_type_battlepass={
  .name="battlepass",
  .objlen=sizeof(struct sprite_battlepass),
  .del=_battlepass_del,
  .init=_battlepass_init,
  .update=_battlepass_update,
  .collide=_battlepass_collide,
};
