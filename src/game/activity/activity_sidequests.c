/* activity_sidequests.c
 * Side quests that aren't involved enough to warrant their own file.
 */
 
#include "activity_internal.h"
#include "game/race/race.h"

/* Toll Troll (the main quest one).
 */
 
int tolltroll_get_appearance() {

  // Already paid?
  if (store_get_fld(NS_fld_toll_paid)) return 0;
  
  // We want the thing they don't have. Check all three.
  if (!store_get_itemid(NS_itemid_stick)) return NS_itemid_stick;
  if (!store_get_itemid(NS_itemid_compass)) return NS_itemid_compass;
  if (!store_get_itemid(NS_itemid_candy)) return NS_itemid_candy;
  
  // If they have all three things, prefer one that we've asked for already.
  if (store_get_fld(NS_fld_toll_stick_requested)) return NS_itemid_stick;
  if (store_get_fld(NS_fld_toll_compass_requested)) return NS_itemid_compass;
  if (store_get_fld(NS_fld_toll_candy_requested)) return NS_itemid_candy;
  
  // All three things are equally available and desirable, so ask for my very favorite: the stick.
  return NS_itemid_stick;
}

void begin_tolltroll(struct sprite *sprite,int appearance) {
  if (!appearance) return;

  // Have the item I'm looking for? Great, we're done.
  struct invstore *invstore=store_get_itemid(appearance);
  if (invstore&&(invstore->quantity||!invstore->limit)) {
    const struct item_detail *detail=item_detail_for_itemid(appearance);
    if (!detail) return;
    if (invstore->limit) {
      invstore->quantity--;
    } else {
      invstore->itemid=invstore->limit=invstore->quantity=0;
    }
    store_broadcast('i',appearance,0);
    struct text_insertion ins={.mode='r',.r={.rid=RID_strings_item,.strix=detail->strix_name}};
    struct modal_args_dialogue args={
      .rid=RID_strings_dialogue,
      .strix=21,
      .speaker=sprite,
      .insv=&ins,
      .insc=1,
    };
    modal_spawn(&modal_type_dialogue,&args,sizeof(args));
    store_set_fld(NS_fld_toll_paid,1);
    return;
  }
  
  /* If one of the "requested" flags is set, and we have that item, it's a different message.
   * But it's the same message every time, we just insert the two items' names.
   * Good to check compass before stick. The usual order is Stick, Compass, Candy. When you get the Candy message, he should mention Compass.
   */
  int offered=0;
  if (store_get_fld(NS_fld_toll_candy_requested)&&possessed_quantity_for_itemid(NS_itemid_candy,0)) {
    offered=NS_itemid_candy;
  } else if (store_get_fld(NS_fld_toll_compass_requested)&&store_get_itemid(NS_itemid_compass)) {
    offered=NS_itemid_compass;
  } else if (store_get_fld(NS_fld_toll_stick_requested)&&store_get_itemid(NS_itemid_stick)) {
    offered=NS_itemid_stick;
  }
  if (offered) {
    const struct item_detail *detail_offered=item_detail_for_itemid(offered);
    const struct item_detail *detail_wanted=item_detail_for_itemid(appearance);
    if (!detail_offered||!detail_wanted) return;
    struct text_insertion insv[]={
      {.mode='r',.r={.rid=RID_strings_item,.strix=detail_offered->strix_name}},
      {.mode='r',.r={.rid=RID_strings_item,.strix=detail_wanted->strix_name}},
    };
    struct modal_args_dialogue args={
      .rid=RID_strings_dialogue,
      .strix=22,
      .speaker=sprite,
      .insv=insv,
      .insc=2,
    };
    modal_spawn(&modal_type_dialogue,&args,sizeof(args));
    switch (appearance) {
      case NS_itemid_stick: store_set_fld(NS_fld_toll_stick_requested,1); break;
      case NS_itemid_compass: store_set_fld(NS_fld_toll_compass_requested,1); break;
      case NS_itemid_candy: store_set_fld(NS_fld_toll_candy_requested,1); break;
    }
    return;
  }
  
  /* First time or fallback, use the more generic message 23.
   */
  const struct item_detail *detail=item_detail_for_itemid(appearance);
  if (!detail) return;
  struct text_insertion ins={.mode='r',.r={.rid=RID_strings_item,.strix=detail->strix_name}};
  struct modal_args_dialogue args={
    .rid=RID_strings_dialogue,
    .strix=23,
    .speaker=sprite,
    .insv=&ins,
    .insc=1,
  };
  modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  switch (appearance) {
    case NS_itemid_stick: store_set_fld(NS_fld_toll_stick_requested,1); break;
    case NS_itemid_compass: store_set_fld(NS_fld_toll_compass_requested,1); break;
    case NS_itemid_candy: store_set_fld(NS_fld_toll_candy_requested,1); break;
  }
}

/* Toll Troll, generic.
 */
 
static int cb_generic_tolltroll(int optionid,void *userdata) {
  if (optionid==97) {
    int arg=(int)(uintptr_t)userdata;
    int price=(arg>>12)&0xfff;
    int fld=arg&0xfff;
    int gold=store_get_fld16(NS_fld16_gold);
    if (gold<price) {
      begin_dialogue(2,0);
      bm_sound(RID_sound_reject);
      return 1;
    }
    gold-=price;
    store_set_fld16(NS_fld16_gold,gold);
    store_set_fld(fld,1);
  }
  return 0;
}
 
void begin_generic_tolltroll(struct sprite *sprite,int arg) {
  int price=(arg>>12)&0xfff;
  int fld=arg&0xfff;
  if (store_get_fld(fld)) return;
  struct text_insertion ins={.mode='i',.i=price};
  struct modal_args_dialogue args={
    .rid=RID_strings_dialogue,
    .strix=96,
    .speaker=sprite,
    .insv=&ins,
    .insc=1,
    .cb=cb_generic_tolltroll,
    .userdata=(void*)(uintptr_t)arg,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  if (!modal) return;
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,97);
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,98);
}

/* Knitter: Give you a barrel hat if you don't have one.
 */
 
static int all_barrels_hatted() {
  if (!store_get_fld(NS_fld_barrelhat1)) return 0;
  if (!store_get_fld(NS_fld_barrelhat2)) return 0;
  if (!store_get_fld(NS_fld_barrelhat3)) return 0;
  if (!store_get_fld(NS_fld_barrelhat4)) return 0;
  if (!store_get_fld(NS_fld_barrelhat5)) return 0;
  if (!store_get_fld(NS_fld_barrelhat6)) return 0;
  if (!store_get_fld(NS_fld_barrelhat7)) return 0;
  if (!store_get_fld(NS_fld_barrelhat8)) return 0;
  if (!store_get_fld(NS_fld_barrelhat9)) return 0;
  return 1;
}
 
static int any_barrel_hatted() {
  if (store_get_fld(NS_fld_barrelhat1)) return 1;
  if (store_get_fld(NS_fld_barrelhat2)) return 1;
  if (store_get_fld(NS_fld_barrelhat3)) return 1;
  if (store_get_fld(NS_fld_barrelhat4)) return 1;
  if (store_get_fld(NS_fld_barrelhat5)) return 1;
  if (store_get_fld(NS_fld_barrelhat6)) return 1;
  if (store_get_fld(NS_fld_barrelhat7)) return 1;
  if (store_get_fld(NS_fld_barrelhat8)) return 1;
  if (store_get_fld(NS_fld_barrelhat9)) return 1;
  return 0;
}
 
static int knitter_cb(int optionid,void *userdata) {
  game_get_item(NS_itemid_barrelhat,0);
  if (any_barrel_hatted()) {
    game_get_item(NS_itemid_gold,10);
  }
  return 1;
}

static int knitter_cb_finaller(int optionid,void *userdata) {
  /*XXX Not sure we need to interrupt play for this. You can hear the story for the first time when telling it to a tree.
  struct modal_args_cutscene args={
    .strix_title=7,
    .context=CUTSCENE_CONTEXT_EXPECTEDISH,
  };
  struct modal *modal=modal_spawn(&modal_type_cutscene,&args,sizeof(args));
  /**/
  return 1;
}

static int knitter_cb_final(int optionid,void *userdata) {
  if (!store_get_fld(NS_fld_purse3)) {
    int goldmax=store_get_fld16(NS_fld16_goldmax);
    goldmax+=100;
    store_set_fld16(NS_fld16_goldmax,goldmax);
    store_set_fld(NS_fld_purse3,1);
  }
  struct modal *dialogue=modal_get_topmost(&modal_type_dialogue);
  if (dialogue) {
    modal_dialogue_set_callback(dialogue,knitter_cb_finaller,0);
  } else {
    knitter_cb_finaller(0,0);
  }
  return 1;
}
 
void begin_knitter(struct sprite *sprite) {
  if (store_get_itemid(NS_itemid_barrelhat)) {
    begin_dialogue(25,sprite);
  } else if (all_barrels_hatted()) {
    if (store_get_fld(NS_fld_purse3)) {
      begin_dialogue(31,sprite); // "Thanks again!"
    } else {
      store_set_fld(NS_fld_barrelhat_all,1);
      struct modal *dialogue=begin_dialogue(26,sprite); // "Woo hoo, here have a purse upgrade."
      if (!dialogue) return;
      bm_sound(RID_sound_treasure);
      modal_dialogue_set_callback(dialogue,knitter_cb_final,0);
    }
  } else {
    int strix=any_barrel_hatted()?99:24;
    struct modal *dialogue=begin_dialogue(strix,sprite); // "Take hat, give to barrel."
    if (!dialogue) return;
    modal_dialogue_set_callback(dialogue,knitter_cb,0);
  }
}

/* Tree: Either complain about being bored, or thank Dot for telling us a story.
 */
 
void begin_tree(struct sprite *initiator,int arg) {

  int satisfied=store_get_fld(arg);
  const int advice_threshold=4; // If you've told so many, trees direct you to an outstanding story or an unsatisfied tree.
  
  /* Check how many stories we've told.
   * And gather hints for the untold ones, tho we only will need them if (!satisfied).
   */
  int hintv[16]; // strix in strings:stories, ready to deliver
  int toldc=0,untoldc=0,hintc=0;
  const struct story *story;
  int p=0;
  for (;;p++) {
    if (!(story=story_by_index(p))) break;
    if (store_get_fld(story->fld_present)) {
      if (store_get_fld(story->fld_told)) {
        toldc++;
      } else {
        untoldc++;
      }
    } else {
      if ((hintc<16)&&(story->strix_title>=1)&&(story->strix_title<=16)) {
        hintv[hintc++]=story->strix_title+33;
      }
    }
  }

  if (satisfied) {
    
    if ((toldc>=advice_threshold)&&(toldc<16)) {
      hintc=0; // Repopulate (hintv) with hints toward the outstanding trees.
      int fldid=NS_fld_tree1;
      for (;fldid<=NS_fld_tree16;fldid++) {
        if (!store_get_fld(fldid)) {
          hintv[hintc++]=135+fldid-NS_fld_tree1;
        }
      }
      if (hintc) {
        int hint=hintv[arg%hintc];
        struct modal_args_dialogue args={
          .rid=RID_strings_stories,
          .strix=hint,
          .speaker=initiator,
        };
        modal_spawn(&modal_type_dialogue,&args,sizeof(args));
        return;
      }
    }
    // Or finally, just "thanks!"
    begin_dialogue(92,initiator);
    
  } else { // This tree is unsatisfied...
  
    // If at least so many stories have been told, and we don't have any untold ones, offer a hint about the ones outstanding.
    if (!untoldc&&hintc&&(toldc>=advice_threshold)) {
      int hint=hintv[arg%hintc]; // arg, NS_fld_tree*, are sequential. So for a given state, each outstanding tree should give a unique hint.
      struct modal_args_dialogue args={
        .rid=RID_strings_stories,
        .strix=hint,
        .speaker=initiator,
      };
      modal_spawn(&modal_type_dialogue,&args,sizeof(args));
      return;
    }
  
    begin_dialogue(91,initiator);
  }
}

/* invcritic: Judges your inventory.
 */
 
static int cb_invcritic(int optionid,void *userdata) {
  game_get_item(NS_itemid_heartcontainer,1);
  store_set_fld(NS_fld_hc3,1);
  return 1;
}

static int compare_item_names(const char *a,int ac,const char *b,int bc) {
  for (;;) {
    if (ac<1) {
      if (bc<1) return 0;
      return -1;
    }
    if (bc<1) return 1;
    char cha=*a;
    char chb=*b;
    if ((cha>='a')&&(cha<='z')) ;
    else if ((cha>='A')&&(cha<='Z')) cha+=0x20;
    else { a++; ac--; continue; } // Skip space and punctuation.
    if ((chb>='a')&&(chb<='z')) ;
    else if ((chb>='A')&&(chb<='Z')) chb+=0x20;
    else { b++; bc--; continue; } // Skip space and punctuation.
    a++; ac--;
    b++; bc--;
    if (cha<chb) return -1;
    if (cha>chb) return 1;
  }
}

static const struct invcritic_advice {
  int itemid,strix;
} invcritic_advicev[]={
  {NS_itemid_stick,130},
  {NS_itemid_broom,131},
  {NS_itemid_divining,131},
  {NS_itemid_match,131},
  {NS_itemid_wand,131},
  {NS_itemid_fishpole,131},
  {NS_itemid_bugspray,132},
  {NS_itemid_potion,133},
  {NS_itemid_hookshot,134},
  {NS_itemid_candy,132},
  {NS_itemid_magnifier,135},
  {NS_itemid_vanishing,136},
  {NS_itemid_compass,137},
  {NS_itemid_bell,138},
  {NS_itemid_barrelhat,138},
  {NS_itemid_telescope,135},
  {NS_itemid_shovel,139},
  {NS_itemid_pepper,136},
  {NS_itemid_bomb,140},
  {NS_itemid_stopwatch,141},
  {NS_itemid_busstop,140},
  {NS_itemid_snowglobe,142},
  {NS_itemid_tapemeasure,143},
  {NS_itemid_phonograph,144},
  {NS_itemid_crystal,145},
  {NS_itemid_glove,146},
  {NS_itemid_marionette,147},
};

// Zero or strix in strings:advice, for some outstanding item.
static int invcritic_get_extra_advice() {
  
  /* First, record and count all the items we currently have.
   */
  int itemc=0;
  uint8_t have[16]={0}; // Bits by itemid, little-endianly.
  const struct invstore *invstore=g.store.invstorev;
  int i=INVSTORE_SIZE;
  for (;i-->0;invstore++) {
    if (!invstore->itemid) continue;
    itemc++;
    int major=invstore->itemid>>3;
    if ((major<0)||(major>=sizeof(have))) continue;
    have[major]|=1<<(invstore->itemid&7);
  }
  //if (itemc<13) return 0; // Initially I thought we'd give advice only when some progress has been made. But now I think it's better to advise always.
  
  /* A parallel bitmap for items eligible to be advised about.
   * It's fine to leave stray bits set; only those mentioned in (invcritic_advicev) will actually come into play.
   * So initially it's just the complement of (have).
   */
  uint8_t recommend[sizeof(have)];
  for (i=sizeof(have);i-->0;) recommend[i]=~have[i];
  
  /* Then a bunch of sensitive narrative decisions.
   * Try not to recommend things that aren't currently reachable.
   */
  #define HAVE(tag) (have[NS_itemid_##tag>>3]&(1<<(NS_itemid_##tag&7)))
  #define NOPE(tag) { recommend[NS_itemid_##tag>>3]&=~(1<<(NS_itemid_##tag&7)); }
  if (!HAVE(broom)) {
    // Lot of things are "Broom or Hookshot", but Marionette also specifically requires a Broom.
    NOPE(marionette)
    // Don't recommend buying the broom unless her purse is large enough. There should be more actionable advice we can give.
    if (store_get_fld16(NS_fld16_goldmax)<100) NOPE(broom)
  }
  if (!HAVE(hookshot)&&!HAVE(broom)&&!HAVE(busstop)) {
    // Without these items, one is severely limited in travel.
    // Of course, you and I know that most of these actually can be got, using the underground carefully.
    // But the teacher wants to give *sensible* advice, not just *theoretically valid* advice. :)
    NOPE(magnifier)
    NOPE(compass)
    NOPE(bell)
    NOPE(telescope)
    NOPE(shovel)
    NOPE(pepper)
    NOPE(vanishing) // We recommend buying it from the castle shop.
    NOPE(bomb)
    NOPE(busstop)
    NOPE(snowglobe)
    NOPE(tapemeasure)
    NOPE(phonograph)
    NOPE(glove)
    NOPE(marionette)
  }
  if (!HAVE(fishpole)) NOPE(glove) // Can't summon the sea monster without a fishpole, and the glove is in his belly.
  if (HAVE(bell)) NOPE(barrelhat) // Barrel hats are done if you have the Bell; don't recommend them.
  if (!HAVE(stick)) {
    // Not a big deal, but don't recommend wood products when she doesn't have a stick.
    NOPE(broom)
    NOPE(divining)
    NOPE(wand)
    NOPE(fishpole)
  }
  if (!HAVE(hookshot)&&!HAVE(snowglobe)) {
    // Need a Hookshot or Snowglobe to get into the Inconvenience Store.
    NOPE(bomb) // There are other ways to get Bomb, but we only discuss the Inconvenience Store.
    NOPE(busstop)
  }
  if (!HAVE(candy)) {
    // There's more than one way thru the Ice Palace's flamethrowers but Candy is the obvious one.
    NOPE(snowglobe)
  }
  
  /* Now collect a list of candidate strix for items we don't have.
   * There are duplicates in the reference data and I think that's ok.
   * Might be possible to end up empty here, definitely worth a check.
   */
  int candidatev[26];
  int candidatec=0;
  const struct invcritic_advice *advice=invcritic_advicev;
  i=sizeof(invcritic_advicev)/sizeof(invcritic_advicev[0]);
  for (;i-->0;advice++) {
    if (!(recommend[advice->itemid>>3]&(1<<(advice->itemid&7)))) continue;
    candidatev[candidatec++]=advice->strix;
    if (candidatec>=26) break;
  }
  if (candidatec<1) return 0;
  
  /* The choice is not random!
   * You can't just talk to me over and over and get all the outstanding advice.
   * Take the sum of all present itemid, and that's the candidate index.
   * Gaining or losing an item changes our advice.
   * It's possible there are advices that are not mathematically reachable. Not going to worry about it.
   */
  int candidatep=0;
  for (invstore=g.store.invstorev,i=INVSTORE_SIZE;i-->0;invstore++) {
    candidatep+=invstore->itemid; // zeroes don't affect it
  }
  candidatep%=candidatec;
  int strix=candidatev[candidatep];
  
  return strix;
  #undef HAVE
  #undef NOPE
}

static void invcritic_not_ready(struct sprite *sprite) {
  /* Always begin with "You need 26 things".
   * If we have additional advice (we should always), append a newline and then that.
   */
  char text[256];
  int textc=0;
  const char *src=0;
  int srcc=text_get_string(&src,RID_strings_dialogue,101);
  if ((srcc<0)||(srcc>=sizeof(text))) { // oops
    begin_dialogue(101,sprite);
    return;
  }
  memcpy(text,src,textc=srcc);
  int extra_strix=invcritic_get_extra_advice();
  if (extra_strix) {
    text[textc++]=0x0a;
    srcc=text_get_string(&src,RID_strings_advice,extra_strix);
    if (textc<=sizeof(text)-srcc) {
      memcpy(text+textc,src,srcc);
      textc+=srcc;
    }
  }
  struct modal_args_dialogue args={
    .text=text,
    .textc=textc,
    .speaker=sprite,
    .userdata=sprite,
  };
  modal_spawn(&modal_type_dialogue,&args,sizeof(args));
}
 
void begin_invcritic(struct sprite *initiator) {
  if (store_get_fld(NS_fld_hc3)) {
    begin_dialogue(104,initiator); // "That was fun."
    return;
  }
  
  /* Collect names of all items.
   * Bail out if any slot is empty and say "come back with a full backpack".
   * Beware: g.store.invstorev[0], the equipped item, is first in the store but last by our reckoning.
   */
  struct criticizable_item {
    const char *name;
    int namec;
  } itemv[INVSTORE_SIZE];
  int itemc=0;
  const struct invstore *invstore=g.store.invstorev+1;
  int i=INVSTORE_SIZE-1;
  for (;i-->0;invstore++) {
    if (!invstore->itemid) {
      invcritic_not_ready(initiator);
      return;
    }
    const struct item_detail *detail=item_detail_for_itemid(invstore->itemid);
    if (!detail) return;
    struct criticizable_item *item=itemv+itemc++;
    item->namec=text_get_string(&item->name,RID_strings_item,detail->strix_name);
  }
  //...and then the equipped item...
  invstore=g.store.invstorev;
  if (!invstore->itemid) {
    invcritic_not_ready(initiator);
    return;
  }
  const struct item_detail *detail=item_detail_for_itemid(invstore->itemid);
  if (!detail) return;
  struct criticizable_item *item=itemv+itemc++;
  item->namec=text_get_string(&item->name,RID_strings_item,detail->strix_name);
  
  /* Backpack is full. Check for alphabetical order.
   */
  for (item=itemv+1,i=itemc-1;i-->0;item++) {
    int cmp=compare_item_names(item[-1].name,item[-1].namec,item[0].name,item[0].namec);
    if (cmp>0) {
      begin_dialogue(102,initiator); // "not in order!"
      return;
    }
  }
  struct modal_args_dialogue args={
    .rid=RID_strings_dialogue,
    .strix=103,
    .speaker=initiator,
    .cb=cb_invcritic,
  };
  modal_spawn(&modal_type_dialogue,&args,sizeof(args));
}

/* Bridget: Build a bridge.
 *  1: forest-botire: Stick.
 *  2: forest-desert: Match.
 *  3: forest-mountains: Candy
 *  4: fractia-mountains: Pepper
 *  5: desert: Gold.
 *  6: botire-southjungle: Green Fish.
 *  7: botire-northjungle: Telescope
 */
 
static const struct bridgetdata {
  int fldstart;
  int fld16q;
  int flddone;
  int itemid;
  int quantity;
} bridgetdatav[]={
  {NS_fld_bridge1start,NS_fld16_bridge1q,NS_fld_bridge1done,NS_itemid_stick,      6},
  {NS_fld_bridge2start,NS_fld16_bridge2q,NS_fld_bridge2done,NS_itemid_match,     25},
  {NS_fld_bridge3start,NS_fld16_bridge3q,NS_fld_bridge3done,NS_itemid_candy,     12},
  {NS_fld_bridge4start,NS_fld16_bridge4q,NS_fld_bridge4done,NS_itemid_pepper,    12},
  {NS_fld_bridge5start,NS_fld16_bridge5q,NS_fld_bridge5done,NS_itemid_gold,     150},
  {NS_fld_bridge6start,NS_fld16_bridge6q,NS_fld_bridge6done,NS_itemid_greenfish, 15},
  {NS_fld_bridge7start,NS_fld16_bridge7q,NS_fld_bridge7done,NS_itemid_telescope,  3},
};

// There won't be more than one of our dialogues at a time, so we can cut corners by using a global context.
static struct bridget_context {
  const struct bridgetdata *bridgetdata;
  int quantity;
} bridgetctx={0};

static int bridget_cb(int optionid,void *userdata) {
  if ((optionid==4)&&bridgetctx.bridgetdata&&bridgetctx.quantity) {
    if (game_lose_item(bridgetctx.bridgetdata->itemid,bridgetctx.quantity)>=0) {
      store_set_fld(NS_fld_minimalist_disqualify,1); // Minimalist: Might have just spent stick, fish, or gold.
      int nq=store_get_fld16(bridgetctx.bridgetdata->fld16q)-bridgetctx.quantity;
      if (nq<0) nq=0;
      store_set_fld16(bridgetctx.bridgetdata->fld16q,nq);
      if (!nq) {
        store_set_fld(bridgetctx.bridgetdata->flddone,1);
        g.camera.mapsdirty=1;
      }
    }
  }
  return 0;
}
 
void begin_bridget(struct sprite *initiator,int arg) {

  // Find the metadata.
  const struct bridgetdata *bridgetdata=0;
  const struct bridgetdata *q=bridgetdatav;
  int i=sizeof(bridgetdatav)/sizeof(bridgetdatav[0]);
  for (;i-->0;q++) {
    if (q->fldstart==arg) {
      bridgetdata=q;
      break;
    }
  }
  if (!bridgetdata) {
    fprintf(stderr,"%s:%d: fld:%d is not a 'bridgeNstart' flag\n",__FILE__,__LINE__,arg);
    return;
  }
  
  // If my bridge is already built, just congratulate ourselves statically.
  if (store_get_fld(bridgetdata->flddone)) {
    begin_dialogue(118,initiator);
    return;
  }
  
  // If the quest hasn't started yet, initialize its counter and record the fact.
  int first_time=0;
  if (!store_get_fld(bridgetdata->fldstart)) {
    first_time=1;
    store_set_fld(bridgetdata->fldstart,1);
    store_set_fld16(bridgetdata->fld16q,bridgetdata->quantity);
  }
  
  // How many of this item are we asking for? Max of quantity needed and quantity the hero possesses.
  int needed=store_get_fld16(bridgetdata->fld16q);
  int available=possessed_quantity_for_itemid(bridgetdata->itemid,0);
  int quantity=(needed<available)?needed:available;
  
  // Prepare the item's name for display.
  // (start_of_sentence) is always zero for the English strings. I expect that will remain true across languages but who knows.
  char plural[32];
  int pluralc=item_name_contextualize(plural,sizeof(plural),bridgetdata->itemid,needed,0);
  if ((pluralc<0)||(pluralc>sizeof(plural))) pluralc=0;
  
  // Choose the string and prepare format args.
  int strix;
  struct text_insertion insv[3]={0};
  if (first_time) {
    if (quantity) {
      strix=120;
      insv[0]=(struct text_insertion){.mode='i',.i=needed};
      insv[1]=(struct text_insertion){.mode='s',.s={.v=plural,.c=pluralc}};
      insv[2]=(struct text_insertion){.mode='i',.i=quantity};
    } else {
      strix=119;
      insv[0]=(struct text_insertion){.mode='i',.i=needed};
      insv[1]=(struct text_insertion){.mode='s',.s={.v=plural,.c=pluralc}};
    }
  } else {
    if (quantity) {
      strix=122;
      insv[0]=(struct text_insertion){.mode='i',.i=needed};
      insv[1]=(struct text_insertion){.mode='s',.s={.v=plural,.c=pluralc}};
      insv[2]=(struct text_insertion){.mode='i',.i=quantity};
    } else {
      strix=121;
      insv[0]=(struct text_insertion){.mode='i',.i=needed};
      insv[1]=(struct text_insertion){.mode='s',.s={.v=plural,.c=pluralc}};
    }
  }

  // Make a dialogue box.
  bridgetctx.bridgetdata=bridgetdata;
  bridgetctx.quantity=quantity;
  struct modal_args_dialogue args={
    .rid=RID_strings_dialogue,
    .strix=strix,
    .insv=insv,
    .insc=3,
    .speaker=initiator,
    .cb=bridget_cb,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  if (!modal) return;
  if (quantity) {
    modal_dialogue_add_option_string(modal,RID_strings_dialogue,4);
    modal_dialogue_add_option_string(modal,RID_strings_dialogue,5);
  }
}

/* Moon Song.
 */
 
static int moonsong_cb(int optionid,void *userdata) {
  if (optionid!=4) return 0;
  int raceid=(int)(uintptr_t)userdata;
  race_begin(raceid,1);
  return 0;
}
 
void begin_moonsong(struct sprite *initiator,int arg) {
  struct modal_args_dialogue args={
    .rid=RID_strings_dialogue,
    .strix=(g.store.invstorev[0].itemid==NS_itemid_broom)?137:138,
    .speaker=initiator,
    .cb=moonsong_cb,
    .userdata=(void*)(uintptr_t)arg,
  };
  if (!store_get_fld(NS_fld_moonsong_intro)) {
    store_set_fld(NS_fld_moonsong_intro,1);
    args.strix=142;
  }
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  if (!modal) return;
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,4);
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,5);
}

void begin_endrace(int arg) {
  g.camera.cut=1; // If we don't cut, camera lingers at the finish line while we speak, then pans after. It's awkward.
  camera_update(0.016);
  int outcome=0,new_high_score=0,first_time=0;
  switch (arg&3) {
    case 1: outcome=1; break;
    case 2: outcome=-1; break;
  }
  if (arg&4) new_high_score=1;
  if (arg&8) first_time=1;
  
  /* Abort if outcome undeclared.
   * If Dot won, check whether this is the final win.
   * races.c manages the per-race flags, but NS_fld_broom_races_complete is our responsibility.
   */
  if (!outcome) return;
  if (outcome>0) {
    if (!store_get_fld(NS_fld_broom_races_complete)) {
      int p=0,alldone=1;
      for (;;p++) {
        int fld=race_fld_by_index(p);
        if (fld<=0) break;
        if (!store_get_fld(fld)) {
          alldone=0;
          break;
        }
      }
      if (alldone) {
        store_set_fld(NS_fld_broom_races_complete,1);
        const struct story *story=story_by_fld_present(NS_fld_broom_races_complete);
        if (story) {
          struct modal_args_cutscene args={
            .strix_title=story->strix_title,
            .context=CUTSCENE_CONTEXT_EXPECTEDISH,
          };
          struct modal *modal=modal_spawn(&modal_type_cutscene,&args,sizeof(args));
          return;
        }
      }
    }
  }
  
  /* Normal reporting, four possible messages.
   */
  struct modal_args_dialogue args={
    .rid=RID_strings_dialogue,
  };
  if (outcome>0) {
    if (g.stopwatch) args.strix=147; // Cheater!
    else if (new_high_score&&!first_time) args.strix=145; // Win and high score.
    else args.strix=143; // Generic win.
  } else {
    if (new_high_score&&!first_time) args.strix=146; // Lose and high score.
    else args.strix=144; // Generic lose.
  }
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
}

/* Run the cutscenes for hearts book or gold book.
 */
 
void begin_hearts_book() {
  struct modal_args_cutscene args={
    .strix_title=14,
    .context=CUTSCENE_CONTEXT_INTERRUPT,
  };
  struct modal *modal=modal_spawn(&modal_type_cutscene,&args,sizeof(args));
}
 
void begin_gold_book() {
  /* Runs when the last purse upgrade is collected.
   * At least one purse upgrade, rescuing the princess, also has its own cutscene, which should take precedence.
   * So check the modal stack for other cutscenes and do nothing if there's already one running.
   */
  if (modal_get_topmost(&modal_type_cutscene)) return;
  struct modal_args_cutscene args={
    .strix_title=15,
    .context=CUTSCENE_CONTEXT_INTERRUPT,
  };
  struct modal *modal=modal_spawn(&modal_type_cutscene,&args,sizeof(args));
}

/* Outcome of zookeeper battles.
 */
 
static void cb_zoo_replay_battle(struct modal *modal,int outcome,void *userdata) {
  struct battle *battle=modal_battle_get_battle(modal);
  if (!battle) return;
  if (outcome>0) {
    struct prize prizev[8];
    int prizec=game_get_prizes(prizev,8,battle->type->id,(const uint8_t*)"\0\0\0\0");
    if (battle->type->get_prizes) {
      prizec+=battle->type->get_prizes(prizev+prizec,8-prizec,battle);
    }
    struct prize *prize=prizev;
    for (;prizec-->0;prize++) {
      game_get_item(prize->itemid,prize->quantity);
      modal_battle_add_consequence(modal,prize->itemid,prize->quantity);
    }
  } else if (outcome<0) {
    // Don't actually hurt the hero until cb_final. Report it first. If it's her last heart, game_hurt_hero would trigger the gameover modal.
    modal_battle_add_consequence(modal,NS_itemid_heart,-1);
  }
}

static void cb_zoo_replay_final(struct modal *modal,int outcome,void *userdata) {
  if (outcome<0) {
    game_hurt_hero();
  }
}

/* Zookeeper offers a contest against one of his captured animals.
 */
 
static int cb_zoo_replay(int optionid,void *userdata) {
  if (optionid<=1) return 0; // Cancelled, or 1 for "No". (sprite:1 is the hero, can't be an animal).
  
  /* Read the sprite resource to get its name and battleid.
   */
  int name_strix=0;
  int battleid=0;
  const void *spriteres;
  int spriteresc=res_get(&spriteres,EGG_TID_sprite,optionid);
  struct cmdlist_reader reader;
  if (sprite_reader_init(&reader,spriteres,spriteresc)<0) return 0;
  struct cmdlist_entry cmd;
  while (cmdlist_reader_next(&cmd,&reader)>0) {
    if (cmd.opcode==CMD_sprite_monster) {
      battleid=(cmd.arg[0]<<8)|cmd.arg[1];
      name_strix=(cmd.arg[4]<<8)|cmd.arg[5];
      break;
    }
  }
  if (!battleid) return 0;
  
  /* Enter battle.
   * Do the same things sprite_monster would do.
   */
  const struct battle_type *type=battle_type_by_id(battleid);
  if (!type) return 0;
  struct modal_args_battle args={
    .battle=battleid,
    .args={
      .difficulty=0x80,
      .bias=bm_battle_bias(battleid),
      .rctl=0,
      .rface=NS_face_monster,
      .lctl=1,
      .lface=NS_face_dot,
    },
    .right_name=name_strix,
    .cb=cb_zoo_replay_battle,
    .cb_final=cb_zoo_replay_final,
  };
  struct modal *modal=modal_spawn(&modal_type_battle,&args,sizeof(args));
  if (!modal) return 0;
  
  return 0;
}
 
void begin_zoo_replay(struct sprite *sprite,int fldid) {
  struct modal_args_dialogue args={
    .rid=RID_strings_dialogue,
    .strix=117,
    .speaker=sprite,
    .cb=cb_zoo_replay,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  if (!modal) return;
  modal_dialogue_add_option_string_id(modal,RID_strings_dialogue,5,1);
  int c=zoo_get_count(fldid);
  int i=0;
  for (;i<c;i++) {
    int sfldid=zoo_get_fldid(fldid,i);
    int spriteid=zoo_get_spriteid(sfldid);
    if (spriteid<1) continue;
    
    // Get the monster's name. Kind of painful...
    int strix=0;
    const void *spriteres;
    int spriteresc=res_get(&spriteres,EGG_TID_sprite,spriteid);
    struct cmdlist_reader reader;
    if (sprite_reader_init(&reader,spriteres,spriteresc)<0) continue;
    struct cmdlist_entry cmd;
    while (cmdlist_reader_next(&cmd,&reader)>0) {
      if (cmd.opcode==CMD_sprite_monster) {
        strix=(cmd.arg[4]<<8)|cmd.arg[5];
        break;
      }
    }
    if (!strix) continue;
    
    modal_dialogue_add_option_string_id(modal,RID_strings_battle,strix,spriteid);
  }
}

/* Distance entry for the surveyor contest.
 */
 
static void cb_surveyor_entry(int value,void *userdata) {
  int fld16=(int)(uintptr_t)userdata;
  if (value<0) value=0; else if (value>999) value=999;
  store_set_fld16(fld16+3,value);
  surveyor_check();
}
 
void begin_surveyor_entry(struct sprite *sprite,int fld16) {
  surveyor_require();
  struct modal_args_tenkey args={
    .value=store_get_fld16(fld16+3),
    .cb=cb_surveyor_entry,
    .userdata=(void*)(uintptr_t)fld16,
  };
  struct modal *modal=modal_spawn(&modal_type_tenkey,&args,sizeof(args));
  if (!modal) return;
}

/* Either exit door from the labyrinth.
 * We keep a private global for the map they entered from.
 * I know, I know, it's inappropriate. But it's OK.
 * You can't save in the labyrinth or warp into it except via the two appointed doors.
 */
 
static int labyrinth_entry_mapid=0;
 
static int valid_labyrinth_escape() {
  int nrid=0;
  if (g.camera.map) nrid=g.camera.map->rid;
  // Sacristy:184, NW:187, Pool:173, SE:196
  if ((nrid==173)||(nrid==196)) return 1; // Exitting via the pool door, always call it an escape.
  if ((labyrinth_entry_mapid==173)||(labyrinth_entry_mapid==196)) return 1; // Entered at pool, exitted at sacristy, ok, let's call that an escape.
  // Was thinking we should also call it escaped if the map is all collected.
  // But that's a lot of work, and it's unrealistic. What's the player doing, if they completed the map but never once tried the SE door?
  return 0;
}

void begin_escape_labyrinth() {
  if (store_get_fld(NS_fld_escaped_labyrinth)) return; // Already done it, all good.
  if (!valid_labyrinth_escape()) return;
  store_set_fld(NS_fld_escaped_labyrinth,1);
  struct modal_args_cutscene args={
    .strix_title=5,
    .context=CUTSCENE_CONTEXT_INTERRUPT,
  };
  struct modal *modal=modal_spawn(&modal_type_cutscene,&args,sizeof(args));
  if (!modal) return;
}

/* Either entrance to the labyrinth.
 */

void begin_enter_labyrinth() {
  labyrinth_reset();
  if (g.camera.map) labyrinth_entry_mapid=g.camera.map->rid;
}

/* Purse upgrade.
 */
 
static int cb_purse1(int optionid,void *userdata) {
  // Don't update the store until after our dialogue dismisses. If we're the last upgrade, a cutscene rolls.
  store_set_fld(NS_fld_purse1,1);
  int goldmax=store_get_fld16(NS_fld16_goldmax);
  goldmax+=100;
  store_set_fld16(NS_fld16_goldmax,goldmax);
  return 0;
}
 
void begin_purse1(struct sprite *sprite) {
  if (store_get_fld(NS_fld_purse1)) {
    begin_dialogue(160,sprite);
  } else {
    bm_sound(RID_sound_treasure);
    struct modal_args_dialogue args={
      .rid=RID_strings_dialogue,
      .strix=161,
      .speaker=sprite,
      .cb=cb_purse1,
    };
    struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
    if (!modal) return;
  }
}

/* Grandpa and grandkid: A purse-upgrade puzzle in Fractia.
 */
 
static int cb_grandpa(int optionid,void *userdata) {
  store_set_fld(NS_fld_purse2,1);
  int goldmax=store_get_fld16(NS_fld16_goldmax);
  goldmax+=100;
  store_set_fld16(NS_fld16_goldmax,goldmax);
  bm_sound(RID_sound_treasure);
  return 1;
}
 
void begin_grandpa(struct sprite *sprite) {
  if (store_get_fld(NS_fld_purse2)) {
    begin_dialogue(164,sprite);
  } else {
    struct modal_args_dialogue args={
      .rid=RID_strings_dialogue,
      .strix=163,
      .speaker=sprite,
      .cb=cb_grandpa,
    };
    struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  }
}

void begin_grandkid(struct sprite *sprite) {
  begin_dialogue(162,sprite);
}

/* Poker and blackjack. Simple minigames.
 * You play the game, and if you win, you're offered a chance to double stakes and play again.
 * That replaying is orchestrated here; the battles are just a single run each.
 * This involves a tiny bit of global state.
 */
 
#define CASINO_INITIAL_STAKES 10
 
static int casino_stakes=0;
static int casino_battleid=0;
static int casino_coward_prize=0; // What you can claim now, rather than trying again.

static void casino_replay(); // forward
 
static void cb_casino(struct modal *modal,int outcome,void *userdata) {
  /* If Dot lost, the run is over.
   * Lose a bunch of gold.
   */
  if (outcome<=0) {
    if (store_get_fld16(NS_fld16_gold)) { // Had at least 1 gold, lose whatever we can.
      modal_battle_add_consequence(modal,NS_itemid_gold,-casino_stakes);
    } else { // No gold? Break the deadbeat's kneecaps!
      modal_battle_add_consequence(modal,NS_itemid_heart,-1);
    }
    
  /* If Dot won, double the stakes and check whether she can afford that.
   * If so, offer to play again.
   * Otherwise, cash her out.
   * Set (casino_stakes) to the next value -- zero if we finalized.
   */
  } else {
    int next_stakes=casino_stakes<<1;
    int gold=store_get_fld16(NS_fld16_gold);
    if (gold>=next_stakes) {
      casino_coward_prize=casino_stakes;
      casino_stakes=next_stakes;
    } else {
      modal_battle_add_consequence(modal,NS_itemid_gold,casino_stakes);
      game_get_item(NS_itemid_gold,casino_stakes);
      casino_stakes=0;
    }
  }
}

static int cb_casino_raise(int optionid,void *userdata) {
  if (optionid==362) { // Try again at higher stakes.
    casino_replay();
  } else {
    game_get_item(NS_itemid_gold,casino_coward_prize);
  }
  return 1;
}
 
static void cb_casino_final(struct modal *modal,int outcome,void *userdata) {
  if (outcome<=0) {
    int gold=store_get_fld16(NS_fld16_gold);
    if (gold>0) {
      if ((gold-=casino_stakes)<0) gold=0;
      store_set_fld16(NS_fld16_gold,gold);
    } else {
      game_hurt_hero();
    }
  } else if (casino_stakes) {
    struct text_insertion insv[]={
      {.mode='i',.i=casino_coward_prize},
      {.mode='i',.i=casino_stakes},
    };
    struct modal_args_dialogue args={
      .rid=RID_strings_battle,
      .strix=360,
      .insv=insv,
      .insc=sizeof(insv)/sizeof(insv[0]),
      .cb=cb_casino_raise,
    };
    struct modal *dialogue=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
    if (!dialogue) return;
    modal_dialogue_add_option_string(dialogue,RID_strings_battle,362); // Play Again, the default option.
    modal_dialogue_add_option_string(dialogue,RID_strings_battle,361);
  }
}

static void casino_replay() {
  struct modal_args_battle args={
    .battle=casino_battleid,
    .args={
      .difficulty=0x80,
      .bias=bm_battle_bias(casino_battleid),
      .lctl=1,
      .rctl=0,
      .lface=NS_face_dot,
      .rface=NS_face_monster,
    },
    .cb=cb_casino,
    .cb_final=cb_casino_final,
    .right_name=354, // House
  };
  struct modal *modal=modal_spawn(&modal_type_battle,&args,sizeof(args));
  if (!modal) return;
}

static void begin_casino(int battleid) {
  if (store_get_fld16(NS_fld16_gold)<CASINO_INITIAL_STAKES) {
    struct text_insertion ins={.mode='i',.i=CASINO_INITIAL_STAKES};
    struct modal_args_dialogue args={
      .rid=RID_strings_battle,
      .strix=359,
      .insv=&ins,
      .insc=1,
    };
    modal_spawn(&modal_type_dialogue,&args,sizeof(args));
    return;
  }
  casino_stakes=CASINO_INITIAL_STAKES;
  casino_battleid=battleid;
  casino_replay();
}

/* The public entry points are trivial.
 */
void begin_poker() {
  begin_casino(NS_battle_poker);
}
void begin_blackjack() {
  begin_casino(NS_battle_blackjack);
}

/* Battle Bet: Select a wager and difficulty, then play a random battle.
 * It's the arcade smash hit "Altered Bets"! ...or "Mortal Kombet"!
 */
 
static struct {
  int wager,bias,payout;
  int battleid;
} battle_bet_globals={0};
 
static void cb_battle_bet_ready(struct modal *modal,int outcome,void *userdata) {
  if (outcome>0) {
    struct prize prizev[8];
    int prizec=game_get_prizes(prizev,8,battle_bet_globals.battleid,0);
    // If gold is among the prizes already awarded (likely!), bump its quantity to the payout.
    int i=prizec,got_gold=0;
    while (i-->0) {
      if (prizev[i].itemid==NS_itemid_gold) {
        prizev[i].quantity=battle_bet_globals.payout;
        got_gold=1;
        break;
      }
    }
    // If no gold was awarded, add a prize line item.
    if (!got_gold&&(prizec<8)) {
      prizev[prizec++]=(struct prize){.itemid=NS_itemid_gold,.quantity=battle_bet_globals.payout};
    }
    // And take anything special we won in-battle:
    struct battle *battle=modal_battle_get_battle(modal);
    if (battle&&battle->type->get_prizes) {
      prizec+=battle->type->get_prizes(prizev+prizec,8-prizec,battle);
    }
    // Award and report.
    struct prize *prize=prizev;
    for (;prizec-->0;prize++) {
      game_get_item(prize->itemid,prize->quantity);
      modal_battle_add_consequence(modal,prize->itemid,prize->quantity);
    }
  } else if (outcome<0) {
    // Don't actually hurt the hero until cb_final. Report it first. If it's her last heart, game_hurt_hero would trigger the gameover modal.
    modal_battle_add_consequence(modal,NS_itemid_heart,-1);
    modal_battle_add_consequence(modal,NS_itemid_gold,-battle_bet_globals.wager);
    int gold=store_get_fld16(NS_fld16_gold);
    if ((gold-=battle_bet_globals.wager)<0) gold=0;
    store_set_fld16(NS_fld16_gold,gold);
  } else {
    // In a tie, you do lose the wager.
    modal_battle_add_consequence(modal,NS_itemid_gold,-battle_bet_globals.wager);
    int gold=store_get_fld16(NS_fld16_gold);
    if ((gold-=battle_bet_globals.wager)<0) gold=0;
    store_set_fld16(NS_fld16_gold,gold);
  }
}
 
static void cb_battle_bet_final(struct modal *modal,int outcome,void *userdata) {
  if (outcome<0) {
    game_hurt_hero();
  }
}
 
static void cb_battle_bet_configured(int wager,int bias,int payout,void *userdata) {
  if (!wager) return; // Cancelled, no worries.
  
  /* Collect all valid battle ids.
   * We might do additional filtering here in the future, eg only battles you've already played.
   * But if not, we might consider doing this indexing at build time instead of here.
   */
  #define ID_LIMIT 200
  int idv[ID_LIMIT];
  int idc=0;
  int id=1;
  for (;;id++) {
    const struct battle_type *type=battle_type_by_id(id);
    if (!type) break;
    if (battle_usage_by_id(id,1)!=BATTLE_USAGE_STANDARD) continue; // Ignore anything nonstandard.
    if (idc>=ID_LIMIT) break;
    idv[idc++]=id;
  }
  #undef ID_LIMIT
  
  /* Pick one at random.
   * Or if there aren't any, quietly abort.
   */
  if (idc<1) return;
  id=idv[rand()%idc];
  const struct battle_type *type=battle_type_by_id(id);
  
  /* If you have a goodluck, spend it.
   * No matter what spiciness level the user chose, the battle will be 0x20.
   */
  int goodluckc=store_get_fld16(NS_fld16_goodluck);
  if (goodluckc>0) {
    goodluckc--;
    store_set_fld16(NS_fld16_goodluck,goodluckc);
    bias=0x20;
  }
  
  /* Launch modal_battle.
   */
  battle_bet_globals.wager=wager;
  battle_bet_globals.bias=bias;
  battle_bet_globals.payout=payout;
  battle_bet_globals.battleid=id;
  struct modal_args_battle args={
    .battle=id,
    .args={
      .difficulty=0x80,
      .bias=bias,
      .lctl=1,
      .rctl=0,
      .lface=NS_face_dot,
      .rface=NS_face_monster,
      .imageid=type->imageid_default,
      .no_store=0,
    },
    .cb=cb_battle_bet_ready,
    .cb_final=cb_battle_bet_final,
    .userdata=0,
    .nameless_prompt=1, // We don't know the default monster's name.
  };
  struct modal *modal=modal_spawn(&modal_type_battle,&args,sizeof(args));
}
 
void begin_battle_bet() {

  /* Power Glove normally has the effect of making all battles low-difficulty.
   * We're not going to allow that here because it would be too cheatsy.
   * Of course we could just quietly ignore the glove, but where's the fun in that?
   * Instead, if the glove is equipped show a different presentation of the machine glitching out like "Unsupported hardware!".
   * Was picturing this Whole Big Thing, but actually, a plain old text box is good.
   */
  if (g.store.invstorev[0].itemid==NS_itemid_glove) {
    begin_dialogue(166,0);
    return;
  }
  
  /* Let modal_battle_bet gather the inputs.
   */
  struct modal_args_battle_bet args={
    .cb=cb_battle_bet_configured,
    .userdata=0,
  };
  struct modal *modal=modal_spawn(&modal_type_battle_bet,&args,sizeof(args));
  if (!modal) return;
}
