/* activity_princess.c
 * Activities related to rescuing the Princess and decrypting the gobins' puzzles.
 */
 
#include "activity_internal.h"

/* King: Behooves you to rescue the Princess, or recompenses you for doing so.
 */
 
static int king_cb_win(int optionid,void *userdata) {
  store_set_fld(NS_fld_rescued_princess,1);
  
  /* Kick off the rescued-the-princess cutscene before growing the purse.
   * Purse upgrades also have a cutscene, when you get the last one. (see activity_sidequests.c:begin_gold_book)
   * If this is the last one, we only want to play one cutscene, and the Princess takes precedence.
   * So get ours on the stack before touching the store.
   */
  struct modal_args_cutscene args={
    .strix_title=4,
    .context=CUTSCENE_CONTEXT_EXPECTEDISH,
  };
  struct modal *modal=modal_spawn(&modal_type_cutscene,&args,sizeof(args));
  
  int goldmax=store_get_fld16(NS_fld16_goldmax);
  goldmax+=100;
  store_set_fld16(NS_fld16_goldmax,goldmax);
  store_set_fld16(NS_fld16_gold,goldmax); // Also fill er up, as long as we're in there.
  bm_sound(RID_sound_treasure);
  
  /* Setting (goldmax) to its highest won't immediately trigger the gold book.
   * We need that to trigger so that the gold book's cutscene sees ours and knows to abort -- we're royalty, we take precedence.
   * A manual bm_poll_completion() does that nicely.
   */
  bm_poll_completion();
  
  return 1;
}

static void king_return_princess(struct sprite *king) {
  struct modal *modal=begin_dialogue(20,king); // "Hey thanks!"
  if (!modal) return;
  modal_dialogue_set_callback(modal,king_cb_win,king);
}

// null and (*near) nonzero if the princess exists but out of range.
struct sprite *find_princess(struct sprite *king,int *near) {
  struct sprite **spritep=GRP(monsterlike)->sprv;
  int i=GRP(monsterlike)->sprc;
  for (;i-->0;spritep++) {
    struct sprite *sprite=*spritep;
    if (sprite->defunct) continue;
    if (sprite->type!=&sprite_type_princess) continue;
    *near=1;
    double dx=sprite->x-king->x;
    double dy=sprite->y-king->y;
    double d2=dx*dx+dy*dy;
    double tolerance=5.0;
    tolerance*=tolerance;
    if (d2>tolerance) return 0;
    return sprite;
  }
  return 0;
}
 
void begin_king(struct sprite *sprite) {
  if (store_get_fld(NS_fld_princess_in_well)) {
    begin_dialogue(188,sprite); // "WHERE IS SHE?"
  } else if (store_get_fld(NS_fld_rescued_princess)) {
    begin_dialogue(32,sprite); // "Thanks again!"
  } else {
    int near=0;
    struct sprite *princess=find_princess(sprite,&near);
    if (princess) {
      sprite_kill_soon(princess);
      king_return_princess(sprite);
    } else if (near) {
      begin_dialogue(42,sprite); // "Where is she?"
    } else {
      begin_dialogue(33,sprite); // "Oh no Princess is kidnapped!"
    }
  }
}

/* Jaildoor: Unlock if we have the key.
 */
 
void begin_jaildoor() {
  if (store_get_fld(NS_fld_jailopen)) return;
  if (store_get_fld(NS_fld_jailkey)) {
    store_set_fld(NS_fld_jailopen,1);
    g.camera.mapsdirty=1;
    bm_sound(RID_sound_presto);
  }
}

/* Kidnap: The big cutscene where Dot gets kidnapped by goblins.
 */
 
static void kidnap_cb(void *userdata) {
  game_warp(RID_map_jail,NS_transition_fromblack);
  camera_update(0.010);
}
 
void begin_kidnap(struct sprite *sprite) {
  store_set_fld(NS_fld_kidnapped,1);
  if (store_get_fld(NS_fld_escaped)) {
    // It's possible to enter the goblins' cave via tunnels. If you do that and exit via the front door, the kidnapping bit will never happen.
    // Mainly because if this happens, it's fairly likely you're already leading the Princess.
    // Also comes up if you fly over the kidnap trigger, but that's a bug and I'm going to fix it eventually.
    return;
  }
  struct modal_args_cutscene args={
    .strix_title=3,
    .context=CUTSCENE_CONTEXT_INTERRUPT,
    .cb=kidnap_cb,
  };
  struct modal *modal=modal_spawn(&modal_type_cutscene,&args,sizeof(args));
  if (!modal) return;
  store_set_fld(NS_fld_kidnapped,1);
}

/* Escape: Nothing noticeable to the user, but as you leave the cave we set this flag.
 * It's so we know whether to spawn you next in jail or at home.
 * A crafty user might try to get out of jail by quitting and restarting the game.
 */
 
void begin_escape() {
  store_set_fld(NS_fld_escaped,1);
}

/* Exit cave: Similar to escape, but triggers every time when you leave the cave by its front door.
 * This is how we decide to spawn the princess outside instead of at her cell.
 * No such consideration if you take her out the secret door -- do something that stupid and you're on your own.
 * "escape" doesn't really need to exist now that we have this but whatever.
 */
 
void begin_exit_cave(struct sprite *hero) {
  int already=store_get_fld(NS_fld_princess_outside);
  int escorting=sprite_hero_is_escorting_princess(hero);
  if (escorting&&!already) {
    store_set_fld(NS_fld_princess_outside,1);
  }
}

/* Cryptmsg: One of the seven obelisks giving encrypted clues in the goblins' cave.
 */
 
void begin_cryptmsg(int which) {
  
  /* If we're in a dark room -- they all are -- require a nearby light source.
   * Camera figures out its lights on the fly and doesn't leave any useful residue for us.
   * Cryptmsg 3, north center of Skull Lake, is 103 m**2, and to my eye should be just barely outside.
   * Perfect! Let's call the threshold 100.
   */
  if (g.camera.darkness>0.0) {
    int lit=0;
    if (GRP(hero)->sprc>=1) {
      struct sprite *hero=GRP(hero)->sprv[0];
      struct sprite *nearlight=0;
      double neard2=999.999;
      struct sprite **qp=GRP(light)->sprv;
      int i=GRP(light)->sprc;
      for (;i-->0;qp++) {
        struct sprite *q=*qp;
        if (q->defunct) continue;
        double dx=q->x-hero->x;
        double dy=q->y-hero->y;
        double d2=dx*dx+dy*dy;
        if (d2<neard2) {
          nearlight=q;
          neard2=d2;
          if (d2<1.0) break;
        }
      }
      if (neard2<100.0) lit=1;
    }
    if (!lit) {
      begin_dialogue(45,0); // "Too dark"
      return;
    }
  }
  
  char msg[256];
  int msgc=cryptmsg_get(msg,sizeof(msg),which);
  if ((msgc<1)||(msgc>sizeof(msg))) return;
  
  struct modal_args_cryptmsg args={
    .src=msg,
    .srcc=msgc,
  };
  struct modal *modal=modal_spawn(&modal_type_cryptmsg,&args,sizeof(args));
}

/* Linguist: Offer help with translating Old Goblish, or show the things already purchased.
 * There's a special modal for the whole interaction; all we do is spawn it.
 */
 
void begin_linguist(struct sprite *sprite) {
  struct modal_args_linguist args={
    .speaker=sprite,
  };
  struct modal *modal=modal_spawn(&modal_type_linguist,&args,sizeof(args));
}

/* princess_home: Talk to the Princess after having rescued her.
 */
 
static int get_princess_battle() {

  /* The first three are mandatory.
   */
  if (!store_get_fld(NS_fld_princess_battle1)) return NS_battle_jumprope;
  if (!store_get_fld(NS_fld_princess_battle2)) return NS_battle_hopscotch;
  if (!store_get_fld(NS_fld_princess_battle3)) return NS_battle_rollerskates;

  /* Random selection from among those with STANDARD usage.
   */
  #define CANDIDATE_LIMIT 256
  const struct battle_type *candidatev[CANDIDATE_LIMIT];
  int candidatec=0;
  int id=1;
  for (;;id++) {
    const struct battle_type *type=battle_type_by_id(id);
    if (!type) break;
    int usage=battle_usage_by_id(id,1);
    if (usage!=BATTLE_USAGE_STANDARD) continue;
    candidatev[candidatec++]=type;
    if (id==NS_battle_armwrestling) fprintf(stderr,"!!! Princess might want to arm wrestle !!!\n");//XXX
    if (candidatec>=CANDIDATE_LIMIT) break;
  }
  #undef CANDIDATE_LIMIT
  if (candidatec<=0) return -1;
  const struct battle_type *type=candidatev[rand()%candidatec];
  return type->id;
}

static uint8_t get_princess_bias() {
  return 0x80;
}
 
static void cb_princess_battle(struct modal *modal,int outcome,void *userdata) {
  /* The only consequence is if the 3 required battles aren't won yet, mark one off.
   * We're free to give prizes and penalties too, if we ever feel like it.
   */
  if (outcome>0) {
    int fldid=NS_fld_princess_battle1;
    for (;fldid<=NS_fld_princess_battle3;fldid++) {
      if (!store_get_fld(fldid)) {
        store_set_fld(fldid,1);
        g.camera.mapsdirty=1;
        break;
      }
    }
  }
}
 
static void cb_princess_battle_final(struct modal *modal,int outcome,void *userdata) {
}

static int cb_princess_choose_walk(int optionid,void *userdata) {
  if ((optionid>=181)&&(optionid<=185)) {
    game_begin_activity(NS_activity_walk,optionid-181+NS_fld_walk1,userdata);
  }
  return 0;
}
 
static int cb_princess_home(int optionid,void *userdata) {
  switch (optionid) {
  
    case 175: { // play game
        int battleid=get_princess_battle();
        if (battleid<=0) {
          // Princess can politely decline. Not sure whether we'll use this.
          begin_dialogue(178,userdata);
        } else {
          struct modal_args_battle args={
            .battle=battleid,
            .args={
              .difficulty=0x80,
              .bias=get_princess_bias(),
              .lctl=1,
              .rctl=0,
              .lface=NS_face_dot,
              .rface=NS_face_princess,
              .imageid=-1, // Use the battle's default. Or we could give zero, and they'll be in the desert. Both sensible options.
            },
            .cb=cb_princess_battle,
            .cb_final=cb_princess_battle_final,
            .userdata=userdata,
          };
          struct modal *modal=modal_spawn(&modal_type_battle,&args,sizeof(args));
          if (!modal) break;
        }
      } break;
      
    case 176: { // take walk
        // Princess demands the first untaken walk if there is one. They are sequential.
        int fldid=NS_fld_walk1;
        for (;fldid<=NS_fld_walk5;fldid++) {
          if (!store_get_fld(fldid)) break;
        }
        if (fldid<=NS_fld_walk5) {
          game_begin_activity(NS_activity_walk,fldid,userdata);
        } else {
          // All walks are complete, so now you get to choose.
          struct modal_args_dialogue args={
            .rid=RID_strings_dialogue,
            .strix=179,
            .speaker=userdata,
            .cb=cb_princess_choose_walk,
            .userdata=userdata,
          };
          struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
          modal_dialogue_add_option_string(modal,RID_strings_dialogue,181);
          modal_dialogue_add_option_string(modal,RID_strings_dialogue,182);
          modal_dialogue_add_option_string(modal,RID_strings_dialogue,183);
          modal_dialogue_add_option_string(modal,RID_strings_dialogue,184);
          modal_dialogue_add_option_string(modal,RID_strings_dialogue,185);
        }
      } break;
      
    case 177: { // gossip
        char msg[256];
        int msgc=game_get_gossip(msg,sizeof(msg));
        if ((msgc<0)||(msgc>sizeof(msg))) msgc=0;
        struct modal_args_dialogue args={
          .text=msg,
          .textc=msgc,
          .speaker=userdata,
        };
        struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
      } break;
      
  }
  return 0;
}

static int cb_princess_revenge(int optionid,void *userdata) {
  int battleid=NS_battle_crying;
  struct modal_args_battle args={
    .battle=battleid,
    .args={
      .difficulty=0x80,
      .bias=0xf0,
      .lctl=1,
      .rctl=0,
      .lface=NS_face_dot,
      .rface=NS_face_princess,
      .imageid=-1, // Use the battle's default. Or we could give zero, and they'll be in the desert. Both sensible options.
    },
    .cb=cb_princess_battle,
    .cb_final=cb_princess_battle_final,
    .userdata=userdata,
  };
  modal_spawn(&modal_type_battle,&args,sizeof(args));
  return 1;
}
 
void begin_princess_home(struct sprite *sprite) {
  
  // If I'd been thrown in the well, get revenge before any of the usual activities.
  if (store_get_fld(NS_fld_princess_vengeful)) {
    store_set_fld(NS_fld_princess_vengeful,0);
    struct modal_args_dialogue args={
      .rid=RID_strings_dialogue,
      .strix=189,
      .speaker=sprite,
      .cb=cb_princess_revenge,
      .userdata=sprite,
    };
    modal_spawn(&modal_type_dialogue,&args,sizeof(args));
    return;
  }
  
  struct modal_args_dialogue args={
    .rid=RID_strings_dialogue,
    .strix=174,
    .speaker=sprite,
    .cb=cb_princess_home,
    .userdata=sprite,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  if (!modal) return;
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,175); // play game
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,176); // take walk
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,177); // gossip
}

/* Begin a named walk.
 */
 
static uint8_t princess_walk_argv[4]={0};
 
static int cb_begin_walk(int optionid,void *userdata) {
  int fldid=(int)(uintptr_t)userdata;
  
  /* Find the NPC sprite that started this.
   */
  struct sprite *speaker=0;
  struct sprite **spritep=GRP(update)->sprv;
  int spritei=GRP(update)->sprc;
  for (;spritei-->0;spritep++) {
    struct sprite *sprite=*spritep;
    if (sprite->rid!=RID_sprite_princess_home) continue;
    speaker=sprite;
    break;
  }
  if (!speaker) {
    fprintf(stderr,"%s:%d: Failed to locate Princess sprite.\n",__FILE__,__LINE__);
    return 0;
  }
  
  /* Spawn a real princess at the same location.
   * Then kill the speaker.
   */
  princess_walk_argv[1]=fldid>>8;
  princess_walk_argv[2]=fldid;
  struct sprite *princess=sprite_spawn(speaker->x,speaker->y,RID_sprite_princess,princess_walk_argv,sizeof(princess_walk_argv),0,0,0);
  if (!princess) {
    fprintf(stderr,"%s:%d: Failed to spawn Princess.\n",__FILE__,__LINE__);
    return 0;
  }
  sprite_kill_soon(speaker);
  
  return 0;
}
 
void begin_walk(struct sprite *sprite,int fldid) {
  if ((fldid<NS_fld_walk1)||(fldid>NS_fld_walk5)) return;
  struct text_insertion ins={
    .mode='r',
    .r={
      .rid=RID_strings_dialogue,
      .strix=fldid-NS_fld_walk1+181,
    },
  };
  char text[128];
  int textc=text_format_res(text,sizeof(text),RID_strings_dialogue,180,&ins,1);
  if ((textc<1)||(textc>sizeof(text))) {
    cb_begin_walk(0,(void*)(uintptr_t)fldid);
    return;
  }
  struct modal_args_dialogue args={
    .text=text,
    .textc=textc,
    .speaker=sprite,
    .cb=cb_begin_walk,
    .userdata=(void*)(uintptr_t)fldid,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  if (!modal) return;
}
