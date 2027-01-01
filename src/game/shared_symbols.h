#ifndef SHARED_SYMBOLS_H
#define SHARED_SYMBOLS_H

#define EGGDEV_importUtil "stdlib,graf,font,res,text"

/* A map is exactly the width, and slightly taller, than the framebuffer.
 * It is important that maps not be smaller than the framebuffer: Camera will assume no more than 4 can be visible at a time.
 */
#define NS_sys_tilesize 16
#define NS_sys_mapw 20
#define NS_sys_maph 12
#define FBW 320
#define FBH 180

#define NS_dir_nw  0x80
#define NS_dir_n   0x40
#define NS_dir_ne  0x20
#define NS_dir_w   0x10
#define NS_dir_mid 0x00
#define NS_dir_e   0x08
#define NS_dir_sw  0x04
#define NS_dir_s   0x02
#define NS_dir_se  0x01

#define CMD_map_dark            0x01 /* --- */
#define CMD_map_battle_jigpiece 0x02 /* --- ; No placed jigpiece. Participating battles may award it as a prize. Ensure such a battle exists here. */
#define CMD_map_image           0x20 /* u16:rid */
#define CMD_map_song            0x21 /* u16:rid */
#define CMD_map_wind            0x22 /* u8:edges u8:reserved ; edges:0x40,0x10,0x08,0x02 */
#define CMD_map_parent          0x23 /* u16:rid ; For jigsaw purposes, I belong to this other map. One level of redirection only, please. */
#define CMD_map_barrelhat       0x24 /* u16:pos ; Must also be switchable */
#define CMD_map_pylon           0x25 /* u16:pos ; Used only by labyrinth, marks the top-left pylon so we can infer the rest. */
#define CMD_map_statuemaze      0x26 /* u16:pos ; Used only by statuemaze, marks the position of the first statue. */
#define CMD_map_rspriteres      0x27 /* u16:rid ; Limit one per map. May combine with a la carte 'rsprite' commands. */
#define CMD_map_cameralock      0x28 /* u16:fld ; No lock if (fld) set. */
#define CMD_map_surveyor        0x29 /* u16:fld16 ; This map is a candidate for remote surveyor-contest tiles. */
#define CMD_map_hints_override  0x2a /* u16:fld ; If field unset, the hinting items behave different here. Compass, Divining Rod, Magnifier, Crystal Ball. */
#define CMD_map_setfld          0x2b /* u16:fld ; Sets to one first time you visit this map. */
#define CMD_map_position        0x40 /* u8:lng u8:lat u8:z u8:reserved ; REQUIRED. (z==0) for singletons, and (lng,lat) must still be unique for them. */
#define CMD_map_switchable      0x41 /* u16:pos u16:fld ; tileid+1 if fld set */
#define CMD_map_treadle         0x42 /* u16:pos u16:fld ; tileid+1 if fld set, clears fld on load and sets when touched */
#define CMD_map_stompbox        0x43 /* u16:pos u16:fld ; tileid+1 if fld set, toggles when touched */
#define CMD_map_root            0x44 /* u16:pos u16:fld */
#define CMD_map_seal            0x46 /* u16:pos u16:id ; For crypto puzzle, but can be a generic "standing on something" poi. (1,2,3)=(bone,leaf,star) */
#define CMD_map_switchable2     0x47 /* u16:pos u16:fld ; Same as `switchable` but tileid+2 if set, for double-wide features. */
#define CMD_map_target          0x48 /* u16:pos u16:strix ; strings:item, loose unflagged targets for compass and princess. */
#define CMD_map_busstop         0x49 /* u16:pos u16:busstop ; Place on the sign itself, should be solid with room below. */
#define CMD_map_battlemark      0x4a /* u16:pos u16:id ; Generic marker for battle maps. */
#define CMD_map_zookeeper       0x4b /* u32:bounds ; For sprite_zookeeper, marks the carpet. */
#define CMD_map_endorsement     0x4c /* u16:pos u16:fld ; Fractia endorsement banners. 3 states. */
#define CMD_map_race            0x4d /* u16:pos u8:raceid u8:seq */
#define CMD_map_track           0x4e /* u16:pos u8:raceid u8:seq ; Just like (race) but for CPU only, and finer-grained. */
#define CMD_map_flammable       0x4f /* u16:pos u16:fld */
#define CMD_map_ifitem          0x50 /* u16:pos u8:itemid s8:delta ; switchable, but keyed off an item, and arbitrary tileid delta. */
#define CMD_map_flammable2      0x51 /* u16:pos u16:fld ; Affects me and (+1,0); on tiles are +0x10. */
#define CMD_map_sprite          0x60 /* u16:pos u16:rid u32:arg */
#define CMD_map_rsprite         0x61 /* u16:rid u8:weight u8:limit u32:arg ; Must remain identical to the "rsprite" command in rsprite resources. */
#define CMD_map_door            0x62 /* u16:pos u16:rid u16:dstpos u16:activity */
#define CMD_map_compass         0x63 /* u16:pos u16:compass u16:fld u16:reserved ; For compass targets that can't be inferred generically. */
#define CMD_map_buriedtreasure  0x64 /* u16:pos u16:fld u16:itemid u8:quantity u8:reserved */
#define CMD_map_bump            0x65 /* u16:pos u16:activity u16:arg_or_stringsid u16:strix ; Trigger static text or activity when colliding with a solid. For signs and such. */
#define CMD_map_triggeronce     0x66 /* u16:pos u16:fld u16:activity u16:arg ; Like a treadle, but it will only fire once ever. Only if hero touches, and doesn't matter if you're flying. */
#define CMD_map_fishodds        0x67 /* u16:pos u16:fishodds u16:itemid u16:fld ; OOB to cover the whole map, and must not use (itemid,fld) then. */
#define CMD_map_burieddoor      0x68 /* u16:pos u16:rid u16:dstpos u16:fld */
#define CMD_map_debugmsg        0xe0 /* ...:text ; Drawn hackfully over the map's image. For use during dev. */

#define CMD_rsprite_rsprite     0x61 /* u16:rid u8:weight u8:limit u32:arg ; Intentionally identical to map's "rsprite" command. You can read rsprite res as maps. */

#define CMD_sprite_noxform       0x01 /* --- ; npc */
#define CMD_sprite_passive_solid 0x02 /* --- ; Hint to put me in the solid group when moving due to earthquake or similar. */
#define CMD_sprite_image         0x20 /* u16:rid */
#define CMD_sprite_tile          0x21 /* u8:tileid u8:xform */
#define CMD_sprite_type          0x22 /* u16:sprtype */
#define CMD_sprite_layer         0x23 /* u16:layer ; hero at 100 */
#define CMD_sprite_weight        0x24 /* u16:weight ; NS_sprtype_pushable. 0=always, 1=glove */
#define CMD_sprite_ornament      0x25 /* u8:framec u8:delay_4ms ; NS_sprtype_ornament */
#define CMD_sprite_iffld         0x26 /* u16:fld ; spawn only if (fld) set, at load only, no listener */
#define CMD_sprite_physics       0x40 /* b32:physics ; which are impassable */
#define CMD_sprite_hitbox        0x41 /* s8:l s8:r s8:t s8:b ; pixels, default (-8,8,-8,8) */
#define CMD_sprite_groups        0x42 /* b32:sprgrp */
#define CMD_sprite_monster       0x60 /* u16:battle u4.4:radius u4.4:speed u16:name(RID_strings_battle) u16:reserved ; NS_sprtype_monster,npc,battlepass */
#define CMD_sprite_guild         0x61 /* u16:battle u16:name(RID_strings_battle) u16:fld u16:fld_progressive ; NS_sprtype_guild */
#define CMD_sprite_battlepass    0x80 /* u16:fld u16:strix_prompt u16:strix_after u16:strix_fight u16:strix_cancel s8:dx s8:dy */

#define CMD_race_plane     0x20 /* u16:plane */
#define CMD_race_laps      0x21 /* u16:c */
#define CMD_race_target    0x22 /* u16:s */
#define CMD_race_win       0x24 /* u16:fld */
#define CMD_race_time      0x25 /* u16:fld16 */

#define NS_tilesheet_physics 1
#define NS_tilesheet_jigctab 2 /* rgb332 */
#define NS_tilesheet_family 0
#define NS_tilesheet_neighbors 0
#define NS_tilesheet_weight 0

#define NS_physics_vacant 0
#define NS_physics_solid 1
#define NS_physics_water 2
#define NS_physics_grabbable 3 /* solid, but hookshot can grab */
#define NS_physics_safe 4 /* vacant, but monsters won't go unless chasing */
#define NS_physics_hole 5 /* water, but no splash */
#define NS_physics_vanishable 6 /* solid, unless you're using vanishing cream */
#define NS_physics_ice 7 /* vacant, but the hero will slide to the wall */

/* Map planes.
 * Include "NOJIGSAW" in the comment, for the saved game editor.
 */
#define NS_plane_singletons    0 /* NOJIGSAW */
#define NS_plane_outerworld    1
#define NS_plane_tunnel1       2 /* The whole underworld. */
#define NS_plane_caves1        3 /* Mountains, where the goblins live. */
#define NS_plane_labyrinth1    4 /* jungle */
#define NS_plane_temple_ground 5 /* NOJIGSAW */
#define NS_plane_seamonster    6 /* NOJIGSAW */
#define NS_plane_icepalace     7 /* Enter in the North. */

#define NS_busstop_cheapside 1
#define NS_busstop_fractia 2
#define NS_busstop_temple 3
#define NS_busstop_castle 4
#define NS_busstop_magneticnorth 5
#define NS_busstop_botire 6

#define NS_sprgrp_keepalive    0 /* All sprites are in this group. */
#define NS_sprgrp_deathrow     1 /* Everything here gets killed at the end of each update. */
#define NS_sprgrp_visible      2 /* Render order. Unusual for a sprite not to be here. */
#define NS_sprgrp_update       3 /* Get an update each frame. */
#define NS_sprgrp_solid        4 /* Participates in physics. */
#define NS_sprgrp_hazard       5 /* Damages the hero on contact. */
#define NS_sprgrp_hero         6 /* Should have exactly one member. */
#define NS_sprgrp_grabbable    7 /* Interacts with hookshot. */
#define NS_sprgrp_floating     8 /* Presumably solid, but doesn't interact with treadles etc. */
#define NS_sprgrp_light        9 /* Light source in darkened rooms. */
#define NS_sprgrp_monsterlike 10 /* Hero, princess, candy, and anything else monsters pay attention to. */
#define NS_sprgrp_moveable    11 /* Can be moved by external forces like bomb and snowglobe. */
#define NS_sprgrp_hookpull    12 /* If (grabbable), pull the hero to me, not me to her. */

#define NS_transition_cut 0
#define NS_transition_spotlight 1
#define NS_transition_crossfade 2
#define NS_transition_fadeblack 3
#define NS_transition_fromblack 4 /* Start with a hard cut to black, then fade in. */

// Compass target classes. Value is strix in strings:item for the target's display name.
#define NS_compass_home 40
#define NS_compass_north 42
#define NS_compass_rootdevil 38
#define NS_compass_sidequest 39
#define NS_compass_heartcontainer 36
#define NS_compass_gold 27
#define NS_compass_auto 41
#define NS_compass_castle 66
#define NS_compass_walk1 246 /* Walk targets match NS_fld_*, not a string */
#define NS_compass_walk2 247
#define NS_compass_walk3 248
#define NS_compass_walk4 249
#define NS_compass_walk5 250

// Face choices for battle.
#define NS_face_monster 0 /* "The monster", whatever the game prefers. */
#define NS_face_dot 1
#define NS_face_princess 2
#define NS_face_moonsong 3 /* For open world races only. */

#define NS_fishodds_default 0 /* All colors possible, green much more likely. */
#define NS_fishodds_never   1 /* No fish here, ever. */
#define NS_fishodds_parent  2 /* Use my (itemid,fld) first, but defer to parent plane otherwise. */
#define NS_fishodds_green   3 /* All green. */
#define NS_fishodds_blue    4 /* All blue. */
#define NS_fishodds_red     5 /* All red. */
#define NS_fishodds_rich    6 /* Always catch a fish, and higher-value ones are likelier than usual. */

/* Everything you can pick up has an itemid.
 * So this includes gold, keys, powerups (things that don't go in inventory).
 */
#define NS_itemid_stick 1
#define NS_itemid_broom 2
#define NS_itemid_divining 3
#define NS_itemid_match 4
#define NS_itemid_wand 5
#define NS_itemid_fishpole 6
#define NS_itemid_bugspray 7
#define NS_itemid_potion 8
#define NS_itemid_hookshot 9
#define NS_itemid_candy 10
#define NS_itemid_magnifier 11
#define NS_itemid_vanishing 12
#define NS_itemid_compass 13
#define NS_itemid_gold 14
#define NS_itemid_greenfish 15
#define NS_itemid_bluefish 16
#define NS_itemid_redfish 17
#define NS_itemid_heart 18
#define NS_itemid_jigpiece 19
#define NS_itemid_bell 20
#define NS_itemid_heartcontainer 21
#define NS_itemid_barrelhat 22
#define NS_itemid_telescope 23
#define NS_itemid_shovel 24
#define NS_itemid_pepper 25
#define NS_itemid_text 26 /* Not a real item. For modal_battle_add_consequence, with a strix in strings:battle. */
#define NS_itemid_letter1 27 /* blue to red */
#define NS_itemid_letter2 28 /* ...improved */
#define NS_itemid_letter3 29 /* red to blue */
#define NS_itemid_letter4 30 /* ...improved */
#define NS_itemid_bomb 31
#define NS_itemid_stopwatch 32
#define NS_itemid_busstop 33
#define NS_itemid_snowglobe 34
#define NS_itemid_tapemeasure 35
#define NS_itemid_phonograph 36
#define NS_itemid_crystal 37
#define NS_itemid_glove 38
#define NS_itemid_marionette 39
#define NS_itemid_seamonster 40
#define NS_itemid_cuppa1 41 /* Fakeish item for single-serving potions. */
#define NS_itemid_cuppa2 42
#define NS_itemid_cuppa3 43
#define NS_itemid_cuppatutti 44
#define NS_itemid_wishing_well 45 /* Placeholder meaning "whatever's in the well". */
#define NS_itemid_buried_bridge 46 /* Fake item for use with fishodds. */
#define NS_itemid_secrets_book 47
#define FOR_EACH_itemid \
  _(stick) \
  _(broom) \
  _(divining) \
  _(match) \
  _(wand) \
  _(fishpole) \
  _(bugspray) \
  _(potion) \
  _(hookshot) \
  _(candy) \
  _(magnifier) \
  _(vanishing) \
  _(compass) \
  _(gold) \
  _(greenfish) \
  _(bluefish) \
  _(redfish) \
  _(heart) \
  _(jigpiece) \
  _(bell) \
  _(heartcontainer) \
  _(barrelhat) \
  _(telescope) \
  _(shovel) \
  _(pepper) \
  _(text) \
  _(letter1) \
  _(letter2) \
  _(letter3) \
  _(letter4) \
  _(bomb) \
  _(stopwatch) \
  _(busstop) \
  _(snowglobe) \
  _(tapemeasure) \
  _(phonograph) \
  _(crystal) \
  _(glove) \
  _(marionette) \
  _(seamonster) \
  _(cuppa1) \
  _(cuppa2) \
  _(cuppa3) \
  _(cuppatutti) \
  _(wishing_well) \
  _(buried_bridge) \
  _(secrets_book)

/* NPC activities are hard-coded. Select one from this list.
 */
#define NS_activity_dialogue 1 /* (u16)strix ; strings:dialogue. Simple box of constant text. */
#define NS_activity_carpenter 2
#define NS_activity_brewer 3
#define NS_activity_bloodbank 4 /* (u16)price_per_heart */
#define NS_activity_fishwife 5
#define NS_activity_tolltroll 6 /* (u16:itemid)appearance ; The three-part main quest. */
#define NS_activity_wargate 7 /* (u16)0 ; The guards outside the north tent preventing you from leaving until the war is over. */
#define NS_activity_knitter 8
#define NS_activity_magneticnorth 9
#define NS_activity_thingwalla 10
#define NS_activity_king 11
#define NS_activity_fishprocessor 12
#define NS_activity_jaildoor 13
#define NS_activity_kidnap 14
#define NS_activity_escape 15
#define NS_activity_cryptmsg 16 /* (u16)which: 1,2,3,4,5,6,7: Bone Room, Leaf Room, 5x Skull Lake */
#define NS_activity_linguist 17
#define NS_activity_logproblem1 18
#define NS_activity_logproblem2 19
#define NS_activity_board_of_elections 20
#define NS_activity_cheat_store 21 /* (u16)which: 1,2,3 */
#define NS_activity_cheat_giveaway 22
#define NS_activity_capnred 23
#define NS_activity_capnblue 24
#define NS_activity_poet 25
#define NS_activity_enter_labyrinth 26
#define NS_activity_tree 27 /* (u16)fld */
#define NS_activity_override_outerworld_song 28
#define NS_activity_unoverride_outerworld_song 29
#define NS_activity_castleshop 30
#define NS_activity_templeshop 31
#define NS_activity_generic_tolltroll 32 /* (price<<12)|fld */
#define NS_activity_phonograph 33
#define NS_activity_crystal 34
#define NS_activity_busstop 35 /* (u16)busstop */
#define NS_activity_inconvenience 36
#define NS_activity_invcritic 37
#define NS_activity_tundra_secret_entrance 38
#define NS_activity_goblin_secret_entrance 39
#define NS_activity_main_quest_wrap_up 40
#define NS_activity_statuemaze_clue 41 /* (u16:msgid)0..3 */
#define NS_activity_bridget 42 /* (u16:fld)bridgeNstart */
#define NS_activity_brewer_single 43 /* (u16:exorbitance)0 */
#define NS_activity_potion_book 44
#define NS_activity_cheatstories 45
#define NS_activity_cartographer 46
#define NS_activity_exit_cave 47
#define NS_activity_moonsong 48 /* (u16:raceid)0 */
#define NS_activity_pauserace 49 /* (u16:playerc)0 */
#define NS_activity_endrace 50 /* Calling race_end() triggers this. 0x0001=dot wins, 0x0002=moon wins, 0x0004=new high score, 0x0008=first time */
#define NS_activity_fish_book 51
#define NS_activity_hearts_book 52
#define NS_activity_gold_book 53
#define NS_activity_crocodile 54
#define NS_activity_medomat 55
#define NS_activity_zoo_replay 56
#define NS_activity_reset_puzzle 57
#define NS_activity_forest_secret_entrance 58
#define NS_activity_surveyor_entry 59 /* (u16:fld16)surveyor_N */
#define NS_activity_wishing_well 60
#define NS_activity_wishing_sewer 61
#define NS_activity_battle 62 /* (u16:battle)0 */
#define NS_activity_iceshop 63
#define NS_activity_escape_labyrinth 64
#define NS_activity_purse1 65
#define NS_activity_grandpa 66
#define NS_activity_grandkid 67
#define NS_activity_guildguard 68
#define NS_activity_poker 69
#define NS_activity_blackjack 70
#define NS_activity_battle_bet 71 /* Arcade console in the casino. */
#define NS_activity_mr_mrs_rabbit 72
#define NS_activity_summon_eight 73
#define NS_activity_princess_home 74
#define NS_activity_ignis 75
#define NS_activity_walk 76 /* (u16:fldid)required */
#define NS_activity_goody 77

#define NS_sprtype_dummy             0 /* (u32)0 */
#define NS_sprtype_hero              1 /* (u32)0 */
#define NS_sprtype_monster           2 /* (u32)0 */
#define NS_sprtype_treasure          3 /* (u8:itemid)0 (u8:quantity)0 (u16:fld)0 */
#define NS_sprtype_stick             4 /* (u32)0 */
#define NS_sprtype_npc               5 /* (u16:activity)0 (u16:activity_arg)0 */
#define NS_sprtype_jigpiece          6 /* (u32)0 */
#define NS_sprtype_candy             7 /* (u32)0 */
#define NS_sprtype_firepot           8 /* (u8:radius_m)3 (u24)0 */
#define NS_sprtype_rootdevil         9 /* (u16:fld)root0 (u16)0 */
#define NS_sprtype_bonfire          10 /* (u32)0 */
#define NS_sprtype_tolltroll        11 /* (u16:cost)0 (u16:fld)0 ; Zeroes for the three-part fetch quest */
#define NS_sprtype_toast            12 /* (u32)0 */
#define NS_sprtype_princess         13 /* (u8)seq (u16:fldid)0 (u8)0 ; seq is (0,1,2)=(any,jail,frontdoor). (fldid) only for post-rescue walks. */
#define NS_sprtype_setfld           14 /* (u16:fld) (u16)0 */
#define NS_sprtype_ornament2x2      15 /* (u32)0 */
#define NS_sprtype_tvnews           16 /* (u32)0 */
#define NS_sprtype_guild            17 /* (u32)0 */
#define NS_sprtype_escalator        18 /* (u8)h (u24)0 */
#define NS_sprtype_statue           19 /* (u32)0 */
#define NS_sprtype_statuemaze       20 /* (u32)0 */
#define NS_sprtype_bomb             21 /* (u32)0 */
#define NS_sprtype_marionette       22 /* (u32)0 */
#define NS_sprtype_pushable         23 /* (u16:fld)0 (u16)0 ; Spawn fails if (fld) set. */
#define NS_sprtype_bus              24 /* (u32)0 */
#define NS_sprtype_ticker           25 /* (u16:fld)0 (u16)0 */
#define NS_sprtype_zookeeper        26 /* (u16:fld)0 (u16)0 */
#define NS_sprtype_mnneon           27 /* (u32)0 */
#define NS_sprtype_racer            28 /* (u8:human)0 (u8:face)monster (u8)dir (u8)0 */
#define NS_sprtype_icedragon        29 /* (u8:seq)0 (u24)0 */
#define NS_sprtype_icedragon_inter  30 /* (u32)0 */
#define NS_sprtype_soulballs        31 /* (u8)ballc (u24)0 */
#define NS_sprtype_minesweeper      32 /* (u16:fld)0 (u16)0 ; Place at top-left corner. Not a real sprite; just serves to control the minigame. */
#define NS_sprtype_tenkey           33 /* (u16:fld16)0 (u16)0 */
#define NS_sprtype_wishing_well     45 /* (u32)0 */
#define NS_sprtype_motion_economist 46 /* (u16:fld)0 (u16:threshold)13 */
#define NS_sprtype_sokoban          47 /* (u8:width)1 (u8:height)1 (u16:fld)sokoban0 */
#define NS_sprtype_treadlepass      48 /* (u16:fld)0 (u16:treadlec)6 */
#define NS_sprtype_flamethrower     49 /* (u16:fld)0 (u8:offvalue_or_period_phase)0 (u8:length_and_orientation)0 ; low 2: 0..3=left,right,up,down. high 4: length-1 */
#define NS_sprtype_trickfloor       50 /* (u32)0 */
#define NS_sprtype_seasonblocks     51 /* (u8:role)1 (u24)0 ; 1=hint 2=puzzle */
#define NS_sprtype_sphinx           52 /* (u32)0 */
#define NS_sprtype_casneon          53 /* (u32)0 */
#define NS_sprtype_ornament         54 /* (u32)0 */
#define NS_sprtype_figureeight      55 /* (u8:orient_hv)01 (u24)0 */
#define NS_sprtype_eightspawn       56 /* (u32)0 */
#define NS_sprtype_flagindicator    57 /* (u16:fld)0 (u8:delta)1 (u8)0 */
#define NS_sprtype_numfloor         58 /* (u32)0 ; Coordinates with all numfloor_ref on the same map. */
#define NS_sprtype_numfloor_ref     59 /* (u16:fld16)password (u16:fld)fldid ; Must exist for the puzzle to work, we're the only thing associating the two fields. */
#define NS_sprtype_rhinoceros       60 /* (u32)0 */
#define NS_sprtype_landmine         61 /* (u16:fld)0 (u16)0 */
#define NS_sprtype_letfloor         62 /* (u32)0 */
#define NS_sprtype_letfloor_ref     63 /* (u16)strix (u16:fld)fldid ; strings:item */
#define NS_sprtype_motionsensor     64 /* (u16:fld)0 (u16)0 ; fld goes on when tripped */
#define NS_sprtype_battlepass       65 /* (u32)0 ; Configured in the sprite resource; expected to be just one instance per resource. */
#define FOR_EACH_sprtype \
  _(dummy) \
  _(hero) \
  _(monster) \
  _(treasure) \
  _(stick) \
  _(npc) \
  _(jigpiece) \
  _(candy) \
  _(firepot) \
  _(rootdevil) \
  _(bonfire) \
  _(tolltroll) \
  _(toast) \
  _(princess) \
  _(setfld) \
  _(ornament2x2) \
  _(tvnews) \
  _(guild) \
  _(escalator) \
  _(statue) \
  _(statuemaze) \
  _(bomb) \
  _(marionette) \
  _(pushable) \
  _(bus) \
  _(ticker) \
  _(zookeeper) \
  _(mnneon) \
  _(racer) \
  _(icedragon) \
  _(icedragon_inter) \
  _(soulballs) \
  _(minesweeper) \
  _(tenkey) \
  _(wishing_well) \
  _(motion_economist) \
  _(sokoban) \
  _(treadlepass) \
  _(flamethrower) \
  _(trickfloor) \
  _(seasonblocks) \
  _(sphinx) \
  _(casneon) \
  _(ornament) \
  _(figureeight) \
  _(eightspawn) \
  _(flagindicator) \
  _(numfloor) \
  _(numfloor_ref) \
  _(rhinoceros) \
  _(landmine) \
  _(letfloor) \
  _(letfloor_ref) \
  _(motionsensor) \
  _(battlepass)
  
#define NS_battle_fishing 1
#define NS_battle_chopping 2
#define NS_battle_exterminating 3
#define NS_battle_boomerang 4
#define NS_battle_strangling 5
#define NS_battle_greenfish 6
#define NS_battle_bluefish 7
#define NS_battle_redfish 8
#define NS_battle_placeholder 9 /* Do not use in production! */
#define NS_battle_throwing 10
#define NS_battle_stealing 11
#define NS_battle_regex 12
#define NS_battle_racketeering 13
#define NS_battle_laziness 14
#define NS_battle_hiring 15
#define NS_battle_gobbling 16
#define NS_battle_erudition 17
#define NS_battle_crying 18
#define NS_battle_cobbling 19
#define NS_battle_apples 20
#define NS_battle_election 21
#define NS_battle_watching 22
#define NS_battle_flapjack 23
#define NS_battle_topping 24
#define NS_battle_stacking 25
#define NS_battle_shaking 26
#define NS_battle_cakecarrying 27
#define NS_battle_traffic 28
#define NS_battle_cheesecutting 29
#define NS_battle_latin 30
#define NS_battle_rescuing 31
#define NS_battle_rebounding 32
#define NS_battle_fencing 33
#define NS_battle_jeter 34
#define NS_battle_homerunderby 35
#define NS_battle_surgery 36
#define NS_battle_cpr 37
#define NS_battle_stenography 38
#define NS_battle_sorting 39
#define NS_battle_slapping 40
#define NS_battle_shuffling 41
#define NS_battle_cheating 42
#define NS_battle_plumbing 43
#define NS_battle_building 44
#define NS_battle_sawing 45
#define NS_battle_lawnmowing 46
#define NS_battle_telekinesis 47
#define NS_battle_smashing 48
#define NS_battle_pushing 49
#define NS_battle_petrifying 50
#define NS_battle_mindcontrol 51
#define NS_battle_golf 52
#define NS_battle_counting 53
#define NS_battle_chess 54
#define NS_battle_collecting 55
#define NS_battle_armwrestling 56
#define NS_battle_seamonster 57
#define NS_battle_shovelthrowing 58
#define NS_battle_skijump 59
#define NS_battle_curling 60
#define NS_battle_figureskating 61
#define NS_battle_bobsleigh 62
#define NS_battle_snowboard 63
#define NS_battle_hockey 64
#define NS_battle_medomat 65
#define NS_battle_morsecode 66
#define NS_battle_calligraphy 67
#define NS_battle_wrecking 68
#define NS_battle_weaving 69
#define NS_battle_tictactoe 70
#define NS_battle_fire 71
#define NS_battle_fission 72
#define NS_battle_flapping 73
#define NS_battle_frogeating 74
#define NS_battle_distancing 75
#define NS_battle_tempting 76
#define NS_battle_floechart 77
#define NS_battle_sonar 78
#define NS_battle_steering 79
#define NS_battle_sparing 80
#define NS_battle_snaring 81
#define NS_battle_skiing 82
#define NS_battle_mixing 83
#define NS_battle_stirring 84
#define NS_battle_cartography 85
#define NS_battle_jousting 86
#define NS_battle_scubatuba 87
#define NS_battle_math 88
#define NS_battle_cutting 89
#define NS_battle_breaching 90
#define NS_battle_cinematography 91
#define NS_battle_flying 92
#define NS_battle_ratrace 93
#define NS_battle_wrapping 94
#define NS_battle_flipping 95
#define NS_battle_dodging 96
#define NS_battle_ceilingtouching 97
#define NS_battle_balancing 98
#define NS_battle_bodyslam 99
#define NS_battle_pouring 100
#define NS_battle_oateating 101
#define NS_battle_remembering 102
#define NS_battle_whining 103
#define NS_battle_wining 104
#define NS_battle_chanting 105
#define NS_battle_poker 106
#define NS_battle_blackjack 107
#define NS_battle_robohorse 108
#define NS_battle_popping 109
#define NS_battle_hopscotch 110
#define NS_battle_jumprope 111
#define NS_battle_karatechop 112
#define NS_battle_climbing 113
#define NS_battle_swearing 114
#define NS_battle_crossing 115
#define NS_battle_parachute 116
#define NS_battle_pianothrowing 117
#define NS_battle_bouncing 118
#define NS_battle_rollerskates 119
#define NS_battle_pairing 120
#define NS_battle_fanning 121
#define NS_battle_surrounding 122
#define NS_battle_burrowing 123
#define NS_battle_drawing 124
#define NS_battle_sharing 125
#define NS_battle_licking 126
#define NS_battle_pilfering 127
#define NS_battle_skipping 128
#define NS_battle_scaring 129
#define NS_battle_photography 130
#define NS_battle_jewelry 131
#define NS_battle_juggling 132
#define NS_battle_harvesting 133
#define NS_battle_hurdles 134
#define NS_battle_invading 135
#define NS_battle_shovelling 136
#define NS_battle_factoring 137
#define NS_battle_imitation 138
#define NS_battle_clambaking 139
#define NS_battle_conducting 140
#define NS_battle_cannonball 141
#define FOR_EACH_battle \
  _(fishing) \
  _(chopping) \
  _(exterminating) \
  _(boomerang) \
  _(strangling) \
  _(greenfish) \
  _(bluefish) \
  _(redfish) \
  _(placeholder) \
  _(throwing) \
  _(stealing) \
  _(regex) \
  _(racketeering) \
  _(laziness) \
  _(hiring) \
  _(gobbling) \
  _(erudition) \
  _(crying) \
  _(cobbling) \
  _(apples) \
  _(election) \
  _(watching) \
  _(flapjack) \
  _(topping) \
  _(stacking) \
  _(shaking) \
  _(cakecarrying) \
  _(traffic) \
  _(cheesecutting) \
  _(latin) \
  _(rescuing) \
  _(rebounding) \
  _(fencing) \
  _(jeter) \
  _(homerunderby) \
  _(surgery) \
  _(cpr) \
  _(stenography) \
  _(sorting) \
  _(slapping) \
  _(shuffling) \
  _(cheating) \
  _(plumbing) \
  _(building) \
  _(sawing) \
  _(lawnmowing) \
  _(telekinesis) \
  _(smashing) \
  _(pushing) \
  _(petrifying) \
  _(mindcontrol) \
  _(golf) \
  _(counting) \
  _(chess) \
  _(collecting) \
  _(armwrestling) \
  _(seamonster) \
  _(shovelthrowing) \
  _(skijump) \
  _(curling) \
  _(figureskating) \
  _(bobsleigh) \
  _(snowboard) \
  _(hockey) \
  _(medomat) \
  _(morsecode) \
  _(calligraphy) \
  _(wrecking) \
  _(weaving) \
  _(tictactoe) \
  _(fire) \
  _(fission) \
  _(flapping) \
  _(frogeating) \
  _(distancing) \
  _(tempting) \
  _(floechart) \
  _(sonar) \
  _(steering) \
  _(sparing) \
  _(snaring) \
  _(skiing) \
  _(mixing) \
  _(stirring) \
  _(cartography) \
  _(jousting) \
  _(scubatuba) \
  _(math) \
  _(cutting) \
  _(breaching) \
  _(cinematography) \
  _(flying) \
  _(ratrace) \
  _(wrapping) \
  _(flipping) \
  _(dodging) \
  _(ceilingtouching) \
  _(balancing) \
  _(bodyslam) \
  _(pouring) \
  _(oateating) \
  _(remembering) \
  _(whining) \
  _(wining) \
  _(chanting) \
  _(poker) \
  _(blackjack) \
  _(robohorse) \
  _(popping) \
  _(hopscotch) \
  _(jumprope) \
  _(karatechop) \
  _(climbing) \
  _(swearing) \
  _(crossing) \
  _(parachute) \
  _(pianothrowing) \
  _(bouncing) \
  _(rollerskates) \
  _(pairing) \
  _(fanning) \
  _(surrounding) \
  _(burrowing) \
  _(drawing) \
  _(sharing) \
  _(licking) \
  _(pilfering) \
  _(skipping) \
  _(scaring) \
  _(photography) \
  _(jewelry) \
  _(juggling) \
  _(harvesting) \
  _(hurdles) \
  _(invading) \
  _(shovelling) \
  _(factoring) \
  _(imitation) \
  _(clambaking) \
  _(conducting) \
  _(cannonball)

/* "fld" are single bits.
 */
#define NS_fld_zero 0 /* readonly ; generally treated as a default, not necessarily literal zero */
#define NS_fld_one 1 /* readonly */
#define NS_fld_alsozero 2 /* readonly ; value is always zero, but key is nonzero in case that matters */
#define NS_fld_root1 3 /* meadow */
#define NS_fld_root2 4 /* fractia */
#define NS_fld_root3 5 /* south jungle */
#define NS_fld_root4 6 /* temple */
#define NS_fld_root5 7 /* battlefield */
#define NS_fld_root6 8 /* goblins */
#define NS_fld_root7 9 /* desert */
#define NS_fld_hc1 10 /* heart container, at castleshop */
#define NS_fld_toll_stick_requested 11
#define NS_fld_toll_compass_requested 12
#define NS_fld_toll_candy_requested 13
#define NS_fld_toll_paid 14
#define NS_fld_mayor 15
#define NS_fld_war_over 16
#define NS_fld_had_stick 17 /* For suppressing "got a stick" */
#define NS_fld_barrelhat1 18
#define NS_fld_barrelhat2 19
#define NS_fld_barrelhat3 20
#define NS_fld_barrelhat4 21
#define NS_fld_barrelhat5 22
#define NS_fld_barrelhat6 23
#define NS_fld_barrelhat7 24
#define NS_fld_barrelhat8 25
#define NS_fld_barrelhat9 26
#define NS_fld_target_hc 27
#define NS_fld_target_rootdevil 28
#define NS_fld_target_sidequest 29
#define NS_fld_target_gold 30
#define NS_fld_rescued_princess 31
#define NS_fld_bt1 32
#define NS_fld_bt2 33
#define NS_fld_bt3 34
#define NS_fld_bt4 35
#define NS_fld_jailopen 36
#define NS_fld_jailkey 37
#define NS_fld_kidnapped 38
#define NS_fld_escaped 39
#define NS_fld_bonedoor 40
#define NS_fld_leafdoor 41
#define NS_fld_stardoor 42
#define NS_fld_no_encryption 43 /* Not for production. */
#define NS_fld_bought_alphabet 44
#define NS_fld_bought_translation 45
#define NS_fld_endorse_food 46
#define NS_fld_endorse_public 47
#define NS_fld_endorse_athlete 48
#define NS_fld_endorse_hospital 49
#define NS_fld_endorse_casino 50
#define NS_fld_endorse_labor 51
#define NS_fld_election_start 52 /* Set when the election quest begins, and stays on forever. At the end, `mayor` is also set. */
#define NS_fld_capnred_happy 53 /* Midway thru the war. */
#define NS_fld_tree1 54
#define NS_fld_tree2 55
#define NS_fld_tree3 56
#define NS_fld_tree4 57
#define NS_fld_tree5 58
#define NS_fld_tree6 59
#define NS_fld_tree7 60
#define NS_fld_tree8 61
#define NS_fld_tree9 62
#define NS_fld_tree10 63
#define NS_fld_tree11 64
#define NS_fld_tree12 65
#define NS_fld_tree13 66
#define NS_fld_tree14 67
#define NS_fld_tree15 68
#define NS_fld_tree16 69
#define NS_fld_story1 70
#define NS_fld_story2 71
#define NS_fld_story3 72
#define NS_fld_story4 73
#define NS_fld_story5 74
#define NS_fld_story6 75
#define NS_fld_story7 76
#define NS_fld_story8 77
#define NS_fld_story9 78
#define NS_fld_story10 79
#define NS_fld_story11 80
#define NS_fld_story12 81
#define NS_fld_story13 82
#define NS_fld_story14 83
#define NS_fld_story15 84
#define NS_fld_story16 85
#define NS_fld_forest_toll 86
#define NS_fld_hc2 87 /* Heart container in temple pool. */
#define NS_fld_hc3 88 /* Inventory critic. */
#define NS_fld_hc4 89 /* Buried in south jungle. */
#define NS_fld_hc5 90 /* Temple, behind Invincibull. */
#define NS_fld_jig_desert_fish 91 /* One jigpiece in the desert pond where you have to fish for it. */
#define NS_fld_jigpiece_eyeball_lake 92
#define NS_fld_caught_seamonster 93
#define NS_fld_tundra_secret_entrance 94
#define NS_fld_goblin_secret_entrance 95
#define NS_fld_bt5 96 /* Jigpiece in caves by the shovel. */
#define NS_fld_minimalist 97 /* True if we had no other stats when the last Root Devil got strangled. */
#define NS_fld_jungle_underdoor 98
#define NS_fld_mountains_underdoor 99
#define NS_fld_tundra_underdoor 100
#define NS_fld_zoo1_0 101 /* Forest zoo... */
#define NS_fld_zoo1_1 102
#define NS_fld_zoo1_2 103
#define NS_fld_zoo1_3 104
#define NS_fld_bridge1start 105 /* (forest-botire) bridgeNstart are set the first time you talk to Bridget, and she sets the relevant fld16 */
#define NS_fld_bridge2start 106 /* (forest-desert) Use the bridgeNstart flags to refer to it. */
#define NS_fld_bridge3start 107 /* forest-mountains */
#define NS_fld_bridge4start 108 /* fractia-mountains */
#define NS_fld_bridge5start 109 /* desert east-west */
#define NS_fld_bridge6start 110 /* botire-south jungle */
#define NS_fld_bridge7start 111 /* botire-north jungle */
#define NS_fld_bridge1done 112 /* bridgeNdone are set after the bridge is built. */
#define NS_fld_bridge2done 113
#define NS_fld_bridge3done 114
#define NS_fld_bridge4done 115
#define NS_fld_bridge5done 116
#define NS_fld_bridge6done 117
#define NS_fld_bridge7done 118
#define NS_fld_barrelhat_all 120
#define NS_fld_root_all 121
#define NS_fld_potion_book 122
#define NS_fld_maps_complete 123 /* Collected all the puzzle pieces. Doesn't mean they're all put together yet. */
#define NS_fld_broom_races_complete 124
#define NS_fld_carpenter_book 125
#define NS_fld_fish_book 126
#define NS_fld_hearts_book 127
#define NS_fld_gold_book 128
#define NS_fld_hc4door 129
#define NS_fld_bt6 130
#define NS_fld_bt7 131
#define NS_fld_bt8 132
#define NS_fld_bt9 133
#define NS_fld_bt10 134
#define NS_fld_bt11 135
#define NS_fld_bt12 136
#define NS_fld_bt13 137
#define NS_fld_bt14 138
#define NS_fld_bt15 139
#define NS_fld_princess_outside 140 /* Princess has escaped the cave; if not returned yet, she respawns at its entrance. */
#define NS_fld_minimalist_disqualify 141 /* Swing the stick, spend gold or fish, anything that disqualifies the minimalist prize. */
#define NS_fld_bt16 142 /* Jigpiece in labyrinth. */
#define NS_fld_started_crypto 143 /* Nonzero if we've shown some Old Goblish, ever. */
#define NS_fld_race1win 144 /* round_the_meadow */
#define NS_fld_race2win 145 /* downstairs_lake */
#define NS_fld_race3win 146 /* across_the_tundra */
#define NS_fld_race4win 147 /* seaside_circle */
#define NS_fld_race5win 148 /* desert_run */
#define NS_fld_race6win 149 /* undernorth */
#define NS_fld_moonsong_intro 150
#define NS_fld_minesweep1 151 /* Far north underground, east of the ladder. */
#define NS_fld_zoo2_0 152 /* east desert */
#define NS_fld_zoo2_1 153
#define NS_fld_zoo2_2 154
#define NS_fld_zoo2_3 155
#define NS_fld_zoo3_0 156 /* west desert */
#define NS_fld_zoo3_1 157
#define NS_fld_zoo3_2 158
#define NS_fld_zoo3_3 159
#define NS_fld_zoo4_0 160 /* south jungle */
#define NS_fld_zoo4_1 161
#define NS_fld_zoo4_2 162
#define NS_fld_zoo4_3 163
#define NS_fld_zoo5_0 164 /* jungle */
#define NS_fld_zoo5_1 165
#define NS_fld_zoo5_2 166
#define NS_fld_zoo5_3 167
#define NS_fld_zoo6_0 168 /* mountains */
#define NS_fld_zoo6_1 169
#define NS_fld_zoo6_2 170
#define NS_fld_zoo6_3 171
#define NS_fld_zoo7_0 172 /* west tundra (magnetic north) */
#define NS_fld_zoo7_1 173
#define NS_fld_zoo7_2 174
#define NS_fld_zoo7_3 175
#define NS_fld_zoo8_0 176 /* east tundra */
#define NS_fld_zoo8_1 177
#define NS_fld_zoo8_2 178
#define NS_fld_zoo8_3 179
#define NS_fld_zoo9_0 180 /* under fractia */
#define NS_fld_zoo9_1 181
#define NS_fld_zoo9_2 182
#define NS_fld_zoo9_3 183
#define NS_fld_zoo10_0 184 /* under north */
#define NS_fld_zoo10_1 185
#define NS_fld_zoo10_2 186
#define NS_fld_zoo10_3 187
#define NS_fld_zoo11_0 188 /* under west */
#define NS_fld_zoo11_1 189
#define NS_fld_zoo11_2 190
#define NS_fld_zoo11_3 191
#define NS_fld_zoo12_0 192 /* under botire */
#define NS_fld_zoo12_1 193
#define NS_fld_zoo12_2 194
#define NS_fld_zoo12_3 195
#define NS_fld_zoo13_0 196 /* under home */
#define NS_fld_zoo13_1 197
#define NS_fld_zoo13_2 198
#define NS_fld_zoo13_3 199
#define NS_fld_zoo14_0 200 /* under horizon */
#define NS_fld_zoo14_1 201
#define NS_fld_zoo14_2 202
#define NS_fld_zoo14_3 203
#define NS_fld_zoo15_0 204 /* under east */
#define NS_fld_zoo15_1 205
#define NS_fld_zoo15_2 206
#define NS_fld_zoo15_3 207
#define NS_fld_zoo16_0 208 /* under southwest */
#define NS_fld_zoo16_1 209
#define NS_fld_zoo16_2 210
#define NS_fld_zoo16_3 211
#define NS_fld_zoo17_0 212 /* under southeast (cheapside) */
#define NS_fld_zoo17_1 213
#define NS_fld_zoo17_2 214
#define NS_fld_zoo17_3 215
#define NS_fld_minesweep2 216 /* unused */
#define NS_fld_jigpiece_underlake 217
#define NS_fld_jigpiece_ne 218
#define NS_fld_burn1 219 /* unused */
#define NS_fld_burn2 220 /* unused */
#define NS_fld_burn3 221 /* unused */
#define NS_fld_burn4 222 /* unused */
#define NS_fld_burn5 223 /* unused */
#define NS_fld_burn6 224 /* unused */
#define NS_fld_forest_secret_entrance 225
#define NS_fld_surveyor_complete 226
#define NS_fld_motion_economist 227 /* unused */
#define NS_fld_sokoban1 228
#define NS_fld_dots_underdoor 229
#define NS_fld_dud1 230
#define NS_fld_dud2 231
#define NS_fld_dud3 232
#define NS_fld_dud4 233
#define NS_fld_dud5 234
#define NS_fld_dud6 235
#define NS_fld_icedoor1 236
#define NS_fld_escaped_labyrinth 237
#define NS_fld_seasonblocks 238 /* Season blocks puzzle in the temple, completed. */
#define NS_fld_sphinx 239
#define NS_fld_purse1 240 /* Temple. */
#define NS_fld_purse2 241 /* Fractia, grandpa's puzzle. */
#define NS_fld_wishing_well_passage 242
#define NS_fld_all_inventory 243 /* Sets when you get the last item. */
#define NS_fld_icepalace_flamethrow1 244
#define NS_fld_icepalace_flamethrow2 245
#define NS_fld_walk1 246 /* fishwife */
#define NS_fld_walk2 247 /* city hall */
#define NS_fld_walk3 248 /* magnetic north */
#define NS_fld_walk4 249 /* inconvenience store */
#define NS_fld_walk5 250 /* crocodile god */
#define NS_fld_numfloor1 251 /* north leg of ice palace; door state */
#define NS_fld_numfloor2 252 /* northeast leg of ice palace; door state */
#define NS_fld_numfloor3 253 /* southeast leg of ice palace; door state */
#define NS_fld_mine_zoo_door 254
#define NS_fld_landmine1  255
#define NS_fld_landmine2  256
#define NS_fld_landmine3  257
#define NS_fld_landmine4  258
#define NS_fld_landmine5  259
#define NS_fld_landmine6  260
#define NS_fld_landmine7  261
#define NS_fld_landmine8  262
#define NS_fld_landmine9  263
#define NS_fld_landmine10 264
#define NS_fld_landmine11 265
#define NS_fld_landmine12 266
#define NS_fld_landmine13 267
#define NS_fld_landmine14 268
#define NS_fld_landmine15 269
#define NS_fld_landmine16 270
#define NS_fld_landmine17 271
#define NS_fld_landmine18 272
#define NS_fld_landmine19 273
#define NS_fld_landmine20 274
#define NS_fld_landmine21 275
#define NS_fld_landmine22 276
#define NS_fld_landmine23 277
#define NS_fld_landmine24 278
#define NS_fld_landmine25 279
#define NS_fld_landmine26 280
#define NS_fld_landmine27 281
#define NS_fld_landmine28 282
#define NS_fld_landmine29 283
#define NS_fld_landmine30 284
#define NS_fld_landmine31 285
#define NS_fld_landmine32 286
#define NS_fld_landmine33 287
#define NS_fld_landmine34 288
#define NS_fld_landmine35 289
#define NS_fld_landmine36 290
#define NS_fld_landmine37 291
#define NS_fld_landmine38 292
#define NS_fld_landmine39 293
#define NS_fld_letfloor1 294
#define NS_fld_letfloor2 295
#define NS_fld_bt17 296 /* fractia password house (not actually buried) */
#define NS_fld_bt18 297 /* fractia password house (not actually buried) */
#define NS_fld_icepalace_visited 298
#define NS_fld_princess_in_well 299
#define NS_fld_princess_vengeful 300 /* Set when she enters the well; stays on until avenged. */
#define NS_fld_minefield_sign_1 301
#define NS_fld_minefield_sign_2 302
#define NS_fld_cave_flame_1 303 /* North edge of Cheapside, underground. */
#define NS_fld_semotionsensor 304
#define NS_fld_secrets_book 305
#define NS_fld_temple_worthy 306
#define NS_fld_postguild_food 307
#define NS_fld_postguild_public 308
#define NS_fld_postguild_athlete 309
#define NS_fld_postguild_hospital 310
#define NS_fld_postguild_casino 311
#define NS_fld_postguild_labor 312
#define NS_fld_princess_battle1 313
#define NS_fld_princess_battle2 314
#define NS_fld_princess_battle3 315
#define NS_fld_invincibull 316
#define NS_fld_purse3 317 /* Knitter */
#define NS_fld_zoo1_4 318
#define NS_fld_zoo1_5 319
#define NS_fld_zoo6_4 320
#define NS_fld_zoo7_4 321
#define NS_fld_goblin_treasure 323
#define NS_fld_goblin_treasure_ack 324
#define NS_fld_bt19 325
#define NS_fld_bt20 326
#define NS_fld_bt21 327
#define NS_fld_bt22 328
#define NS_fld_bt23 329
#define NS_fld_bt24 330
#define NS_fld_bt25 331
#define NS_fld_bt26 332
#define NS_fld_bt27 333
#define NS_fld_bt28 334
#define NS_fld_bt29 335
#define NS_fld_bt30 336
#define NS_fld_bt31 337
#define NS_fld_bt32 338
#define NS_fld_guard_farmer 339
#define NS_fld_guard_duchess 340
#define NS_fld_guard_picker 341
#define NS_fld_guard_conductor 342
#define NS_fld_guard_geographer 343

/* "fld16" are 16 unsigned bits each.
 */
#define NS_fld16_zero 0 /* readonly */
#define NS_fld16_hp 1
#define NS_fld16_hpmax 2
#define NS_fld16_gold 3
#define NS_fld16_goldmax 4
#define NS_fld16_greenfish 5
#define NS_fld16_bluefish 6
#define NS_fld16_redfish 7
#define NS_fld16_compassoption 8
#define NS_fld16_cryptmsg_seed 9
#define NS_fld16_labyrinth_seed 10
#define NS_fld16_phonograph 11 /* Zero for default, or explicit song rid for outerworld. */
#define NS_fld16_statuemaze_seed 12
#define NS_fld16_bridge1q 13 /* Quantity outstanding. Only relevant if bridgeNstart and not bridgeNdone. */
#define NS_fld16_bridge2q 14
#define NS_fld16_bridge3q 15
#define NS_fld16_bridge4q 16
#define NS_fld16_bridge5q 17
#define NS_fld16_bridge6q 18
#define NS_fld16_bridge7q 19
#define NS_fld16_carto1 20 /* mapid; secret revealed by the cartographer. */
#define NS_fld16_carto2 21
#define NS_fld16_carto3 22
#define NS_fld16_race1time 23 /* 8ms ; round_the_meadow */
#define NS_fld16_race2time 24 /* 8ms ; downstairs_lake */
#define NS_fld16_race3time 25 /* 8ms ; across_the_tundra */
#define NS_fld16_race4time 26 /* 8ms ; seaside_circle */
#define NS_fld16_race5time 27 /* 8ms ; desert_run */
#define NS_fld16_race6time 28 /* 8ms ; undernorth */
#define NS_fld16_goodluck 29
#define NS_fld16_iceseq 30 /* 0..6, how many times we've beaten the Ice Dragon. */
#define NS_fld16_surveyor_a 31 /* Position of point A ((x<<8)|y). (not the distance!) */
#define NS_fld16_surveyor_b 32
#define NS_fld16_surveyor_c 33
#define NS_fld16_surveyor_a_guess 34 /* Distance guessed. */
#define NS_fld16_surveyor_b_guess 35
#define NS_fld16_surveyor_c_guess 36
#define NS_fld16_wishing_well 37 /* zero, itemid, or a constant: 1001=Princess */
#define NS_fld16_seasonblocks_seed 38
#define NS_fld16_numfloor1 39 /* north leg of ice palace, password */
#define NS_fld16_numfloor2 40 /* northeast leg of ice palace, password */
#define NS_fld16_numfloor3 41 /* southeast leg of ice palace, password */

/* "clock" are floating-point seconds, and persist as integer ms.
 */
#define NS_clock_playtime 0
#define NS_clock_pausetime 1
#define NS_clock_battletime 2
#define NS_clock_mainclear 3 /* Timestamp when you strangle the last Root Devil. */
#define NS_clock_fullclear 4 /* Timestamp when you reach 100% completion. */

/* Signal ID for using store listeners as generic broadcasters.
 */
#define NS_signal_reset_puzzle 1 /* fldid */
  
#endif
