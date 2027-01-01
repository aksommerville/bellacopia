/* modal.h
 * Defines the global modals management, and interface for specific types.
 * Main only interacts with modals.
 * Modals should tend to be lean. If there's heavy business work, defer it to something more business-specific.
 */
 
#ifndef MODAL_H
#define MODAL_H

struct modal;
struct modal_type;
struct race_status; // game/race/race.h

/* Generic modal.
 *************************************************************************/
 
struct modal_type {
  const char *name;
  int objlen;
  void (*del)(struct modal *modal);
  
  /* Return <0 or set (modal->defunct) to fail; they are equivalent.
   * Modals may define an arg struct below. Caller provides its size for validation.
   */
  int (*init)(struct modal *modal,const void *arg,int argc);
  
  /* The highest modal with (interactive) set, and any above it, all get updated.
   */
  void (*update)(struct modal *modal,double elapsed);
  
  /* Called for all modals *below* the topmost (interactive).
   * I don't expect most to need it.
   */
  void (*updatebg)(struct modal *modal,double elapsed);
  
  /* The highest modal with (opaque) set, and any above it, all get rendered.
   * You may be asked to render without updating and vice-versa.
   * The first render typically comes before the first update, so be sure you're ready for either after init.
   */
  void (*render)(struct modal *modal);
  
  /* Call when I gain (1) or lose (0) the principal focus, ie I'm the topmost (interactive) modal.
   * New modals will always get a focus callback before their first update, if warranted.
   */
  void (*focus)(struct modal *modal,int focus);
  
  /* egg_client_notify, forwarded to all modals.
   * I think the only interesting key is EGG_PREFS_LANG, but we send them all.
   */
  void (*notify)(struct modal *modal,int k,int v);
};

struct modal {
  const struct modal_type *type;
  int defunct;
  int opaque; // Nothing below me will render, and I promise to clear the whole framebuffer.
  int interactive; // Nothing below me will update.
  int blotter; // Draw a transparent black blotter below me, if no one above is doing it.
  int stay_on_top; // Force this modal above all others. Use sparingly.
};

/* These should only be used by modal.c.
 * To delete a modal, set its (defunct) nonzero.
 * To create one, see modal_spawn() below.
 */
void modal_del(struct modal *modal);
struct modal *modal_new(const struct modal_type *type,const void *arg,int argc);

/* Global modal stack.
 ************************************************************************/

/* Returns WEAK; the new modal is automatically pushed on top of the stack.
 */
struct modal *modal_spawn(
  const struct modal_type *type,
  const void *arg,int argc
);

void modals_update(double elapsed);
void modals_render(); // Always wipes the whole framebuffer.
void modals_drop_defunct();

int modal_is_resident(const struct modal *modal);

/* (type) null to just return the very topmost. Otherwise topmost of that type.
 */
struct modal *modal_get_topmost(const struct modal_type *type);

void modal_debug_stack();//XXX Don't call in production code, and remove before the release.

/* Specific types.
 *********************************************************************/
 
extern const struct modal_type modal_type_hello; // Default. No args.
extern const struct modal_type modal_type_story; // Entire session of Story Mode.
extern const struct modal_type modal_type_arcade; // Entire session of Arcade Mode. Currently unfriendly, amenable more to development than play.
extern const struct modal_type modal_type_pvp; // XXX Temporary arcade mode for early demos. Will probably remove eventually.
extern const struct modal_type modal_type_battle; // Story or Arcade Mode.
extern const struct modal_type modal_type_pause; // Story Mode.
extern const struct modal_type modal_type_dialogue; // Any mode.
extern const struct modal_type modal_type_shop; // Story Mode. Basically dialogue, with shopping-specific extras.
extern const struct modal_type modal_type_cryptmsg; // Special type of dialogue in Story Mode.
extern const struct modal_type modal_type_linguist; // ''
extern const struct modal_type modal_type_cutscene; // Any of several enumerated non-interactive cutscenes.
extern const struct modal_type modal_type_crystal; // Crystal Ball. Invoke as NS_activity_crystal.
extern const struct modal_type modal_type_fishwife; // Story Mode.
extern const struct modal_type modal_type_gameover;
extern const struct modal_type modal_type_toast; // Quick noninteractive, self-dismissing message.
extern const struct modal_type modal_type_tenkey;
extern const struct modal_type modal_type_battle_bet; // Choose a wager and difficulty. (caller launches the actual battle)
extern const struct modal_type modal_type_raceconfig; // Broom Race Mode, outer lobby.
extern const struct modal_type modal_type_broomrace; // Broom Race Mode, main event.
extern const struct modal_type modal_type_pickside;
extern const struct modal_type modal_type_credits;

struct modal_args_story {
  int use_save; // If zero, we start from the beginning and erase any save.
};

struct modal_args_battle {
  int battle; // NS_battle_*
  struct battle_args args;
  void (*cb)(struct modal *modal,int outcome,void *userdata); // -1,0,1 = right wins,tie,left wins. Report consequences back to the modal during this callback.
  void (*cb_final)(struct modal *modal,int outcome,void *userdata); // Same idea, but called as we dismiss, after the report. Fine to use both.
  void *userdata;
  int left_name,right_name; // NS_strings_battle. Highly recommended for NS_face_monster, otherwise we can assume "Dot" or "Princess". <0=strix of custom message.
  int skip_prompt; // We normally do a generic "Battle draws near!" hopefully with some helpful instructions.
  int nameless_prompt; // Do the generic prompt but don't try to say the participant's names. Just "Rollerskates Contest!".
  int skip_outtro; // We normally wait for a keystroke after completion, while reporting the winner and consequences.
};

struct modal_args_pause {
  int system_only; // Nonzero to include only the "System" vellum, for "Settings" from Hello.
};

struct modal_args_dialogue {
  const char *text;
  int textc;
  int rid,strix; // Only used if (text) null.
  const struct text_insertion *insv;
  int insc;
  struct sprite *speaker;
  int speakerx,speakery; // Framebuffer pixels; only used if (speaker) null.
  int (*cb)(int optionid,void *userdata); // Return >0 to acknowledge, suppresses sound effects. We dismiss either way. (optionid) zero if cancelled.
  void *userdata;
};

struct modal_args_shop {
  const char *text;
  int textc;
  int rid,strix; // Only used if (text) null.
  const struct text_insertion *insv;
  int insc;
  struct sprite *speaker;
  int speakerx,speakery; // Framebuffer pixels; only used if (speaker) null.
  int (*cb)(int itemid,int quantity,void *userdata); // Return >0 to acknowledge, suppresses ordinary purchasing reaction. (itemid) zero if cancelled.
  int (*cb_validated)(int itemid,int quantity,int price,void *userdata); // Do the quantity and price validation, and call just before committing. Nonzero to abort purchase. Quantity and price are the real final values.
  void *userdata;
};

struct modal_args_cryptmsg {
  const char *src; // G0 + 0xc1..0xda are Old Goblish.
  int srcc;
};

struct modal_args_linguist {
  struct sprite *speaker;
};

#define CUTSCENE_CONTEXT_STORY       1 /* Telling a story to myself from the pause modal. */
#define CUTSCENE_CONTEXT_TREE        2 /* Same as STORY but there's a tree listening. */
#define CUTSCENE_CONTEXT_INTERRUPT   3 /* Gameplay interrupted suddenly. */
#define CUTSCENE_CONTEXT_EXPECTEDISH 4 /* Comes up at an unsurprising breaking point in play, like end of a battle. */
#define CUTSCENE_DIVIDE_Y 120 /* If cutscenes render below this line, it will get cut off. */
struct modal_args_cutscene {
  int strix_title; // Identifier, from the story.
  int context;
  void (*cb)(void *userdata);
  void *userdata;
};

struct modal_args_fishwife {
  int rid,strix; // For the prompt.
  struct sprite *speaker;
};

struct modal_args_gameover {
  int dummy; // Probly don't need any extra context for gameover, death is death.
};

struct modal_args_toast {
  int fld16; // Identifies the message.
  int itemid; // Show quantity for this item, if (fld16) zero.
};

struct modal_args_tenkey {
  int value;
  void (*cb)(int value,void *userdata);
  void *userdata;
};

struct modal_args_battle_bet {
  void (*cb)(int wager,int bias,int payout,void *userdata); // wager zero if cancelled.
  void *userdata;
};

struct modal_args_broomrace {
  int playerc;
  int raceid;
};

struct modal_args_credits {
  void (*cb)(void *userdata);
  void *userdata;
};

struct modal_args_pickside {
  void (*cb)(void *userdata,int ok);
  void *userdata;
};

/* Initiators of modal_battle should call this during their callback to have consequences reported to the user.
 * If you win a no-quantity item from battle (are we doing that?), use (d==0).
 * Use NS_itemid_text with (d) a strix in RID_strings_battle, for loose text.
 * This does not effect any changes, it only talks about them.
 */
void modal_battle_add_consequence(struct modal *modal,int itemid,int d);
struct battle *modal_battle_get_battle(struct modal *modal);

int modal_pause_is_system_only(const struct modal *modal);

void modal_pause_click_tabs(struct modal *modal,int x,int y);
struct invstore *modal_pause_get_highlighted_item(); // The inventory vellum persists its position across modals. You can query that.
int modal_pause_get_inventory_position(); // => 1..INVSTORE_SIZE-1; index in (g.store.invstore)
void modal_pause_set_inventory_position(int p);
int get_puzzle_planes(int *v,int a); // [vellum_map.c], returns NS_plane_* for all the planes expected to contain a puzzle.
void vellum_map_reset_cache(); // [vellum_map.c], there's some private bookkeeping that needs reset when the session clears.

int modal_dialogue_add_option(struct modal *modal,int optionid,const char *src,int srcc);
int modal_dialogue_add_option_string(struct modal *modal,int rid,int strix); // convenience; (strix) is (optionid) too.
int modal_dialogue_add_option_string_id(struct modal *modal,int rid,int strix,int optionid); // same, but explicit (optionid)
void modal_dialogue_set_default(struct modal *modal,int optionid); // Must add the option first.
void modal_dialogue_set_callback(struct modal *modal,int (*cb)(int optionid,void *userdata),void *userdata);
struct modal *modal_dialogue_simple(int rid,int strix); // Convenience for static text.

/* Fails on invalid itemid.
 * (quantity) zero to permit any quantity, in which case (price) is per-unit.
 * With a nonzero (quantity), you can only buy that quantity, and (price) is for the set.
 * eg the carpenter makes a fixed quantity of matches, or if you're selling heart containers, obviously you're selling just one.
 */
int modal_shop_add_item(struct modal *modal,int itemid,int price,int quantity);

struct modal *modal_toast_itemid(uint8_t itemid);

void modal_broomrace_report_completion(struct modal *modal,const struct race_status *status);

/* Call modal_pickside_require() before doing anything 2-player.
 * Returns >0 if we're presenting the modal, not that you should need to care.
 * If we haven't yet established which player is on which side, present a modal where the two players pick left or right.
 * Egg is good about making [1] the first to interact and [2] the second, but that doesn't tell us which side of the sofa they're sitting on.
 * And our battles have a strong sense of "left=one right=two".
 * Main will call modal_pickside_apply() immediately after reading input from the platform. We may swizzle [1] and [2].
 */
int modal_pickside_require(void (*cb)(void *userdata,int ok),void *userdata);
void modal_pickside_apply(int *inputv/*3*/);

#endif
