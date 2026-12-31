/* game.h
 * High-level actions for story mode.
 */
 
#ifndef GAME_H
#define GAME_H

struct map;
struct sprite;
struct sprite_type;

/* Top-level global events: game.c
 **************************************************************************************/

/* Resets all the loose globals.
 * Store, camera, etc.
 */
int game_reset(int use_save);

/* Does not update the entire game state.
 * Just the disorganized globals.
 * See modal_story.c
 */
void game_update(double elapsed);

/* modal_story should call when a map becomes visible.
 * Spawns static sprites. Maybe other things. Indexing poi?
 */
int game_welcome_map(struct map *map);

/* modal_story should call when a new map acquires the principal focus.
 * Change song, apply weather, etc.
 */
int game_focus_map(struct map *map);

/* (mapid) must contain a hero spawn point, we fail immediately if not.
 * Does not move immediately. We negatiate a transition with camera, and move the hero when it takes effect.
 */
int game_warp(int mapid,int transition);

void game_hurt_hero();
void game_begin_gameover(); // Called by game_hurt_hero when warranted, but also sprite_hero.c:hero_hurt calls it.

/* Takes care of goodluck and power glove for you.
 * All battles should call this, unless you have a good reason not to.
 */
uint8_t bm_battle_bias(int battleid);

/* Inventory: inventory.c
 *********************************************************************************/

/* Does all the bells and whistles.
 * Returns nonzero if anything collected.
 * If (itemid==NS_itemid_jigpiece), (quantity) must be the mapid.
 */
int game_get_item(int itemid,int quantity);

/* If you add an item via store_add_itemid() directly, you *must* call this after.
 * It might trigger the all-items-collected cutscene.
 */
void game_check_inventory_completion();

/* Fails if this thing isn't losable, quantity is zero or negative, or quantity exceeds possessed quantity.
 * Does not perform any bells or whistles (ie it's not the exact opposite of game_get_item).
 */
int game_lose_item(int itemid,int quantity);

/* Static metadata per itemid.
 */
struct item_detail {
  uint8_t tileid; // image:pause, the most generic look.
  uint8_t hand_tileid; // item:hero, to overlay on her sprite.
  int strix_name; // strings:item, just the name.
  int strix_help; // strings:item, extra text to display when we get the item.
  int initial_limit; // Zero if quantity not applicable. If negative, it's a fld16 holding the limit.
  int inventoriable; // May add to inventory.
  int intermediate; // If (inventoriable), it behaves normally but doesn't count for completion purposes. eg war letters.
  int fld16; // Zero or NS_fld16_* where to store the quantity.
};
const struct item_detail *item_detail_for_itemid(int itemid);
const struct item_detail *item_detail_for_equipped();

/* Handles all the odd things. Singleton items, non-inventory items, all of it.
 * Also optionally returns the limit, since we're already in there.
 */
int possessed_quantity_for_itemid(int itemid,int *limit);

/* Apply language-specific rules to massage an item's name into context.
 * As we add languages, we might need to add criteria.
 */
int item_name_contextualize(char *dst,int dsta,int itemid,int quantity,int start_of_sentence);

/* Return zero or itemid, something you caught around the given cell.
 */
int game_choose_fish(int x,int y,int z);

/* Decide what should be awarded for winning some battle, accounting for current state.
 * (monsterarg) is the 4-byte argument to a monster sprite, or null.
 * Never returns more than (a).
 * This is not the whole story. See battle_type.get_prizes.
 */
struct prize {
  int itemid,quantity;
};
int game_get_prizes(struct prize *v,int a,int battle,const uint8_t *monsterarg);

/* Activities: activity/*.c
 ********************************************************************************/

/* (initiator) is optional. Typically an npc.
 */
void game_begin_activity(int activity,int arg,struct sprite *initiator);

int game_activity_sprite_should_abort(int activity,int arg,const struct sprite_type *type);

/* Partner to NS_activity_tolltroll, so the sprite can set its appearance.
 * Returns itemid, or zero if the troll has already been paid off.
 * Pass this appearance back as (arg) to game_begin_activity(NS_activity_tolltroll).
 */
int tolltroll_get_appearance();

/* [LRUD]. Returns nonzero if valid, zero if invalid.
 */
int game_cast_spell(const char *src,int srcc);

int busstop_by_index(int p);
int busstop_name_by_index(int p);

/* Compass targets: targets.c
 ********************************************************************************/

/* Generate a list of things the compass can target.
 * Never more than (dsta).
 * Returned values are strix in strings:item, hopefully a short name for the target.
 */
int game_list_targets(int *dstv,int dsta,int mode);
#define TARGET_MODE_AVAILABLE 0 /* Dot has it. Should propose as an option in the compass's menu. */
#define TARGET_MODE_ALL       1 /* All known targets. */
#define TARGET_MODE_UPGRADE   2 /* Targets you don't have yet, for the menu at Magnetic North. */

/* Get the position in plane meters for the given compass target on the given plane.
 * All targets are positionable on all planes. We'll point to a door if the real thing is somewhere else.
 * >=0 on success. Failure is possible if (strix) is unknown or if the map set is defective and we can't find a path.
 * >0 if you're on the right plane already.
 * Expensive, please don't spam.
 * (px,py) are the position on plane (z) that you're searching from. Only relevant for plane zero.
 * This does not account for maps' hints_override; if you allow overrides, you must check those separately.
 */
int game_get_target_position(int *lng,int *lat,int px,int py,int z,int strix);

/* Main must call just once, after initializing the maps store.
 * Scans all maps and indexes compass targets.
 */
int game_init_targets();

/* For upgrading and downgrading the compass.
 * Beyond the built-in targets, we won't report as available until you've enabled it.
 */
void game_disable_all_targets();
void game_enable_target(int strix);

/* Position in plane meters of the current hints_override.
 * eg for treadlepass, or other challenges that interfere with compass, divining rod, and magnifier.
 * (fld) should be (g.camera.map->hints_override), it's really just for validation.
 * Fails if nothing found.
 */
int game_get_hints_override_position(int *x,int *y,int fld);

/* Generate a list of select POI within a given radius of a point on one plane.
 * Never returns more than (dsta). Stops searching when full, so it doesn't necessarily return the closest.
 * Will not return secrets already got.
 * For Magnifier.
 */
struct secret {
  struct map *map;
  struct cmdlist_entry cmd;
  double x,y; // Plane meters to center of tile (ie n.5)
  double d2; // (sqrt(d2)) if you need the real distance, I figure we don't always need it.
};
int game_find_secrets(struct secret *dst,int dsta,double x,double y,int z,double radius);

/* Nonzero if the cartographer can currently tell you something.
 * (crystal ball uses this).
 */
int cartographer_has_advice();

/* Textual advice from Crystal Ball or Princess: advice.c
 *****************************************************************************************/

/* Generate textual advice for the Crystal Ball.
 */
int game_get_crystal_ball_advice(char *dst,int dsta);

/* Gossip from the Princess.
 * She is essentially a second crystal ball, but a slightly dumber one.
 */
int game_get_gossip(char *dst,int dsta);

/* Completion: completion.c
 **************************************************************************************/

/* The short answer, determined as efficiently as possible.
 * 0,1,2 = none,any%,100%
 * Mind that it is possible to skip from 0 to 2, if the last thing you do is strangle a Root Devil.
 */
int game_get_completion();

int game_is_minimalist_complete();
int game_is_minimalist_pending(); // or complete

/* Get the things for stats vellum, in the preferred display order.
 * We don't produce Total Completion or Play Time.
 */
struct completable {
  int strix; // strings:1
  int numer; // 0..denom
  int denom; // >0
};
int game_get_completables(struct completable *dst,int dsta);

/* Populate (dst) with the total numerator and denominator.
 * Returns sanitized percentage. 0 or 100 only if we are truly zero or complete.
 * This percentage uses some opaque weights, it's not just (numer/denom).
 */
int completables_total(struct completable *dst,const struct completable *src,int srcc);

/* Given a strix in strings:1, how much does this field contribute to the total?
 * By default, each completable has equal weight, regardless of how many data points contribute to it.
 * Can be zero, for unknown things.
 */
double weight_for_completable(int strix);

/* Returns a song rid for the outer world, depending on progress.
 */
int bm_song_for_outerworld();

/* Fill (ridv) with the list of songs available for the outerworld, if you have a phonograph.
 */
struct song_name_and_rid {
  int name; // RID_strings_item
  int rid;
};
int bm_get_available_songs(struct song_name_and_rid *dstv,int dsta);

int bm_count_flowers(); // => 0..7

/* Nonzero if the constituent states are satisfied but the the final flag is unset.
 * We don't set that final flag, or produce any other side effects.
 */
int last_heart_container_was_collected();
int last_gold_upgrade_was_collected();

void cartographer_reset(); // cartographer.c
void bm_poll_completion(); // game.c

int have_progressive_endorsement(int fldid); // eg NS_fld_postguild_hospital for NS_fld_endorse_hospital

/* Encryption puzzle: cryptmsg.c
 *******************************************************************************/

/* Get an encrypted message (in Old Goblish) for the crypto sidequest.
 * Punctuation is all ASCII G0, and letters are all 0xc1..0xda (ie ASCII uppercase + 0x80).
 * image:fonttiles is equipped to display this.
 */
int cryptmsg_get(char *dst,int dsta,int which);

/* Notify that a seal is being stood on, or exitted.
 */
void cryptmsg_press_seal(int id);
void cryptmsg_release_seal(int id);

void cryptmsg_notify_item(int itemid);

/* If (battle,itemid) is the key to the star door, effect the change and return nonzero.
 * Monster should call whenever the hero loses.
 */
int cryptmsg_check_star_door(int battle,int itemid);

/* Overwrites (v), replacing G0 letters with [A-Z]+0x80.
 * This always encrypts; it doesn't check NS_fld_no_encryption or any other business logic.
 */
void cryptmsg_encrypt_in_place(char *v,int c);

/* Write the Spell of Translating into (dst) and return its length.
 * Output undefined if return >dsta. The length is always 6, but you can pretend not to know that.
 * Returns zero if you haven't bought it yet, and not (require).
 * Content is some combination of [LRUD].
 * If (require), we may initialize the cryptmsg innards.
 */
int cryptmsg_get_spell(char *dst,int dsta,int require);

void cryptmsg_translate_next();

/* The Labyrinth: labyrinth.c
 **************************************************************************/

/* Call when descending into the labyrinth.
 * This generates a new seed and hence a whole new maze.
 */
void labyrinth_reset();

/* Call for any map with (z==NS_plane_labyrinth1), to replace its moveable walls.
 * If we don't have a seed yet, this generates one. But won't replace an existing seed.
 */
void labyrinth_freshen_map(struct map *map);

/* Statue Maze: statuemaze.c
 ***********************************************************************/
 
#define STATUEMAZE_COLC 5
#define STATUEMAZE_ROWC 3

#define STATUEMAZE_APPEARANCE_MERMAID 0
#define STATUEMAZE_APPEARANCE_BEAR 1
#define STATUEMAZE_APPEARANCE_MINOTAUR 2
#define STATUEMAZE_APPEARANCE_WYVERN 3
#define STATUEMAZE_APPEARANCE_PENGUIN 4

#define STATUEMAZE_APPEARANCE(cell) (((cell)>>4)&15)
#define STATUEMAZE_N 0x01
#define STATUEMAZE_W 0x02
#define STATUEMAZE_E 0x04
#define STATUEMAZE_S 0x08

/* Controller should call before it needs the maze.
 * Lazy load. If we already have content, we quickly noop.
 * If we need to generate a seed, we do. But if it already exists, we use what's there.
 * You can reset it by setting NS_fld16_statuemaze_seed zero.
 * Or force a specific puzzle by setting that nonzero.
 * You don't actually need to call this ever; all our public entry points do.
 */
void statuemaze_require();

/* Fill a grid (STATUEMAZE_COLC*STATUEMAZE_ROWC) with the fail mask in low 4 bits, and appearance in high 4.
 * Calls statuemaze_require() first.
 * Note that this model grid is just the statues. Caller is responsible for expanding into the gaps between statues.
 */
void statuemaze_get_grid(uint8_t *dst);

/* Get plain text describing one of the rules.
 * There are four messages, msgid 0..3
 */
int statuemaze_get_message(char *dst,int dsta,int msgid);

/* Stories: stories/stories.c
 **************************************************************************/
 
struct story {
  uint8_t tileid_small; // 0x10..0x1f, in image:stories, to go on the shelf.
  uint8_t tileid_large; // 2x2 tiles, this is the top left. image:stories.
  int strix_title; // strings:stories
  int strix_desc; // strings:stories
  int fld_present; // Typically some other business-level field, what makes the story available.
  int fld_told; // Specific to this story, whether we've told it to a tree.
  const struct story_step  { // (stepv) must terminate with {0,0}.
    void (*render)(double t,int strix,int framec); // (t) in seconds, counting up from zero each step. (strix) in case you reuse functions with some private dispatching. (framec) from zero.
    int strix; // RID_strings_stories
    int (*condition)(); // Return nonzero or leave null to run this step. Return zero to skip.
  } *stepv;
};

const struct story *story_by_index(int p);
const struct story *story_by_index_present(int p); // Contiguous (p) but only returns present stories.
const struct story *story_by_fld_present(int fld_present);
const struct story_step *story_stepv_by_strix(int strix_title);

/* Run the cutscene or whatever, and if there's an unsatisfied tree nearby, mark both tree and story satisfied.
 */
void game_tell_story(const struct story *story);

/* Weather and such: weather.c
 ***********************************************************************/
 
/* (dir) is [LRUD], the direction of the snowglobe stroke.
 * Loose objects will slide the opposite direction.
 */
void bm_start_earthquake(char dir);
void bm_update_earthquake(double elapsed);

/* Zookeepers: zoo.c
 ***************************************************************************/

// Return the count of animals in this zoo, given the first fld eg NS_fld_zoo1_0.
int zoo_get_count(int fld);

/* Convenience to scan all the fields associated with this zoo. Call with NS_fld_zooN_0 only.
 * If you supply (fld) that isn't a zoo zero field, the answer will be YES.
 */
int zoo_is_finished(int fld);

int zoo_get_spriteid(int fld);
int zoo_get_fldid(int fld0,int p);

int zoo_get_ticker_text(char *dst,int dsta,int fld);

/* Returns nonzero if this sprite for this map has been zoo'd already and should not spawn.
 * spawner calls it immediately before spawning. I don't imagine anyone else would be interested.
 */
int zoo_should_suppress_monster(int spriteid,int mapid,int rspriteid);

/* The zoo has a private cache that you must clear when resetting the game.
 */
void zoo_reset();

/* Surveyor contest: surveyor.c
 ************************************************************************/
 
void surveyor_require();

/* Returns one of:
 *  -1: Was solved but now invalid.
 *   0: Still unsolved.
 *   1: Was solved and no change.
 *   2: Newly solved.
 * We also set NS_fld_surveyor_complete accordingly.
 */
int surveyor_check();

/* map_freshen_tiles() calls this when (map->surveyor) set.
 * If this map has a surveyor remote tile, update (v).
 */
void surveyor_apply_map(struct map *map);

#endif
