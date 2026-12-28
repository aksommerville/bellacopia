# How big is Bellacopia compared to my other games?

By any reasonable standard, it's the largest game I've ever written.
It amuses me to quantify this.

Stats for bellacopia are from 85e4bca8c066dd1924a8dce76b12e0c88d5c6dd1, 29 November 2026. Still very incomplete.
Currently the largest by 4/8 criteria.

Would be cool to compare to others' games too, especially broadly-familiar ones like Zelda.

## Distributable size

SUMMARY: Hopefully will not be first. I expect 3 MB or so in the end.
If it's over 3376623, it will be larger than all previous Egg games combined (thru younap).

Using the same standard as my [journal](https://github.com/aksommerville/journal/games/README.md) repo, ie the ROM size for Bellacopia.

- 4816896 Sitter 2009. Bloated due to storing graphics in individual files, PCM sound effects, and unwise formats for song and map.
- 3527456 Bandit. Bloated due to uncompressed graphics, and surely lots of other poor design choices.
- 2920711 Master Zen. ''
- 2448768 Campaign Trail of the Mummy. Lots of high-resolution graphics. Not super wasteful tho.
- 2317849 <<< Bellacopia Maleficia.
- 1767825 Just Below the Surface, Deluxe CD-ROM Edition.
- 1494423 Secret of the Octopotamus. Pygame, so the bloated source is part of the distro.
- 1243282 Full Moon.
- 1189146 Sitter 3. Pygame.
- 1163062 Plunder Squad.
-  854630 Spelling Bee. Next largest Egg game (and also a conspicuous outlier!).

## Source line count

Bear in mind that Bellacopia is an Egg game, so its source doesn't include drivers or much tooling.
Source for everything before Secret of the Octopotamus has been lost. I doubt there's anything above 10k from those days.

- 116248 <<< Bellacopia Maleficia.
-  96226 Plunder Squad. Includes drivers and tooling.
-  87747 Full Moon. Includes drivers and tooling.
-  22247 Campaign Trail of the Mummy.
-  21584 Sitter 2009.
-  20009 Ivan Denisovich. No idea why this ended up so big.
-  11721 Dead Weight. (skipped a few here; Dead Weight was the largest Egg game before Bellacopia).

All Egg games thru Kidnapped are 100977 lines; Bellacopia is already larger than that.

## Graphics size

Way largest of recent games.
But Master Zen is a million pixels bigger, and I doubt we'll surpass it. It has lots of full-screen splashes for dialogue and cutscenes.

Combined pixel count of all images shipped with the game.
`egglist list -fsize DIRECTORY` if they're stored loose.
For Zen and Bandit, these counts are after `unmac applymasks`.

- 6943242 Master Zen.
- 5926764 <<< Bellacopia Maleficia.
- 5299714 Bandit.
- 2412544 Campaign Trail of the Mummy.
- 1787678 Spelling Bee.
- 1594368 Full Moon.
- 1407119 Season of Penance.
- 1037824 Sitter 2009.
-  311296 Plunder Squad.

## Music duration

SUMMARY: Unlikely to be first but second seems likely. I'm going to revisit the music, and aim for 2 minutes per song. So expect about 30 min total.

Bandit, Sitter 2009, and Plunder Squad all have substantial music, but all in tricky formats.

- 1:03:27 (19) Master Zen. Expect this record to stand for all time!
- 0:17:40 (14) Full Moon.
- 0:13:02 (23) <<< Bellacopia Maleficia. Includes a few dummy songs but I don't think that matters much.
- 0:10:40 (14) Spelling Bee.

## World size in screenfuls

SUMMARY: Already first, by far. Whether you measure by screens or cells, it's way ahead.

- 356 (85440m) <<< Bellacopia Maleficia (map count).
- 240 (57600m) Campaign Trail of the Mummy. Doesn't have a fixed screensize, count is based on a made-up 20x12m screen.
- 205          Plunder Squad (blueprint count).
- 184 (16744m) Zen. Tiny 13x7 screens.
- 150 (36000m) Full Moon.
- 150 (17550m) Bandit.
-  96  (4096m) All Fifty Two (inflated by extra-tiny screen).
-  78 (20885m) Sitter 2009. Assuming a 266-meter screen, because that's the most common map size.
-  50 (11208m) Spelling Bee.

## Minimum play time, story mode

SUMMARY: Will probably not be first, since we are keeping story mode deliberately lean. My time here would never happen to a first-time player.

How fast can I reach the end credits?
Bandit and Zen are unknown, and I can't reliably run either right now. They're both big.
My little games are almost always under 0:05, and often under one minute.
Plunder Squad doesn't count because it's configurable.
Campaign Trail of the Mummy doesn't count because it's on a timer.

Determining the optimal strategy for Bellacopia will be a fun puzzle. If you cheat and get the broom right away, under 8 minutes is possible.
Got the temple's purse upgrade in 12:00. Ouch, longer than I expected. And would still need to get 100 G and get back to Cheapside to buy it.
War, then Princess, got the Broom in 10:55.
Let's put a purse upgrade in Fractia that's easy to get with late inventory eg broom, but possible to get early if you work for it.
...ha ha yes! Added Grandpa's Puzzle. Now 10:01, and I'm sure that can be improved.

Not going to keep updating this or full clear time each month. Things are still pretty volatile, take the proper measure nearer release.

- 0:36:46 Sitter 2009. Cooperative mode, just me. After a few years away, and some mistakes were made.
- 0:22:29 Tag Team Adventure Quest. Playing solo, and it's been a while.
- 0:12:41 Spelling Bee. Takes some knowledge. A more naive path takes more like one hour.
- 0:14:31 <<< Bellacopia Maleficia.
- 0:02:19 Full Moon. Using some very non-obvious tricks. Most first-time players take a few hours.

## Minimum full clear time

SUMMARY: Already first, by a ridiculous margin, and will get bigger. Our full clear is a much more involved thing than any game I've made in the past.
Tho actually, I bet Bandit is way up there, it had a bunch of side quests.

For games that distinguish Full Clear from Any%.

- 2:02:43 <<< Bellacopia Maleficia.
- 0:21:23 Spelling Bee.
- 0:03:59 Full Moon. Kind of ridiculous.

## Development time

We will break the record on 13 Jan 2027.

Measure via git commits. Only count thru the release, don't count post-release repairs or currency.
Nothing older than CTM has reliable version control logs; they were all gitted after the fact if at all.
Bandit and Zen were both huge projects, probably in the neighborhood of 6 months.
The little games are typically one or two weeks.
`echo $(( ($(date +%s -d 2026-09-25) - $(date +%s -d 2026-01-01)) / 86400))`.

- 390 2004-09-15..2005-10-10 Bandit, per its README. (09-15 is a wild guess; it just says "September").
- 380 2017-09-15..2018-09-30 Plunder Squad. First commit says "begin version control". Unclear how much work had been done before that; can't be much.
- 346 2025-12-18..2026-11-29 <<< Bellacopia Maleficia.
- 265 2023-01-06..2023-09-29 Full Moon.
-  77 2024-10-07..2024-12-23 Spelling Bee.
-  53 2015-08-12..2015-10-04 Campaign Trail of the Mummy. Work had been done before version control.

