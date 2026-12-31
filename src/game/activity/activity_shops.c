/* activity_shops.c
 * Shops and minor dialogue for all around the world.
 */
 
#include "activity_internal.h"

/* Carpenter.
 */
 
static int cb_carpenter(int itemid,int quantity,int price,void *userdata) {
  struct invstore *invstore=store_get_itemid(NS_itemid_stick);
  if (!invstore) return -1; // Where'd the stick go?
  invstore->itemid=invstore->quantity=invstore->limit=0;
  store_broadcast('i',NS_itemid_stick,0);
  
  /* After completing a purchase, if all of my things have been bought, give her the book.
   * Note that it's unlikely but possible to buy all my permanent things, then buy matches for the first time somewhere else.
   * (that's a crazy thing to do but it's possible).
   * And it's no problem: Just buy matches from me any time, and this will still trigger.
   * Careful here: The item you just bought is not actually present in inventory yet.
   */
  if (!store_get_fld(NS_fld_carpenter_book)) {
    if (
      ((itemid==NS_itemid_match)||store_get_itemid(NS_itemid_match))&&
      ((itemid==NS_itemid_divining)||store_get_itemid(NS_itemid_divining))&&
      ((itemid==NS_itemid_wand)||store_get_itemid(NS_itemid_wand))&&
      ((itemid==NS_itemid_fishpole)||store_get_itemid(NS_itemid_fishpole))&&
      ((itemid==NS_itemid_broom)||store_get_itemid(NS_itemid_broom))
    ) {
      begin_dialogue(130,0);
      store_set_fld(NS_fld_carpenter_book,1);
    }
  }
  
  return 0; // Proceed with purchase. And if the stick was equipped, its replacement should go in the same slot, which is nice.
}
 
void begin_carpenter(struct sprite *sprite) {
  struct invstore *invstore=store_get_itemid(NS_itemid_stick);
  if (!invstore) { // "Bring a stick!"
    begin_dialogue(10,sprite);
    return;
  }
  struct modal_args_shop args={
    .rid=RID_strings_dialogue,
    .strix=11,
    .speaker=sprite,
    .cb_validated=cb_carpenter,
  };
  struct modal *modal=modal_spawn(&modal_type_shop,&args,sizeof(args));
  if (!modal) return;
  // Matches are always available, even if you can't hold any more. Ten for a penny, what a deal!
  modal_shop_add_item(modal,NS_itemid_match,1,10);
  // The other things are singletons. Only show if we don't have it yet.
  if (!store_get_itemid(NS_itemid_divining)) modal_shop_add_item(modal,NS_itemid_divining,3,0);
  if (!store_get_itemid(NS_itemid_wand)) modal_shop_add_item(modal,NS_itemid_wand,10,0);
  if (!store_get_itemid(NS_itemid_fishpole)) modal_shop_add_item(modal,NS_itemid_fishpole,20,0);
  if (!store_get_itemid(NS_itemid_broom)) modal_shop_add_item(modal,NS_itemid_broom,100,0);
}

/* Brewer.
 */
 
static int cb_brewer_fill(int option,void *userdata) {
  if (option!=4) return 0;
  int gold=store_get_fld16(NS_fld16_gold);
  if (gold<10) {
    begin_dialogue(2,0);
    return 0;
  }
  struct invstore *invstore=store_get_itemid(NS_itemid_potion);
  if (!invstore) return 0;
  invstore->quantity=invstore->limit;
  gold-=10;
  store_set_fld16(NS_fld16_gold,gold);
  bm_sound(RID_sound_collect);
  store_broadcast('i',NS_itemid_potion,0);
  return 1;
}

static int cb_brewer_join_post(int optionid,void *userdata) {
  game_check_inventory_completion();
  return 0;
}

static int cb_brewer_join(int option,void *userdata) {
  if (option!=4) return 0;
  int gold=store_get_fld16(NS_fld16_gold);
  if (gold<10) {
    begin_dialogue(2,0);
    return 0;
  }
  struct invstore *invstore=store_add_itemid(NS_itemid_potion,3);
  if (!invstore) return 0;
  gold-=10;
  store_set_fld16(NS_fld16_gold,gold);
  bm_sound(RID_sound_treasure);
  // Don't use begin_dialogue() here. We need to check after the dialogue, whether it's the last item.
  // It's a pretty crazy world where buying potion is the very last item you collect, but it's certainly possible.
  struct modal_args_dialogue args={
    .rid=RID_strings_dialogue,
    .strix=127,
    .cb=cb_brewer_join_post,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  return 1;
}
 
void begin_brewer(struct sprite *sprite) {
  struct invstore *invstore=store_get_itemid(NS_itemid_potion);
  
  if (!invstore) { // Join the Frequent Shopper Rewards Club?
    struct modal_args_dialogue args={
      .rid=RID_strings_dialogue,
      .strix=14,
      .speaker=sprite,
      .cb=cb_brewer_join,
    };
    struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
    if (!modal) return;
    modal_dialogue_add_option_string(modal,RID_strings_dialogue,4);
    modal_dialogue_add_option_string(modal,RID_strings_dialogue,5);
    return;
  }
  
  if (invstore->quantity>=invstore->limit) { // Bottle full!
    begin_dialogue(15,sprite);
    return;
  }
  
  // Top er off for ya?
  struct modal_args_dialogue args={
    .rid=RID_strings_dialogue,
    .strix=16,
    .speaker=sprite,
    .cb=cb_brewer_fill,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  if (!modal) return;
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,4);
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,5);
}

/* Single-potion sales.
 * The actual healing is performed by inventory.c:game_get_item.
 */
 
void begin_brewer_single(struct sprite *sprite,int exorbitance) {
  int hp=store_get_fld16(NS_fld16_hp);
  int hpmax=store_get_fld16(NS_fld16_hpmax);
  int strix;
  if (exorbitance==3) strix=152; // "Potions and matches!"
  else if (exorbitance==4) strix=196; // "Why business so slow?"
  else if (hp>=hpmax) strix=126; // "You don't need it, but that's cool."
  else strix=125; // "Buy potion, will ya!"
  struct modal_args_shop args={
    .rid=RID_strings_dialogue,
    .strix=strix,
    .speaker=sprite,
  };
  struct modal *modal=modal_spawn(&modal_type_shop,&args,sizeof(args));
  if (!modal) return;
  switch (exorbitance) {
    case 4: { // The special hidden shop by the underground lake.
        modal_shop_add_item(modal,NS_itemid_cuppa1,4,1);
        modal_shop_add_item(modal,NS_itemid_cuppa2,6,1);
        modal_shop_add_item(modal,NS_itemid_cuppa3,8,1);
        if (!store_get_fld(NS_fld_secrets_book)) modal_shop_add_item(modal,NS_itemid_secrets_book,250,0);
      } break;
    case 3: { // Underground potion shops also sell matches at outrageous prices.
        modal_shop_add_item(modal,NS_itemid_match,5,0);
        modal_shop_add_item(modal,NS_itemid_cuppa1,10,1);
        modal_shop_add_item(modal,NS_itemid_cuppa2,20,1);
        modal_shop_add_item(modal,NS_itemid_cuppa3,30,1);
      } break;
    case 2: { // For shops right in the thick of it. Our deadliest prices.
        modal_shop_add_item(modal,NS_itemid_cuppa1,10,1);
        modal_shop_add_item(modal,NS_itemid_cuppa2,20,1);
        modal_shop_add_item(modal,NS_itemid_cuppa3,30,1);
      } break;
    case 1: { // Remote but not super dangerous shops. A bad deal but you'll be ok.
        modal_shop_add_item(modal,NS_itemid_cuppa1,3,1);
        modal_shop_add_item(modal,NS_itemid_cuppa2,5,1);
        modal_shop_add_item(modal,NS_itemid_cuppa3,7,1);
        modal_shop_add_item(modal,NS_itemid_cuppatutti,10,1);
      } break;
    case 0: default: { // The potion shop. Our most reasonable price schedule.
        modal_shop_add_item(modal,NS_itemid_cuppa1,1,1);
        modal_shop_add_item(modal,NS_itemid_cuppa2,2,1);
        modal_shop_add_item(modal,NS_itemid_cuppa3,3,1);
        modal_shop_add_item(modal,NS_itemid_cuppatutti,5,1);
      } break;
  }
}

/* Brewer's book.
 */
 
static int cb_potion_book(int optionid,void *userdata) {
  if (optionid!=4) return 0;
  int gold=store_get_fld16(NS_fld16_gold);
  if (gold<25) {
    begin_dialogue(2,0);
    return 0;
  }
  store_set_fld16(NS_fld16_gold,gold-25);
  store_set_fld(NS_fld_potion_book,1);
  bm_sound(RID_sound_treasure);
  begin_dialogue(131,0);
  return 1;
}
 
void begin_potion_book(struct sprite *sprite) {
  if (store_get_fld(NS_fld_story16)) {
    // Some time after buying the book -- say, after you've told the story -- she ominously says "There used to be four of us."
    // Referring to the thing in the basement.
    begin_dialogue(159,sprite);
    return;
  }
  if (store_get_fld(NS_fld_potion_book)) {
    // Speak soon after buying the book and it's just a polite "thank you".
    begin_dialogue(124,sprite);
    return;
  }
  struct modal_args_dialogue args={
    .rid=RID_strings_dialogue,
    .strix=123,
    .speaker=sprite,
    .cb=cb_potion_book,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  if (!modal) return;
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,4);
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,5);
}

/* Blood bank.
 */
 
static int cb_bloodbank(int option,void *userdata) {
  if (option==4) { // yes
    int price=(int)(uintptr_t)userdata;
    if (price<0) return 0;
    int hp=store_get_fld16(NS_fld16_hp);
    if (hp<2) return 0;
    hp--;
    int gold=store_get_fld16(NS_fld16_gold);
    int goldmax=store_get_fld16(NS_fld16_goldmax);
    if ((gold+=price)>goldmax) gold=goldmax;
    store_set_fld16(NS_fld16_hp,hp);
    store_set_fld16(NS_fld16_gold,gold);
    bm_sound(RID_sound_collect);
    return 1;
  }
  return 0;
}
 
void begin_bloodbank(struct sprite *sprite,int price) {
  int hp=store_get_fld16(NS_fld16_hp);
  if (hp<=1) {
    begin_dialogue(13,sprite); // "don't give me your last heart, you goof"
    return;
  }
  struct text_insertion insv={.mode='i',.i=price};
  struct modal_args_dialogue args={
    .rid=RID_strings_dialogue,
    .strix=12,
    .speaker=sprite,
    .insv=&insv,
    .insc=1,
    .cb=cb_bloodbank,
    .userdata=(void*)(uintptr_t)price,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  if (!modal) return;
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,4); // yes
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,5); // no
}

/* Fishwife.
 * Let the modal do all the work.
 */
 
void begin_fishwife(struct sprite *sprite) {
  struct modal_args_fishwife args={
    .rid=RID_strings_dialogue,
    .strix=18,
    .speaker=sprite,
  };
  struct modal *modal=modal_spawn(&modal_type_fishwife,&args,sizeof(args));
}

/* Compass technician at Magnetic North.
 * These are generic. To add an upgradable target, see `upgradev` in `targets.c`.
 */
 
static int magneticnorth_cb_giveaway(int optionid,void *userdata) {
  game_get_item(NS_itemid_compass,0);
  game_disable_all_targets(); // In case this is your second time getting a compass.
  return 1;
}

static int magneticnorth_cb_upgrade(int optionid,void *userdata) {
  struct sprite *sprite=userdata;
  if (optionid<1) return 0;
  int gold=store_get_fld16(NS_fld16_gold);
  if (gold<10) {
    begin_dialogue(2,sprite);
    bm_sound(RID_sound_reject);
    return 1;
  }
  gold-=10;
  store_set_fld16(NS_fld16_gold,gold);
  game_enable_target(optionid);
  bm_sound(RID_sound_collect);
  return 1;
}
 
void begin_magneticnorth(struct sprite *sprite) {
  struct invstore *invstore=store_get_itemid(NS_itemid_compass);
  if (invstore) { // Offer upgrades...
  
    // Get all known targets.
    int targetv[16];
    int targetc=game_list_targets(targetv,sizeof(targetv)/sizeof(targetv[0]),TARGET_MODE_UPGRADE);
    if (targetc<1) { // Fully upgraded.
      begin_dialogue(28,sprite);
    } else { // Offer upgrades...
      // We're using regular dialogue for this, not shop. Shop can only sell things with an itemid.
      struct modal_args_dialogue args={
        .rid=RID_strings_dialogue,
        .strix=29,
        .speaker=sprite,
        .cb=magneticnorth_cb_upgrade,
        .userdata=sprite,
      };
      struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
      if (!modal) return;
      int i=0; for (;i<targetc;i++) {
        modal_dialogue_add_option_string(modal,RID_strings_item,targetv[i]);
      }
    }
    
  } else { // Give away the compass...
    struct modal *dialogue=begin_dialogue(27,sprite);
    if (!dialogue) return;
    modal_dialogue_set_callback(dialogue,magneticnorth_cb_giveaway,0);
  }
}

/* Thingwalla: The "things" shop in Fractia.
 */
 
void begin_thingwalla(struct sprite *sprite) {
  struct modal_args_shop args={
    .rid=RID_strings_dialogue,
    .strix=30,
    .speaker=sprite,
  };
  struct modal *modal=modal_spawn(&modal_type_shop,&args,sizeof(args));
  if (!modal) return;
  modal_shop_add_item(modal,NS_itemid_candy,1,0);
  modal_shop_add_item(modal,NS_itemid_bugspray,1,0);
  modal_shop_add_item(modal,NS_itemid_match,2,0);
  modal_shop_add_item(modal,NS_itemid_vanishing,6,0);
  if (!store_get_itemid(NS_itemid_phonograph)) {
    modal_shop_add_item(modal,NS_itemid_phonograph,80,0);
  }
}

/* Fish Processor: Offers to change your fish into items.
 * greenfish => candy x10
 * bluefish => bugspray x10
 * redfish => potion x3
 */
 
static int fishprocessor_cb(int optionid,void *userdata) {
  if (!optionid) return 0;
  int gold=store_get_fld16(NS_fld16_gold);
  if (gold<2) {
    bm_sound(RID_sound_reject);
    begin_dialogue(2,userdata);
    return 1;
  }
  gold-=2;
  store_set_fld16(NS_fld16_gold,gold);
  switch (optionid) {
  
    case NS_itemid_candy: {
        int fishc=store_get_fld16(NS_fld16_greenfish);
        if (fishc<1) return 0;
        fishc--;
        store_set_fld16(NS_fld16_greenfish,fishc);
        game_get_item(NS_itemid_candy,10);
      } return 1;
      
    case NS_itemid_bugspray: {
        int fishc=store_get_fld16(NS_fld16_bluefish);
        if (fishc<1) return 0;
        fishc--;
        store_set_fld16(NS_fld16_bluefish,fishc);
        game_get_item(NS_itemid_bugspray,10);
      } return 1;
      
    case NS_itemid_potion: {
        int fishc=store_get_fld16(NS_fld16_redfish);
        if (fishc<1) return 0;
        fishc--;
        store_set_fld16(NS_fld16_redfish,fishc);
        game_get_item(NS_itemid_potion,3);
      } return 1;
  }
  return 0;
}
 
void begin_fishprocessor(struct sprite *sprite) {

  // Only propose options where they have one fish and room for at least one output.
  int greenc=store_get_fld16(NS_fld16_greenfish);
  int bluec=store_get_fld16(NS_fld16_bluefish);
  int redc=store_get_fld16(NS_fld16_redfish);
  int gold=store_get_fld16(NS_fld16_gold);
  
  /* Candy and Bugspray, it's fine if you get it for the first time here.
   * But it doesn't make sense to turn fish into Potion if there's no bottle to put the Potion in.
   * For all three, decline to propose if inventory is full. Otherwise we'd happily take your money and fish but to no effect!
   */
  if (greenc) {
    struct invstore *invstore=store_get_itemid(NS_itemid_candy);
    if (invstore&&(invstore->quantity>=invstore->limit)) {
      greenc=0;
    }
  }
  if (bluec) {
    struct invstore *invstore=store_get_itemid(NS_itemid_bugspray);
    if (invstore&&(invstore->quantity>=invstore->limit)) {
      bluec=0;
    }
  }
  if (redc) {
    struct invstore *invstore=store_get_itemid(NS_itemid_potion);
    if (!invstore||(invstore->quantity>=invstore->limit)) {
      redc=0;
    }
  }
  
  // No options, show a different message.
  if (!greenc&&!bluec&&!redc) {
    begin_dialogue(34,sprite);
    return;
  }
  
  struct modal_args_dialogue args={
    .rid=RID_strings_dialogue,
    .strix=35,
    .speaker=sprite,
    .cb=fishprocessor_cb,
    .userdata=sprite,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  if (!modal) return;
  #define ADD(color,tag,strix,qty) if (color##c) { \
    char tmp[64]; \
    struct text_insertion insv[]={ \
      {.mode='i',.i=1}, /* how many fish, always 1 */ \
      {.mode='i',.i=qty}, \
    }; \
    int tmpc=text_format_res(tmp,sizeof(tmp),RID_strings_dialogue,strix,insv,sizeof(insv)/sizeof(insv[0])); \
    if ((tmpc<0)||(tmpc>sizeof(tmp))) tmpc=0; \
    modal_dialogue_add_option(modal,NS_itemid_##tag,tmp,tmpc); \
  }
  ADD(green,candy,36,10)
  ADD(blue,bugspray,37,10)
  ADD(red,potion,38,3)
  #undef ADD
}

/* Fish book, at the processor's shop.
 */
 
static int cb_fish_book(int optionid,void *userdata) {
  if (optionid!=4) return 0;
  const int price=100;
  int gold=store_get_fld16(NS_fld16_gold);
  if (gold<price) {
    begin_dialogue(2,0);
    return 0;
  }
  gold-=price;
  store_set_fld16(NS_fld16_gold,gold);
  bm_sound(RID_sound_treasure);
  store_set_fld(NS_fld_fish_book,1);
  begin_dialogue(149,0);
  g.camera.mapsdirty=1;
  return 0;
}
 
void begin_fish_book() {
  if (store_get_fld(NS_fld_fish_book)) return;
  struct modal_args_dialogue args={
    .rid=RID_strings_dialogue,
    .strix=148,
    .cb=cb_fish_book,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  if (!modal) return;
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,4);
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,5);
}

/* Castleshop. A shop by the castle.
 */
 
static int cb_castleshop(int itemid,int quantity,int price,void *userdata) {
  if (itemid==NS_itemid_heartcontainer) {
    // Generic shop takes care of updating hpmax, but we have to set the guard flag.
    if ((quantity!=1)||store_get_fld(NS_fld_hc1)) return -1;
    store_set_fld(NS_fld_hc1,1);
  }
  return 0;
}
 
void begin_castleshop(struct sprite *sprite) {
  struct modal_args_shop args={
    .rid=RID_strings_dialogue,
    .strix=94,
    .speaker=sprite,
    .cb_validated=cb_castleshop,
  };
  struct modal *modal=modal_spawn(&modal_type_shop,&args,sizeof(args));
  if (!modal) return;
  modal_shop_add_item(modal,NS_itemid_pepper,1,0);
  modal_shop_add_item(modal,NS_itemid_match,2,0);
  modal_shop_add_item(modal,NS_itemid_vanishing,4,0);
  if (!store_get_fld(NS_fld_hc1)) modal_shop_add_item(modal,NS_itemid_heartcontainer,20,1);
}

/* Templeshop: The Jungle Temple's gift shop.
 */
 
void begin_templeshop(struct sprite *sprite) {
  struct modal_args_shop args={
    .rid=RID_strings_dialogue,
    .strix=95,
    .speaker=sprite,
  };
  struct modal *modal=modal_spawn(&modal_type_shop,&args,sizeof(args));
  if (!modal) return;
  modal_shop_add_item(modal,NS_itemid_heart,3,0);
  modal_shop_add_item(modal,NS_itemid_bugspray,1,0);
  modal_shop_add_item(modal,NS_itemid_vanishing,6,0);
  modal_shop_add_item(modal,NS_itemid_magnifier,10,0);
  modal_shop_add_item(modal,NS_itemid_telescope,10,0);
}

/* The Inconvenience Store, at the very southwest corner of the world.
 */
 
void begin_inconvenience(struct sprite *sprite) {
  struct modal_args_shop args={
    .rid=RID_strings_dialogue,
    .strix=100,
    .speaker=sprite,
  };
  struct modal *modal=modal_spawn(&modal_type_shop,&args,sizeof(args));
  if (!modal) return;
  modal_shop_add_item(modal,NS_itemid_candy,1,0);
  modal_shop_add_item(modal,NS_itemid_bugspray,1,0);
  modal_shop_add_item(modal,NS_itemid_bomb,3,0);
  modal_shop_add_item(modal,NS_itemid_jigpiece,20,93);
  modal_shop_add_item(modal,NS_itemid_busstop,10,0);
}

/* Statue of the Crocodile God, in the temple, for buying good luck.
 */
 
static int cb_crocodile(int optionid,void *userdata) {
  if (optionid!=89) return 0;
  int goodluckc=store_get_fld16(NS_fld16_goodluck);
  if (goodluckc>=GOODLUCK_LIMIT) return 0; // oy when did that happen?
  int gold=store_get_fld16(NS_fld16_gold);
  if (gold<10) {
    begin_dialogue(2,0);
    return 0;
  }
  gold-=10;
  store_set_fld16(NS_fld16_gold,gold);
  goodluckc++;
  store_set_fld16(NS_fld16_goodluck,goodluckc);
  bm_sound(RID_sound_treasure);
  return 1;
}
 
void begin_crocodile() {
  int goodluckc=store_get_fld16(NS_fld16_goodluck);
  if (goodluckc>=GOODLUCK_LIMIT) {
    begin_dialogue(87,0); // Too much luck, sorry.
    return;
  }
  struct modal_args_dialogue args={
    .rid=RID_strings_dialogue,
    .strix=88,
    .cb=cb_crocodile,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  if (!modal) return;
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,89);
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,5);
}

/* Med-O-Mat: The coin-operated healthcare machine in Fractia's hospital.
 */
 
static void cb_medomat_played(struct modal *modal,int outcome,void *userdata) {
  if (outcome>0) {
    struct prize prizev[8];
    int prizec=0; // Don't call game_get_prizes(). Medomat is special; it will tell us everything won.
    struct battle *battle=modal_battle_get_battle(modal);
    if (battle&&battle->type->get_prizes) {
      prizec+=battle->type->get_prizes(prizev+prizec,8-prizec,battle);
    }
    struct prize *prize=prizev;
    for (;prizec-->0;prize++) {
      game_get_item(prize->itemid,prize->quantity);
      modal_battle_add_consequence(modal,prize->itemid,prize->quantity);
    }
  }
}
 
static int cb_medomat_choose(int optionid,void *userdata) {
  if (optionid!=4) return 0;
  const int price=1; // Must agree with strings:dialogue#150
  int gold=store_get_fld16(NS_fld16_gold);
  if (gold<price) {
    begin_dialogue(2,0);
    return 0;
  }
  gold-=price;
  store_set_fld16(NS_fld16_gold,gold);
  
  struct modal_args_battle args={
    .battle=NS_battle_medomat,
    .args={
      .difficulty=0x80,
      .bias=0x80, // medomat doesn't change for bias or difficulty, so don't consume a goodluck
      .lctl=1,
      .rctl=0,
      .lface=NS_face_dot,
      .rface=NS_face_monster,
    },
    .right_name=-236, // "Try again!" if you lose. "Monster wins" doesn't really make sense.
    .cb=cb_medomat_played,
    .skip_prompt=1,
  };
  struct modal *modal=modal_spawn(&modal_type_battle,&args,sizeof(args));
  return 0;
}
 
void begin_medomat() {
  struct modal_args_dialogue args={
    .rid=RID_strings_dialogue,
    .strix=150,
    .cb=cb_medomat_choose,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  if (!modal) return;
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,4);
  modal_dialogue_add_option_string(modal,RID_strings_dialogue,5);
}

/* Wishing well.
 */
 
static uint8_t wishing_well_arg[4];

static int wishing_well_get_sprite_position(double *x,double *y) {
  // There should be multiple bump commands with arg NS_activity_wishing_well. Find their midpoint.
  int xsum=0,ysum=0,cmdc=0;
  const struct map *map=g.camera.map;
  if (!map) return 0;
  struct cmdlist_reader reader={.v=map->cmd,.c=map->cmdc};
  struct cmdlist_entry cmd;
  while (cmdlist_reader_next(&cmd,&reader)>0) {
    if (cmd.opcode==CMD_map_bump) {
      int activity=(cmd.arg[2]<<8)|cmd.arg[3];
      if (activity==NS_activity_wishing_well) {
        cmdc++;
        xsum+=cmd.arg[0];
        ysum+=cmd.arg[1];
      }
    }
  }
  if (cmdc<1) return 0;
  *x=map->lng*NS_sys_mapw+(double)xsum/(double)cmdc+0.5;
  *y=map->lat*NS_sys_maph+(double)ysum/(double)cmdc-0.5;
  return 1;
}
 
static int cb_wishing_well(int optionid,void *userdata) {
  if (optionid>0) {
    int ok=0;
    
    if (optionid==1001) { // Princess.
      struct sprite **spritep=GRP(update)->sprv;
      int i=GRP(update)->sprc;
      for (;i-->0;spritep++) {
        struct sprite *sprite=*spritep;
        if (sprite->type!=&sprite_type_princess) continue;
        sprite_kill_soon(sprite);
        ok=1;
        store_set_fld(NS_fld_princess_in_well,1);
        store_set_fld(NS_fld_princess_vengeful,1);
        break;
      }
    
    } else { // Regular inventory, including those driven by fld16.
      struct invstore *invstore=store_get_itemid(optionid);
      if (invstore&&(invstore->quantity>0)) {
        invstore->quantity--;
        store_broadcast('i',optionid,0);
        ok=1;
      } else {
        const struct item_detail *details=item_detail_for_itemid(optionid);
        if (details&&details->fld16) {
          int q=store_get_fld16(details->fld16);
          if (q>0) {
            q--;
            store_set_fld16(details->fld16,q);
            ok=1;
          }
        }
      }
    }
    
    if (ok) {
      store_set_fld16(NS_fld16_wishing_well,optionid);
      bm_sound(RID_sound_glug);
      double x,y;
      if (wishing_well_get_sprite_position(&x,&y)) {
        wishing_well_arg[0]=optionid>>8;
        wishing_well_arg[1]=optionid;
        struct sprite *sprite=sprite_spawn(x,y,0,wishing_well_arg,4,&sprite_type_wishing_well,0,0);
      }
    }
  }
  return 0;
}
 
void begin_wishing_well() {
  
  /* Is something already welled?
   */
  if (store_get_fld16(NS_fld16_wishing_well)) {
    begin_dialogue(154,0);
    return;
  }
  
  /* Scan inventory for things we can toss.
   */
  int itemidv[INVSTORE_SIZE];
  int itemidc=0;
  const struct invstore *invstore=g.store.invstorev;
  int i=INVSTORE_SIZE;
  for (;i-->0;invstore++) {
    if (!invstore->quantity) continue; // We only want depletables, and only if there's positive quantity.
    switch (invstore->itemid) {
      case NS_itemid_match:
      case NS_itemid_bugspray:
      case NS_itemid_candy:
      case NS_itemid_vanishing:
      case NS_itemid_pepper:
      case NS_itemid_bomb:
          itemidv[itemidc++]=invstore->itemid;
          break;
    }
  }
  
  /* Gold and fish are tossable too.
   */
  if (store_get_fld16(NS_fld16_gold)) itemidv[itemidc++]=NS_itemid_gold;
  if (store_get_fld16(NS_fld16_greenfish)) itemidv[itemidc++]=NS_itemid_greenfish;
  if (store_get_fld16(NS_fld16_bluefish)) itemidv[itemidc++]=NS_itemid_bluefish;
  if (store_get_fld16(NS_fld16_redfish)) itemidv[itemidc++]=NS_itemid_redfish;
  
  /* And if there's a Princess present, she's a candidate too.
   */
  struct sprite **spritep=GRP(update)->sprv;
  for (i=GRP(update)->sprc;i-->0;spritep++) {
    struct sprite *sprite=*spritep;
    if (sprite->type!=&sprite_type_princess) continue;
    itemidv[itemidc++]=1001;
    break;
  }
  
  /* It's a little weird to not have anything tossable, but we do have verbiage for that case.
   */
  if (!itemidc) {
    begin_dialogue(155,0);
    return;
  }
  
  /* OK summon a menu.
   */
  struct modal_args_dialogue args={
    .rid=RID_strings_dialogue,
    .strix=156,
    .cb=cb_wishing_well,
  };
  struct modal *modal=modal_spawn(&modal_type_dialogue,&args,sizeof(args));
  if (!modal) return;
  for (i=0;i<itemidc;i++) {
    if (itemidv[i]==1001) { // Princess.
      modal_dialogue_add_option_string_id(modal,RID_strings_battle,6,1001);
    } else {
      const struct item_detail *detail=item_detail_for_itemid(itemidv[i]);
      if (!detail) continue;
      modal_dialogue_add_option_string_id(modal,RID_strings_item,detail->strix_name,itemidv[i]);
    }
  }
}

/* Wishing sewer.
 * The main event is effected with fishpole; this activity just describes its state.
 */
 
void begin_wishing_sewer() {
  if (store_get_fld16(NS_fld16_wishing_well)) {
    begin_dialogue(157,0);
  } else {
    begin_dialogue(153,0);
  }
}

/* Ice Palace Souvenir Shop.
 */
 
void begin_iceshop() {
  struct modal_args_shop args={
    .rid=RID_strings_dialogue,
    .strix=158,
  };
  struct modal *modal=modal_spawn(&modal_type_shop,&args,sizeof(args));
  if (!modal) return;
  modal_shop_add_item(modal,NS_itemid_candy,3,0);
  modal_shop_add_item(modal,NS_itemid_bomb,8,0);
  modal_shop_add_item(modal,NS_itemid_match,5,0);
  modal_shop_add_item(modal,NS_itemid_pepper,7,0);
}

/* Ignis(tm): Your one-stop fire shop.
 */
 
void begin_ignis() {
  struct modal_args_shop args={
    .rid=RID_strings_dialogue,
    .strix=187,
  };
  struct modal *modal=modal_spawn(&modal_type_shop,&args,sizeof(args));
  if (!modal) return;
  modal_shop_add_item(modal,NS_itemid_match,1,0);
  modal_shop_add_item(modal,NS_itemid_pepper,3,0);
  modal_shop_add_item(modal,NS_itemid_bomb,5,0);
}
