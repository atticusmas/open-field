# The Base Pack

**The base** (`base.pack`) is the shared pack that every other pack depends on. It lives in `user/pk` on the unit alongside other `.pack` files and provides the common API used by all packs, with no pack-specific logic: per-frame callbacks, SVG graphics, custom UI pages with key and knob input, disk folders and files, and dynamic text (levels 1–3, covered on this page), followed by canvas drawing and stacked pages (level 4), custom sequencers and note monitoring (level 5), audio insertion stages and working memory (level 6), values persisted inside stock tape and preset files (level 7), custom effects in the stock effect lists (level 8), custom synth engines in the stock engine list (level 9), and live modulated parameter values (level 10), each documented on its own page. Beyond level 10, newer features use dedicated capability marks rather than new levels: held pages and dirty-rectangle redraws (bases 33 and 36), effect and LFO layers (bases 35 and 37), dropping lifted tape clips into a custom synth engine's sample slot (base 39), expanded working memory backed by spare RAM (base 41), a custom drum engine (base 43), LFO layer waves, called once per audio block to modulate an effect's or an engine's parameters (base 47), and a note-on that starts the note at a pitch (base 51).

The base is a standard pack ([packs](packs.md)), built from `packs/base.json`. Two things make it special: **every unit running open-field requires it**, and its release string is shown on the boot screen. Without `base.pack`, no card-based pack runs and the boot screen displays `1.7.3 stock (4 need base)`.

| | |
| --- | --- |
| Name | `base` |
| Version | The released one is in [`builder/base-pack.json`](../builder/base-pack.json) |
| Release | In the same file; the boot screen shows it after `open-field`, for example `1.7.3 - open-field 0.33` |
| Level | 10 (exports `op1f_level_1` through `op1f_level_10`) |
| Interface number | 3 |
| On the start screen | Not listed by name; its release string is shown instead |
| Firmware patches | Counted and listed in [the change list](changes.md), "The base, `base.pack`" |

Because the base is a pack file, upgrading it only requires copying a new `base.pack` into `user/pk`—no firmware reinstall is needed. The **loader**, our small resident component inside the firmware image, only reads, relocates, links, and patches pack files. It hands pack descriptors to the base and knows nothing about the base API itself.

## The card

A pack that uses the base API includes a **card**: a descriptor struct in its binary declaring what it needs. The base reads each card and dispatches callbacks accordingly. The base never hardcodes pack names, and card-only packs never reference firmware addresses.

Cards are generated from the pack recipe by `tools/pack_build.py card` rather than written by hand. For example, here is the card entry in `examples/wink/recipe.json`:

```json
"card": { "level": 1, "frame": "wink_frame", "pick": null, "pictures": true }
```

| Field | Description |
| --- | --- |
| `level` | Highest base API level the pack requires: 1 to 10 (see below) |
| `frame` | Callback invoked every display frame, or `null` |
| `pictures` | `true` if the base should serve SVG pictures from the recipe's `pictures` list |
| `pick` | Callback that maps a requested SVG filename to one of the pack's pictures at runtime, or `null` |
| `input` | Level 2: callback offered every key and knob event, or `null` |
| `folders` | Level 3: list of 0 to 8 pack folders ([below](#level-3-folders-files-and-text)) |
| `asks` | Level 4+: up to 16 additional resource requests: sequencers and note hooks ([level 5](level-5.md)), audio stages, working memory, stock screen overrides, and settings ([level 6](level-6.md)), persisted parameters ([level 7](level-7.md)), custom effects ([level 8](level-8.md)), and synth engines ([level 9](level-9.md)) |

The generated card assembly file is listed in the recipe's `sources` (for example, `examples/wink/wink_card.s`). Regenerate it into a new file with:

```bash
python -I tools/pack_build.py card --recipe examples/wink/recipe.json --out <the file to write>
```

`tools/pack_build.py check` inspects and prints a pack's card. At boot, the loader locates each pack's card from the last word of its header and passes all active cards to the base in filename order.

### The levels, and their marks

| Level | Additions | Card size | Required capability mark |
| --- | --- | --- | --- |
| 1 | Per-frame callback, stock and custom SVG pictures, SVG node helpers, logging | 44 bytes | `op1f_level_1` |
| 2 | Custom UI page with key and knob input | 48 bytes | `op1f_level_2` |
| 3 | Disk folders, file I/O, and dynamic text on pages | 56 bytes | `op1f_level_3` |
| 4 | [Page enhancements](level-4.md): stacked pages, blank paintable canvas, 2D drawing primitives, aligned/measured text, file deletion, key state queries, event thread info, and the `asks` array | 64 bytes | `op1f_level_4` |
| 5 | [Custom sequencer](level-5.md) in the stock sequencer list, plus note monitoring | 64 bytes | `op1f_level_5` |
| 6 | [Audio stages](level-6.md), working memory, and named stock picture overrides; from base 31, overrides that [yield](level-6.md#giving-way-base-31) to other packs; from base 32, pack [settings](level-6.md#settings-base-32) in the system menu | 64 bytes | `op1f_level_6` |
| 7 | [Persisted values](level-7.md) stored in stock tape and sound files | 64 bytes | `op1f_level_7` |
| 8 | [Custom effects](level-8.md) in stock instrument and master effect lists, plus a shared effect registry usable by other packs | 64 bytes | `op1f_level_8` |
| 9 | [Custom synth engines](level-9.md) in the stock engine list, with bundled presets in the sound browser | 64 bytes | `op1f_level_9` |
| 10 | [Modulated parameter values](level-10.md) including LFO movement, for UI rendering | 64 bytes | `op1f_level_10` |

A **mark** (capability symbol) is a linker symbol that advertises a base capability. It is never called or read. The generated card source automatically imports the mark for its declared level. If the installed `base.pack` does not export that mark, the loader skips the pack, logs `nobody offers the name it needs, op1f_level_3`, and counts it as left out on the boot screen. If `base.pack` is missing altogether, card-based packs are skipped the same way.

Every base exports all marks up through its current level, so packs built for older levels continue to run unchanged. **Cards only grow by appending fields**: levels 1–4 append fields at the end of the struct, and from level 4 onward the card stays 64 bytes while new levels add new `asks` kinds. Level 10 adds neither fields nor `asks` kinds; its mark simply indicates the extra helper is available.

### After level 10: parts with a mark of their own

Starting with base 33, new capabilities are added without incrementing the level beyond 10. Each feature adds helpers, `asks` kinds, or flags behind existing ones along with its own capability mark. The card stays at level 10 and 64 bytes. On an older base, a pack importing that mark is skipped by the loader with a log message naming the missing symbol, just like a level mark.

| Base | Additions | Capability mark |
| --- | --- | --- |
| 33 | [Held pages](held-page.md): skips full SVG redraw on the next frame so the pack can repaint only changed areas | `op1f_hold_1` |
| 34 | Exposes unit logs in USB disk mode under `logs` ([methods](methods.md), "The log"); requires no opt-in from packs | none |
| 35 | [Layers](layers.md): registers a pack's effect or LFO as a row in the stock lists, riding on top of a stock effect or LFO that continues running underneath; also opens the effect list on the active custom effect's row | `op1f_layer_1` |
| 36 | [Partial redraws on held pages](held-page.md#redrawing-only-the-parts-that-changed-base-36): lets a pack specify dirty rectangles and which SVG subtrees to redraw within them | `op1f_parts_1` |
| 37 | [LFO layers on drum sounds](layers.md#an-lfo-layer) when opted in | none (`op1f_layer_start` handles drum slots) |
| 38 | Re-enables effects disabled for excessive CPU time once re-selected; releases embedded effect instances when no longer active ([level 8](level-8.md)); sets `canvas` to 0 while the base's own top page is open ([level 4](level-4.md)) | none |
| 39 | [Engine sample support](sample.md): lets a synth sound using a pack's engine receive a lifted tape clip as its sample (persisted across reboots), and allows reading any synth or drum sound's sample | `op1f_sample_1` |
| 40 | Prepares for loader N2 (higher pack count and memory pool): reads loader metadata from N2 and exports a 128-slot card list ([below](#base-40-and-the-next-loader)). Under N1, behaves like base 39 except that non-growing changes are allowed even when `user/pk` exceeds the file limit | none |
| 41 | [Expanded working memory](level-6.md#working-memory): allocates from spare RAM before falling back to the OS heap; raises limits to 32 MiB per allocation and 64 allocations total | `op1f_memory_2` (import only if these higher limits are required) |
| 42 | Serves up to 128 cards from N2's extended card list ([below](#base-40-and-the-next-loader)). Under N1, behaves like base 41 | none |
| 43 | [Custom drum engine](drum-engine.md): registers a pack's engine in the drum engine list riding the drum sampler; when selected, its page appears on T1 with first priority on keys and knobs, and the drum preset stores its name; from base 47 the base accepts up to 128 of them across all packs | `op1f_drum_engine_1` |
| 47 | [Effect working memory is released](level-8.md#working-memory) once no slot plays the effect, and allocated again later: browsing the stock lists no longer uses it up. The base can hold 224 blocks for pack effects and engines at once, where before it could allocate 16 per session (base 46: plus one per engine). Requires no opt-in from packs | none |
| 47 | [LFO layer waves](layers.md#an-lfo-layers-wave-base-47): a pack function called once per audio block for each slot riding the layer, which modulates the effect's four knob values and a pack engine's eight parameters for that block | `op1f_wave_1` |
| 47 | Up to 128 [drum engines](drum-engine.md#the-ask) across all packs, each with its own entry in the drum engine list; before, one pack held the single drum engine. Requires no opt-in from packs | none |
| 48 | An engine's [bundled presets](level-9.md#your-engines-own-sounds) follow the firmware's check that runs before a preset is added, when a pack has replaced that check: the base asks that check instead of capping the count at 500 (100 with classic content) minus 20, which remains the rule under the stock check. Requires no opt-in from packs | none |
| 49 | Up to 128 [pack effects](level-8.md#limits-in-one-place) in total, ids 15 to 142 in the stock effect lists (16 before, 15 to 30); boot log lines past the 16th effect are collapsed into one line; the base's memory holds 448 blocks for pack effects and engines (224 before). A preset keeps its effect by name. A pack that reads `op1f_rack_list` reads `count`, never a hard-coded number. No other change is required from packs | none |
| 51 | [`op1f_note_on_at`](level-5.md#four-more-helpers): a note-on that starts the note at a pitch offset, passed to the engine with the note so that it applies whichever voice the note gets | `op1f_note_at_1` |
| 55 | [Sound files](level-7.md#sound-files-base-55): `op1f_sound_save` writes a synth or drum slot's whole sound, its recording included, into a file of the pack's folder, and `op1f_sound_load` puts such a file back on a slot as the unit's sound list does, every slot following, not only the one on screen | `op1f_sounds_1` |
| 55 | [The tape view](#base-55-the-tape-view): one record of where each tape track is drawn on the tape screen and how tape time maps to columns, which a pack that moves the tracks says and a pack that draws on them reads | `op1f_tape_view_1` (imported weak) |
| 56 | [The tape gain](#base-56-the-tape-gain): any number of packs lower the tape's tracks at once, each with a function of its own called every audio block while the tape moves; the base multiplies their gains into tracks 1 to 4 and offers tracks 5 to 8's to a pack that adds tracks | `op1f_tape_gain_1` (imported weak) |
| 57 | [A hosted page anywhere](level-8.md): `op1f_rack_page_show` lets a host show a wagon's effect page over its own page in any mode (a tape pack's slots, a mixer's lanes), the knobs going to the effect and every other key to the host; for effects that declare wagons | `op1f_hosted_2` |
| 58 | [Sound sets and moved recordings](level-7.md#sound-sets-and-moved-recordings-base-58): `op1f_sound_set_save` writes a kind's eight sounds as one file shaped like the unit's slots file, `op1f_sound_give` moves a slot's recording into the pack's folder, `op1f_sound_set_load` loads a sound of such a set and, with `OP1F_SOUND_TAKE_FILE`, moves its recording onto the slot instead of copying it; names of the sound calls may hold one sub folder | `op1f_sounds_2` |
| 59 | [The default drum engine](drum-engine.md#the-default-drum-engine-base-59): a drum engine whose head says `OP1F_DRUM_ENGINE_DEFAULT` rides every drum sampler sound that names no engine, without writing into the sound; one holder, the first in load order | `op1f_drum_default_1` (optional: a base before 59 reads the flag as nothing) |

A pack with a card does not need to list `base` in its recipe's `works_with`—the level mark handles that dependency. The four packs in [open-field-packs](https://github.com/LaP0573/open-field-packs) (`8 tracks`, `fx train`, `lfo`, and `sidechain`) only list each other in `works_with` for symbols they exchange directly (`8 tracks` with `sidechain`, and `fx train` with `lfo`).

### Base 55: the tape view

Some packs draw the tape's tracks somewhere other than the stock tape screen does: taller lanes, a zoom in time, a second bank of tracks. Other packs draw something on a track: a marker, a note, a level. Without help, each pack of the second kind would have to know each pack of the first kind. The base holds one small record instead, an `Op1fTapeView`: where each tape track's band is on the screen now (`track[8]`, a top row and a height in rows each, 0 rows for a track not shown), and how tape time maps to columns (`head`, `left`, `right`, `frames256`). A pack that moves the tracks says so; a pack that draws on them reads it. Neither needs to know the other.

- **A pack that moves the tracks** calls `op1f_tape_view_say(card, parts, &view)` from its frame function, in every frame in which it draws the tracks its own way. `parts` is `OP1F_TAPE_VIEW_ROWS` (the base reads `track[]`), `OP1F_TAPE_VIEW_TIME` (it reads `head`, `left`, `right` and `frames256`) or both; the other part is left alone. `view.bytes` is 60 or more; a later, larger base still takes base 55's 60 bytes. It answers 0 when taken and not 0 when refused (no card, no view, `bytes` under 60, `parts` 0 or with unknown bits, or a part rule 8 refuses); a refused call changes nothing. When the pack stops drawing that way, it just stops calling.
- **A pack that draws on the tracks** calls `op1f_tape_view()` in each frame (or page paint) and places its marks by the record it answers. The pointer is never 0. Read the record in that frame; do not keep its contents for later frames. Read past the first 60 bytes only when `bytes` says the record is that long. The record is about the tape screen only: the reader still checks, as before, that the tape screen is showing and that no pack's page is over it.
- **Two helpers** do the sums by the record that holds in this frame, so that no pack needs a division (a pack links no runtime): `op1f_tape_view_column(frame, place, &column)` answers 1 and sets `column` to the column tape frame `frame` is drawn at, the tape being at frame `place`, rounded to the nearest, when it lies from `left` to `right - 1`; 0 when it lies outside (`column` is left alone) or for a `column` pointer of 0. `op1f_tape_view_at(column, place)` answers the tape frame drawn at `column`, 0 for a column before the tape's start. It rounds down while `op1f_tape_view_column` rounds to the nearest, so where a column covers fewer than two tape frames (`frames256` under 512) the column of the frame at column `c` may come back as `c - 1`.

The rules:

1. What is said holds for the frame it is said in (`Op1fFrame.frame`) and for the next one. After that the base answers with the stock layout for that part again.
2. The rows and the time scale are separate parts: one pack may say the rows and another the time scale. The latest saying of a part wins. Frame functions run in pack file-name order, so of two packs in one frame, the later file wins.
3. A reader whose frame function runs before the sayer's sees what was said in the previous frame (rule 1 keeps it valid), so a change of layout reaches it one frame late.
4. Use the two helpers for columns and tape frames. A pack that wants its own sums keeps them inside 32 bits this way: with `W = frames256 >> 8` and `F = frames256 & 255`, the frame at column `c` is `place + n * W + ((n * F) >> 8)` for `n = c - head`. Marks are drawn only from `left` to `right - 1`. The reader reads the tape's position itself, as before.
5. With nobody saying a part, the record holds the stock tape screen's layout: tracks 1 to 4 on the four stock bands (top rows 166, 173, 180 and 187, 5 rows each), tracks 5 to 8 with 0 rows; `head` 240, `left` 0, `right` 480, `frames256` 282,240 (1,102.5 tape frames per column, 40 columns per second at any tempo). `rows_said` and `time_said` are 0 then, and otherwise the frame the part was said in.
6. The record says where the bands are, not who paints last. A pack that paints the whole screen after another pack's marks still covers them.
7. The log stays short: one line for a card's first say of a part (the base remembers up to 16 cards a part, also across fall backs; a further card's say is taken without a line), and one line for a fall back to stock only when the part had been said in at least 60 frames in a row; after such a line, the part's next say gets its line again. A pack that says a part only now and then logs its first say and nothing after.
8. A say that would make a reader paint outside the 480 by 224 picture is refused, and nothing changes. Rows: a track with fewer than 0 rows, or with rows and a `top` under 0 or `top + rows` above 224. Time: `left` under 0, `right` above 480, `right` not above `left`, `frames256` under 256 or at 8,388,608 (2^23) and above, `head` under -4096 or above 4096.

A pack using the tape view still runs on an older base if it declares the names it uses as weak imports and checks the mark first; on an older base it uses its own numbers for the stock tape screen:

```cpp
extern "C" const char op1f_tape_view_1 OP1F_NAMED("op1f_tape_view_1") __attribute__((weak));
extern "C" const Op1fTapeView* op1f_tape_view(void) OP1F_NAMED("op1f_tape_view") __attribute__((weak));
extern "C" int op1f_tape_view_say(const Op1fCard* card, unsigned parts, const Op1fTapeView* view) OP1F_NAMED("op1f_tape_view_say") __attribute__((weak));
extern "C" int op1f_tape_view_column(unsigned frame, unsigned place, int* column) OP1F_NAMED("op1f_tape_view_column") __attribute__((weak));
extern "C" unsigned op1f_tape_view_at(int column, unsigned place) OP1F_NAMED("op1f_tape_view_at") __attribute__((weak));

if (&op1f_tape_view_1 != 0) { const Op1fTapeView* v = op1f_tape_view(); /* place marks by v */ }
else { /* the stock tape screen's own numbers */ }
```

### Base 56: the tape gain

Some packs change how loud the tape's tracks are heard: a sidechain duck, level marks along the tape, a tremolo. Each could patch the tape's playback on its own, but two packs cannot patch the same place of the firmware, so only one of them would run. The base holds that place once instead and hands it to any number of packs: each pack gives the base a function, the base calls every function once per audio block while the tape moves, and multiplies the gains they ask for into one gain per track. What is heard changes, and so does what the album records; what is recorded on the tape, lifted or dropped never changes.

- **Joining.** From its frame function, a pack calls `op1f_tape_gain_join(card, fn)` once. It answers 1 when `fn` is on the list (joined now, or already), and 0 when `card` or `fn` is 0 or the list is full (`OP1F_TAPE_GAIN_JOINS`, 8 functions). A second call with the same function changes nothing, so a pack may call it every frame until it answers 1. There is no leave: a pack with nothing to say leaves its gains full.
- **The function.** `fn(gains)` runs on the audio thread once per 64-frame block while the tape moves, before the tape's block is read. On a stopped tape no block is read and nothing is called. `gains[0]` to `gains[7]` are tape tracks 1 to 8 in Q1.31, each `0x7fffffff` (full, as recorded) on entry. The function writes the gain it wants for a track in this block, from 0 (silent) to `0x7fffffff`; a gain below 0 counts as 0, and a gain never raises a track. Every function gets the same eight words, set full again before each call; it keeps no pointer to them after it returns.
- **Audio-thread rules.** The same as a [level 6 stage](level-6.md#a-sound-stage): no logging, no floating point, no division except by powers of two, no 64-bit arithmetic, no calls to the base or the firmware, no waiting. Keep it to a few hundred cycles. Read your own variables as single words where another thread writes them, and write only `gains[0..7]`.
- **What the base does with them.** It multiplies the functions' gains, in the order they joined, into one gain per track. For tracks 1 to 4 it multiplies that into the tape's own gain of the track for this block, which also carries a held track key's solo, so the solo, these gains and anything else that lowers the tracks there multiply. The stock tape has no tracks 5 to 8: their gains are offered to a pack that adds tape tracks.
- **Reading the gains.** `op1f_tape_gain()` answers where the base keeps each of the eight tracks' gain of the last block that reached its place (the product: a track nobody lowers is full, and all eight are full until a function has joined). The base writes them only on a block, while the tape moves: once a function has joined, a stopped tape leaves the last block's gains there, so a pack that shows or applies them checks that the tape moves. The address never changes: ask once and keep the pointer, then read single words on any thread. A pack that adds tape tracks applies tracks 5 to 8's to its own; tracks 1 to 4's are already applied by the base.
- **One way per track.** A pack that adds tape tracks may offer its own way to lower all of them with the same function type (`8 tracks` offers `op1f_track_gain_join`). A track lowered through both ways is lowered twice, so a pack hands its function to one of the two, never both: where that pack's own way is offered, use it; otherwise use this one.
- **The log.** One line when a card's function joins (`tape gain: '<pack>' joined (1 of 8)`), one warning when the list is full.

A pack using the tape gain still runs on an older base if it declares the names as weak imports and checks them first; on an older base its gains are simply not heard:

```cpp
extern "C" const char op1f_tape_gain_1 OP1F_NAMED("op1f_tape_gain_1") __attribute__((weak));
extern "C" int op1f_tape_gain_join(const Op1fCard* card, Op1fTapeGainFn fn) OP1F_NAMED("op1f_tape_gain_join") __attribute__((weak));

static void my_gains(int* gains) { gains[0] = 0x40000000; }   // track 1 at half (-6 dB) in every block

// in the frame function, until it answers 1:
if (&op1f_tape_gain_1 != 0 && &op1f_tape_gain_join != 0 && !joined) joined = op1f_tape_gain_join(&my_card, my_gains);
```

The base's place is the tape's block driver's call at `0x11a08242`, just before the block is read ([the change list](changes.md)). A pack that patches that place directly would take it from the base (see [two packs at one place](level-6.md#two-packs-at-one-place-of-the-firmware)): join the list instead.

### Base 40 and the next loader

Base 40 adds support for loader N2, which has been the default on the install page since 2026-11-26. Under loader N1, the base management endpoint behaves as before. Packs do not need any changes for either loader.

- **Optional `op1f_loader_2` import.** N1 does not export this symbol, so it resolves to 0. N2 exports the address of a 6-word info struct: struct size in bytes, loader generation, pack memory pool base address, pool size in bytes, maximum pack files scanned, and maximum card slots.
- **Dynamic limits in the management door.** The base reads the pool address, pool size, and maximum file count from `op1f_loader_2`, falling back to N1's limits (2,031,616 bytes and 32 files) when absent. It now tracks up to 192 files in `user/pk`. Starting in base 40, any operation that does not increase the file count is permitted even if the folder already exceeds the limit, so an overloaded unit can still delete packs or update `base.pack`.
- **`hello 04` handshake.** Returns the 68 bytes of `hello 03` plus 8 additional bytes: loader generation (1 for N1, 2 for N2), maximum pack files, and memory pool size in bytes. `hello 03` is unchanged. A base older than 40 replies to `hello 04` with the original 68 bytes, and the web page assumes N1's limits.
- **Extended card list (`op1f_cards_2`).** Base 40 exports a second 128-slot card list. Loaders that support it (N2) populate both lists, and base 42+ serves up to 128 cards from it (bases 40 and 41 serve the first 32). Under N1, the base serves the original 32-slot list.
- **Paginated `user/pk` listing.** Starting in base 42, the directory listing command accepts a starting index from 0 to 191 so the web page can fetch all 192 entries in chunks. Older bases only list the first 64.

### The words a pack includes

`module/build_r6e_card.h` is the authoritative C/C++ header for the base API. It defines the card struct, frame and input event structs, all `asks` kinds, and every helper from levels 1–10 and post-level-10 extensions, along with the allowed calling thread for each. It contains no firmware addresses. If this document and the header ever disagree, the header is authoritative.

## The examples, one or two for each level

| Example | Level | What it demonstrates | How to trigger it |
| --- | --- | --- | --- |
| [`wink`](../examples/wink/README.md) | 1 | Per-frame callback and one SVG override: a blinking red dot on the tempo screen | Press the metronome key |
| [`yoyo`](../examples/yoyo/README.md) | 2 | Custom UI page with key and knob handling | Shift + metronome; blue knob moves the yoyo |
| [`list`](../examples/list/README.md) | 3 | Dedicated folder exposed in USB disk mode, plus dynamic text on a page | Shift + help; blue knob scrolls |
| [`sketch`](../examples/sketch/README.md) | 4 | Drawing board: per-frame canvas painting, centered/measured text, file deletion | Shift + metronome; blue and second knobs draw |
| [`echo`](../examples/echo/README.md) | 5 | Custom sequencer in the stock sequencer list that repeats played notes in time | Select `echo` in the sequencer list and enable it |
| [`dub`](../examples/dub/README.md) | 6 & 7 | Master echo using 1 MiB of working memory, with settings saved per tape | Shift + metronome; third knob raises echo wet level |
| [`crush`](../examples/crush/README.md) | 8 & 10 | Bitcrusher effect in the stock effect lists, riding on `punch` | Shift + T3 on a sound, select `crush`; T3 opens its page |
| [`ping`](../examples/ping/README.md) | 8 & 10 | Beat-synced ping-pong delay riding on `delay`, with tail ring-out on bypass | Open the mixer master effect list, select `ping`; T3 opens its page |
| [`pluck`](../examples/pluck/README.md) | 9 & 10 | Karplus-Strong plucked string synth engine, 8 parameters, per-voice memory, 2 bundled presets | Shift + T1 on a synth sound, select `pluck`; T1 opens its page |
| [`fold`](../examples/fold/README.md) | 9 & 10 | Stereo wavefolder synth engine with 2 bundled presets | Shift + T1 on a synth sound, select `fold`; T1 opens its page |

`dub`, `sketch`, and `yoyo` all bind Shift + metronome. Because events are offered in filename order, only the earliest file alphabetically receives the shortcut, so install only one of those three at a time. The level 8 and 9 examples bind no global shortcuts—they appear directly in the stock lists and display live modulated parameter values on their pages (level 10).

None of these examples patch firmware code or reference firmware addresses. Running `python -I tools/build_all.py` builds them all into `out/examples/`, and each example's README gives the command to build it standalone. See [a first pack](first-pack.md) for a walkthrough of `wink`.

## Level 1: a call every frame

The display thread renders at roughly 60 Hz. Before each frame is presented, the base's frame hook runs, invoking **each card's frame callback in filename order** (including the four packs from open-field-packs) and then updating its own screens so changes made during the frame appear immediately.

A frame callback receives an `Op1fFrame` pointer and returns `void`:

```cpp
extern "C" void wink_frame(const Op1fFrame* now) OP1F_NAMED("wink_frame");
```

| Field | Description |
| --- | --- |
| `bytes` | Struct size in bytes: 28 at level 1, 32 at level 2, 36 at level 3, 40 from level 4 onward. Newer bases may append fields; check `bytes` if needed |
| `frame` | Monotonic frame counter maintained by the base |
| `ms` | Milliseconds elapsed since the base's first frame (updated once per frame) |
| `mode` | Current unit mode: `0` synth, `1` drum, `2` tape, `3` mixer. Packs with a sequencer also see `7` while the sequencer screen is active ([level 5](level-5.md)) |
| `screen` | Active screen ID (the tempo screen is `42`) |
| `shift` | Non-zero while Shift is held |
| `popup` | Non-zero while the power-off popup is displayed (last opportunity to flush a log line) |
| `page` | Level 2: pointer to the card whose custom page is currently visible, or `0` ([below](#level-2-a-page-with-keys-and-knobs)) |
| `disk` | Level 3: non-zero while USB disk mode is active ([below](#the-disk-mode)) |
| `canvas` | Level 4: pointer to the current frame's framebuffer for 2D drawing ([level 4](level-4.md), "Painting"). From base 38 onward, `0` while the base's own top page is requested or active |

Rules for frame callbacks:

- **Return quickly every frame.** The display stalls for the duration of the callback. All built-in open-field frame work combined takes 0.5–1 ms.
- **Never block or hang.** A frame callback that never returns freezes the display permanently with no log message identifying the culprit. Booting while holding the Help key recovers from this ([packs](packs.md), "The safe start").
- The base profiles every callback and logs aggregate timing every 256 frames: `cards: 'wink' frame call: 256 calls, 2216 us in all, 1 least, 585 most`. Slow packs are reported in the log, not disabled. Measured durations include preemption by higher-priority threads.
- Logging is safe here, making the frame callback the right place to report counters incremented on other threads.
- Assembly frame callbacks must preserve all callee-saved registers required by the Blackfin ABI ([methods](methods.md), section 7).

## Level 1: pictures

Stock screens load their SVG artwork by filename. The base hooks the firmware's SVG loader: if a pack provides an entry for a requested filename, the base builds and supplies it; otherwise the firmware loads the stock asset normally. This mechanism powers both stock screen modifications and custom pack pages.

**Resolution order.** The base queries cards in pack filename order, checking each pack's `pick` callback first. Level 6+ cards only intercept stock screen names they explicitly declare ([level 6](level-6.md), "Pictures that take a place"), so private SVGs cannot accidentally shadow stock screens. The first matching pack serves the asset, unless it yields: starting in base 31, a pack can mark overrides as yielding so another pack takes precedence ([level 6](level-6.md), "Giving way"). For example, a recolor of the signal-flow screen can coexist with a pack that hosts an interactive UI on that screen without either pack knowing about the other. If two non-yielding packs claim the same filename, the earlier file alphabetically wins and the base logs the conflict.

**Private pack pictures.** For a custom UI page, choose a filename the firmware never requests. Call `op1f_picture(card, name)` to look it up exclusively in that pack's picture directory and parse it into a firmware SVG **document**, whose elements can then be queried by `id`.

**The `pick` callback.** If specified on the card, `pick` is called before searching the pack's picture directory. It receives the requested filename and returns the picture name to load from the pack, or `0` to decline. It runs whenever the firmware loads an SVG—during boot, when loading a tape, or when opening a base page—and later calls do not always occur on the display thread. Keep `pick` read-only, fast, and limited to atomic single-word shared state.

**Recipe-based pictures (no stock assets bundled).** A pack never embeds stock OP-1 Field SVGs or derivatives of them. Instead, it embeds *build instructions*, and the base assembles the SVG on the unit at runtime from the unit's own stock files. Two instruction formats exist, identified by their header line.

*Format 1* takes a single stock SVG and inserts custom SVG markup right before its closing tag. Here is `examples/wink/tempo.svg.make` in full:

```
op1f picture 1
size 44094
from tempo.svg 43996 eb050950
add end 98
<circle id="wink_dot" fill="#E52817" stroke="#E52817" stroke-width="2" cx="228.8" cy="30" r="3"/>
```

This starts from the stock tempo screen (43,996 bytes, CRC-32 `eb050950`) and appends a 98-byte red dot named `wink_dot`.

*Format 2* assembles an SVG sequentially from slices of up to eight stock SVGs (copied verbatim or scaled/translated) interleaved with custom SVG fragments:

| Directive | Meaning |
| --- | --- |
| `op1f picture 2` | Format 2 header |
| `size N` | Exact byte length of the assembled SVG |
| `from NAME BYTES CRC` | Declares a source stock SVG by filename, byte size, and CRC-32 (up to 8 sources, indexed from 0) |
| `c S OFFSET LENGTH` | Copies `LENGTH` bytes from source `S` starting at `OFFSET` verbatim |
| `m S OFFSET LENGTH SCALE DX DY` | Copies the same slice while transforming coordinates: `x' = SCALE/1000 · x + DX/1000` (and likewise for `y`) |
| `a BYTES` | Appends the next `BYTES` literal bytes from the instruction stream |

`examples/yoyo/yoyo.svg.make` and `examples/list/list.svg.make` use Format 2 to reuse the SVG header and closing tag from `tempo.svg` around custom vector artwork.

Every `from` directive checks the stock file's exact size and CRC-32. If the stock file on a unit does not match, the base refuses to assemble the picture, falls back to the stock screen (or declines to build the custom page), and logs the mismatch.

`tools/picture_make.py` implements the same assembler on the host so you can validate instructions and render the output locally against a copy of your unit's `content/display` folder (stored outside the repository):

```bash
python -I tools/picture_make.py check --instructions examples/list/list.svg.make --display <a copy of your unit's content/display>
```

**Firmware SVG parser constraints.** The stock SVG parser only supports the subset of SVG used by Teenage Engineering's own assets. Unsupported constructs can hang the unit at boot without an error message:

- Path commands: `M L H V C S` and `z` (case-insensitive). **No arc commands (`A`/`a`).**
- Use only elements, attributes, and values present in stock SVGs. There is no `display` attribute; toggle visibility from code with `op1f_show`.
- `<text>` elements are not supported. Static labels must be vector paths; dynamic text uses `op1f_text` ([below](#text)).
- Use colors from the stock palette (`content/display/palette.svg`) to match the native UI.
- Maximum assembled SVG size is 1 MiB. The base rejects any card whose directory contains a larger picture.
- Avoid `_x` in element `id` attributes unless it starts an Illustrator-style hex escape like `_x2D_` (for `-`). Names such as `knob_x`, `knob_x1`, or `my_xml_page` crash the firmware at boot with an on-screen error.
- Keep numeric literals to at most 4 decimal places (`1.2345` passes; `1.23456` crashes at boot).
- `matrix(...)` requires 6 numbers; `translate(...)` and `scale(...)` require 2 numbers separated by a comma or space (`translate(10)` crashes at boot).

`tools/picture_make.py check` rejects SVGs violating the last three rules and reports the offending `id`, number, or transform.

Generate a pack's picture directory assembly source (for example `examples/wink/wink_pictures.s`) from its recipe into a new file with:

```bash
python -I tools/pack_build.py pictures --recipe examples/wink/recipe.json --out <the file to write>
```

## Level 1: the helpers

Calling any base helper adds an imported symbol to the pack, which the loader resolves against `base.pack`. Helper symbol names sort alphabetically after capability marks, so on an outdated base the loader reports the missing level mark first.

| Helper | Description | Allowed threads |
| --- | --- | --- |
| `op1f_log(level, file, line, format, ...)` | Writes a line to the unit log. `level`: `1` error, `2` warning, `3` info. The tag is extracted from `file` between the last `/` and `.`. While the firmware's log ring is nearly full (the first seconds of a start), the line is held by the base and written in order as soon as there is room ([methods](methods.md), "The log") | Frame callback only (never an input callback) |
| `op1f_ms()` | Milliseconds since the base's first frame | Any thread |
| `op1f_screen(number)` | Returns the SVG document for stock screen `1`–`85`, or `0` if not yet initialized (retry on a later frame) | Display thread |
| `op1f_node(document, name)` | Finds an element in `document` by its `id`, or returns `0` | Display thread |
| `op1f_show(part, on)` | Shows (`on != 0`) or hides (`on == 0`) an element and its children | Display thread |
| `op1f_move(part, matrix)` | Applies an affine transform to an element. `matrix` holds 9 fixed-point integers in 1/1024ths: `[1024, 0, 0, 0, 1024, 0, 1024*x, 1024*y, 1024]` translates by `(x, y)` pixels | Display thread |
| `op1f_picture(card, name)` | Assembles and parses one of the pack's own SVGs into a document, or returns `0` | Display thread |

**Call `op1f_picture` once per picture and cache the result**, even if it returns `0`. Every call reads the `.pack` file, allocates memory, and logs an error on failure. The base tracks up to 8 documents per card for page display and `op1f_text`.

Log lines are truncated around 260 characters (including the logger prefix). Avoid logging every frame; log only when state changes.

## Level 2: a page with keys and knobs

Because only one screen is displayed at a time, the base shares screen 77 across all packs (including `fx train`). Packs never reference screen numbers directly. Level 4 extends this with stacked pages ([level 4](level-4.md), "Pages that stack").

To display a custom page, load your SVG document with `op1f_picture`, cache any node handles with `op1f_node`, and open the page:

| Helper | Description | Allowed threads |
| --- | --- | --- |
| `op1f_page_open(card, document)` | Opens a custom page displaying `document` in the current mode, replacing the mode's screen. Returns non-zero if the request was accepted | Frame callback or input callback |
| `op1f_page_close(card)` | Closes the page if it is currently active, restoring the mode's screen | Frame callback or input callback |

- Requests take effect on the base's next frame and become visible the frame after. While active, `now->page` points to your card—**compare `now->page` against your card's address to check whether your page is currently visible.**
- A page closes when the pack calls `op1f_page_close`, **when the unit switches modes**, or when another pack opens its page (last opener wins).
- A pending open request can be silently dropped if the mode changes before the next frame. Always rely on `now->page` as the source of truth.
- **Open pages in response to an input event**, never unconditionally every frame—otherwise you will immediately close every other pack's page.
- `document` must be a document created by `op1f_picture` for the same card; otherwise `op1f_page_open` returns `0`. The base never frees the document, and the pack may update its nodes on every frame whether visible or hidden.
- A pack with no `input` callback can still open a page from its frame callback; all keys and knobs simply pass through to the firmware.

### Keys and knobs

A card's `input` callback is offered every key and encoder event **before the firmware's mode handler**:

```cpp
extern "C" int yoyo_input(const Op1fInput* e) OP1F_NAMED("yoyo_input");
```

Return non-zero to consume the event (suppressing it from later packs and the stock firmware), or `0` to pass it through.

**Dispatch order.** Events are offered first to the pack whose page is currently open, then to all remaining cards with an `input` callback in pack filename order, until one consumes the event. Unclaimed events continue to the stock firmware.

**Matched key-up routing.** Whichever pack consumes a key-down event automatically receives the matching key-up event (regardless of what it returns for the key-up), and no other pack sees it. Key-up events whose key-down went to the firmware go straight to the firmware.

| Field | Description |
| --- | --- |
| `bytes` | Struct size in bytes: 36 at level 2 |
| `what` | `OP1F_DOWN`, `OP1F_DOWN_SHIFT` (pressed while Shift was held), `OP1F_UP`, or `OP1F_TURN` |
| `key` | Key ID, or encoder index for `OP1F_TURN`: `0` blue, `1` ochre/second, `2` grey/third, `3` orange/red |
| `turn` | Encoder delta for `OP1F_TURN`: 1024 per detent, positive clockwise |
| `mode`, `screen`, `shift` | Same values as in `Op1fFrame` |
| `mine` | Non-zero if this pack's page is currently displayed |
| `record` | Pointer to the firmware's 16-byte key-down record: key ID, velocity/value (`127` for buttons, or strike velocity for piano keys), and two timestamp words. `0` for `OP1F_UP` and `OP1F_TURN`. Valid only for the duration of the callback—copy what you need and never retain the pointer |

| Key IDs | Controls |
| --- | --- |
| 0 | Help |
| 1 | Metronome |
| 2–5 | Synth, Drum, Tape, Mixer |
| 6–9 | T1–T4 (four keys below the screen) |
| 10 | Lift |
| 11 | Drop |
| 38 | Shift |
| 54–57 | Encoder click (synthetic down+up generated when an encoder is pressed and released without turning) |
| 61–64 | Encoder press and release |

**Shortcut conflicts.** Packs choose their own shortcuts freely; there is no central registry. If two packs claim the same key combination, **the pack whose filename sorts earlier wins**. Stock-level hooks in `8 tracks`, `sidechain`, `fx train`, and `lfo` run inside mode code, so a card's input callback gets first priority over them:

| Shortcut | Used by |
| --- | --- |
| Hold Tape + T1–T4; hold Mixer | `8 tracks` |
| Shift + Mixer | `sidechain` |
| T3 and encoders on a synth/drum sound riding `fx train`'s `train` row | `fx train` (v18+; Shift + T3 remains stock) |
| T4 and encoders on a synth/drum sound riding `lfo`'s `ufo` row | `lfo` (v12+; Shift + T4 remains stock) |
| Shift + Metronome | Examples `dub`, `sketch`, and `yoyo` (earliest filename wins) |
| Shift + Help | Example `list` |

**Unhandled controls still reach the underlying mode.** While your page is visible, any key or encoder you do not consume is still processed by the hidden stock screen (for example, adjusting mixer levels or effect parameters unseen). If your page should own all four encoders, consume all four while `e->mine` is non-zero. The examples intentionally consume only the specific keys and encoders they use.

### The threads

- **Frame callbacks run on the display thread.** They may log and (at level 3+) perform file I/O.
- **Input callbacks run on the key-handling thread, never the display thread.** For musical keyboard keys, the firmware may dispatch events directly on the thread that generated them, **which can be the audio thread**. Therefore, an input callback must follow audio-thread rules: no logging, no blocking, no firmware calls, and fast return. Record state or counters and let the frame callback act on them. The only helpers safe to call from `input` are `op1f_page_open`, `op1f_page_close`, and (from base 39, on the key thread) `op1f_sample_drop`, which enqueues a drop request asynchronously ([your engine's sample](sample.md)).
- Share only atomic single words between `input` and `frame`, never multi-word structs, since either thread can preempt the other mid-update. See `examples/yoyo/yoyo.cpp` for this pattern.

## Level 3: folders, files and text

### Folders: none, one or several

**Most packs do not need a folder.** If a card declares no folders, nothing on disk is created for it. A pack that stores settings or user-supplied files can declare **0 to 8 folders** in its card:

| Field | Description |
| --- | --- |
| `name` | Folder name exposed to the host computer in USB disk mode, alongside `synth`, `drum`, `tapes`, `mixdown`, `packs`, `logs`, and other packs' folders (for example, `fx train` exposes `fx` and `lfo` exposes `lfo`) |
| `place` | Subdirectory under `user/pf/` on the unit's internal storage |
| `shown` | Whether the folder appears in USB disk mode. Setting `false` creates a private folder (e.g., for internal settings) |

Fields with sensible defaults may be omitted: for a single folder, `name` defaults to the pack's name, `place` defaults to `name`, and `shown` defaults to `true`. File helpers reference folders by 0-based index in this array.

**No folders.** Level 1 and 2 cards have none. A level 3 card that only needs `op1f_text` omits `folders` or sets it to `[]`:

```json
"card": { "level": 3, "frame": "clock_frame", "pick": null, "pictures": true, "input": "clock_input", "folders": [] }
```

**One folder** (as in `examples/list/`). An empty object `{}` derives all fields from the pack name: `list` at `user/pf/list/`, visible in disk mode:

```json
"folders": [ {} ]
```

**Multiple folders.** Specify each entry explicitly. Here folder `0` is visible to the host and folder `1` is private:

```json
"folders": [ { "name": "grooves", "place": "grooves" }, { "name": "settings", "place": "groove-settings", "shown": false } ]
```

This creates `user/pf/grooves/` (shown as `grooves`) and `user/pf/groove-settings/` (hidden), accessed as folder `0` and folder `1`.

**Naming constraints.** Both `name` and `place` must be 1–15 characters from `A`–`Z`, `a`–`z`, `0`–`9`, space, `_`, `-`, and `.`. They cannot start with a space, `.`, or `-`, and cannot end with a space or `.`. Both the build tool and the base reject invalid names.

**Conflict resolution.** Conflicts are resolved in pack filename order, then folder list order, **case-insensitively** (since the host filesystem is case-insensitive):

- **Duplicate `name`** matching a stock folder (`synth`, `drum`, `tapes`, `mixdown`), the loader folder (`packs`), the base folder (`logs`), or an earlier shown folder: the folder is hidden from disk mode and the conflict is logged, but the pack still owns its directory on disk.
- **Duplicate `place`** matching an earlier folder: the folder is rejected and logged; file helpers return `OP1F_NO_FOLDER` for that index.

Conflicts within a single pack are rejected at build time.

**Creation timing.** On the base's first frame—before any pack frame callback runs—the base creates `user/pf/` and each valid pack folder, logging one line per folder:

```
folders: 'list' folder 1 of 1, 'list' at user/pf/list/: shown in the disk mode, already on the disk
folders: 1 folder(s) of 1 card(s): 1 shown in the disk mode, 0 the pack's alone, 0 not the pack's, 0 more than the base holds
```

Folders remain on disk if a pack is removed. Nothing reads them, and they can be removed from a computer using the bootloader's USB drive mode.

A pack that needs data in its folder from the start (a sample, a set of presets) can have the install page put it there: its catalog entry lists the files, and the page sends them with the pack ([docs/catalog.md](catalog.md#files-for-the-packs-folders)).

### The disk mode

Users access pack folders through the unit's normal USB disk mode (plug in USB, press COM, and mount the unit as a drive):

- **Each visible folder appears at the drive root**, alongside the stock folders, `packs`, other packs' folders, and (since base 34) `logs`, which exposes the unit's log files ([methods](methods.md), "The log").
- **Flat, single-level listing:** files with names of 1–39 plain ASCII characters not starting with `.` are shown, up to the first 64 files. Subdirectories inside a pack folder are hidden.
- **Host read, write, and delete:** deleting removes the file from disk. Newly copied files must satisfy the same naming rules or they are rejected. An interrupted copy leaves an empty file that can be deleted from the host.
- **Static snapshot:** the firmware builds the virtual directory tree once when disk mode opens. Files created by a pack afterward appear the next time disk mode is entered.

While disk mode is active, `now->disk` is non-zero and **the host owns the folders**. `op1f_write` returns `OP1F_NOT_NOW`, while `op1f_read` reads what is currently on disk. When `now->disk` transitions back to `0`, the host may have added, modified, or deleted files; packs that cache file contents should reload them then.

The base logs both the directory snapshot and each file uploaded by the host:

```
folders: the disk mode shows 'list' with 1 of the 1 file(s) of user/pf/list/ (listed); 0 more, 0 folder(s) inside and 0 other name(s) not shown
folders: the computer brings a new file, user/pf/list/note 01.txt: a place is made for it
```

### Files

Pack files are untyped byte arrays. Packs address them by `(folder_index, filename)`, never by raw disk paths.

| Helper | Description |
| --- | --- |
| `op1f_list(card, folder, names, room)` | Writes null-terminated filenames from `folder` sequentially into `names` (up to `room` bytes) in filesystem order, applying the same filters as disk mode (skipping subdirectories, leading dots, and names over 39 characters). Returns the number of filenames written |
| `op1f_read(card, folder, name, buffer, room)` | Reads the entire file into `buffer`. Returns the byte count (`0` for an empty file) |
| `op1f_write(card, folder, name, data, bytes)` | Writes `bytes` bytes to `name` (creating or replacing it). Returns `bytes` on success. Maximum size: 1 MiB |
| `op1f_path(card, folder, name, out, room)` | Writes the null-terminated internal disk path (e.g. `user/pf/list/list.txt`, or the folder path if `name` is `0`) into `out` for logging or UI display |

**Error return codes.** On failure, file helpers return a negative error code:

| Code | Cause |
| --- | --- |
| `OP1F_NO_FILE` (-1) | `op1f_read`: file does not exist (not logged) |
| `OP1F_TOO_LARGE` (-2) | `op1f_read`: file exceeds `room` bytes (nothing read). `op1f_path`: `room` is too small for the path |
| `OP1F_NOT_NOW` (-3) | Called outside this pack's own frame callback, or `op1f_write` called while disk mode is active |
| `OP1F_NO_FOLDER` (-4) | Card is inactive, or `folder` index is invalid / was rejected |
| `OP1F_BAD_NAME` (-5) | Filename is empty, over 39 characters, starts with `.`, contains `/`, or contains non-ASCII/control characters |
| `OP1F_FAILED` (-6) | Underlying filesystem error (the failing step is logged) |

**Frame-callback restriction.** `op1f_list`, `op1f_read`, and `op1f_write` return `OP1F_NOT_NOW` unless called synchronously from the requesting pack's own frame callback on the display thread. This guarantees the key and audio threads never touch storage. If an input callback needs to trigger a read or write, set a flag word and perform the I/O in the frame callback. `op1f_path` may be called from any thread once the base's first frame has initialized folders.

**Atomic writes.** `op1f_write` writes to a temporary file under `tmp/`, verifies the written size, and renames it over the target—matching how the stock firmware writes files—so a file is never left half-written. All failed writes and the first few successful writes are logged:

```
files: 'list' wrote user/pf/list/list.txt, 45 bytes: it landed (1 written since the start)
```

**Avoid unnecessary I/O.** File operations run synchronously on the display thread and stall rendering for a few milliseconds. Read files once (on the first frame, when opening a page, or after disk mode closes) and write only when data actually changes. For example, `examples/list/list.cpp` scans its folder when opened or when disk mode closes, and writes `list.txt` on page close only if the list changed and `now->disk == 0` (deferring the write until disk mode closes).

### Text

`op1f_text(document, part, text, width)` renders dynamic text into a placeholder element of a document loaded with `op1f_picture`, using the stock UI font.

- **Placeholder element:** a group (`<g id="...">`) containing a stroked `<path>`. The path's top-left corner sets the text origin, and its stroke color sets the text color. In `examples/list/list.svg.make`, each row is a 15-pixel vertical stroke:

```
<g id="list_row1"><path fill="none" stroke="#CDD0C2" stroke-width="1.3" stroke-linecap="square" d="M56,61V46"/></g>
```

- On first use, the placeholder is converted into a text element permanently. Subsequent calls update the string only when it changes.
- `width`: maximum width in pixels before truncating with an ellipsis mark (`0` uses the screen width). Passing an empty string clears the text.
- **Lowercase only.** The stock font has no uppercase glyphs; uppercase ASCII letters render as lowercase. Bytes outside printable ASCII (`0x20`–`0x7E`) render as `?`.
- Returns `1` on success, or `0` on failure (invalid document/part, placeholder is not a group with a stroked path, part `id` exceeds 23 characters, text pool exhausted—512 global / 256 per pack—or called outside a frame callback). Initial refusals are logged.
- Level 4 adds center/right alignment, width measurement, and repositioning ([level 4](level-4.md), "Text, placed and measured").
- **Frame callback only**, on the display thread.

## The lines the base writes into the log

Base log lines report pack loading, runtime behavior, and performance. Each line starts with a timestamp, severity letter, and tag.

| Tag | Prefix | What it reports |
| --- | --- | --- |
| `op1f_cards` | `cards:` | Cards received from the loader, each card's level and capabilities, SVG name conflicts and winner, and per-pack frame timing every 256 frames (rate-limited) |
| `op1f_cards` | `page:` | Page opens (with mode) and closes (with reason); from base 33, held-page activity ([held pages](held-page.md#the-lines-the-base-writes)) |
| `op1f_cards` | `input:` | Key and encoder event counts and how many each pack consumed; last key-down and key-up on screen transitions |
| `op1f_folders` | `folders:` | Folder paths and disk-mode visibility; disk-mode directory snapshots; files uploaded or deleted by the host |
| `op1f_folders` | `files:` | Successful writes, read/write failures, and rejected calls |
| `op1f_text` | `text:` | Placeholder conversions and rejected text calls |
| `op1f_cards` | `paint:` | Level 4: rejected canvas drawing calls |
| `op1f_seq` | `seq:` | Level 5: registered sequencers, per-instrument selection, and sequencer periods |
| `op1f_notes` | `notes:` | Level 5: packs subscribed to note events |
| `op1f_stages` | `stage:` | Level 6: registered audio stages, CPU cost, and why any stage was skipped or disabled |
| `op1f_memory` | `memory:` | Level 6: working memory allocations granted or refused |
| `op1f_options` | `options:` | Level 6 (base 32+): packs with settings, values loaded, menu placement, full categories, settings file writes, and custom settings page opens |
| `op1f_keeps` | `keeps:` | Level 7: persisted parameters written to and read from stock files |
| `op1f_effects` | `effect:` | Level 8: registered effects, active slot assignments, memory usage, and execution timing |
| `op1f_lfos` | `lfo:` | Base 35: registered LFO layers and active slot assignments ([layers](layers.md#the-lines-the-base-writes)) |
| `op1f_engines` | `engine:` | Level 9: registered synth engines, active sounds, memory usage, timing, bundled presets, and user sound count |
| `op1f_sample` | `sample:` | Base 39: sample drop requests, completed frame counts, refusals with reasons, and stock sampler drop counts ([your engine's sample](sample.md#the-lines-the-base-writes)) |
| `op1f_sample_restore` | `sample:` | Base 39: lifted clips restored into pack-engine sounds after reboot, or why restoration was skipped |
| `op1f_drum` | `drum:` | Base 43: registered drum engines, which drum sounds ride which, and when each ride ends ([a drum engine](drum-engine.md#the-lines-the-base-writes)) |
| `op1f_tape_art` | `artwork` | SVGs assembled on the unit and their source byte counts |
| | `aud` | Every 16 seconds: audio-thread CPU load, longest block duration, and blocks per second |
| | `os heap:` | Every 16 seconds: free space at the top of the firmware heap and its low-water mark, then its real free memory (all free pieces together, how many, the largest) and how much of the base's reserve was given to it |
| `op1f_heap` | `os heap topped up:` | When the firmware heap ran out of room and the base gave it a step of its 32 MiB reserve: the step, the request it was for, the total given, and the free memory after it. The screen shows LOW MEMORY at its top left for 5 seconds. When the reserve cannot hold a request, the unit stops with `op1_heap_malloc error` as it does without open-field |
| | `frame cost:` | On screen changes and periodically: frame time broken down into firmware pre-draw work, firmware rendering, and open-field frame callbacks |

Sample log output from a unit running the first three examples:

```
cards: 3 card(s) from the loader, 3 in use, 0 not used, 0 more than the list holds
cards: 'list' version 1, level 3: a frame call yes, 1 picture(s), a choice among them no, an input function yes
artwork list.svg: put together on the unit, 1694 bytes: 378 from 1 of the unit's own picture(s) and 1316 from user/pk/list.pack, in 2706450 cycles
page: 'list' opened in mode 4, its document at 0x8cb5b0c8 under screen 77, the train's
text: 'list' made a text of the part list_title of its picture
page: 'list' closed: the pack closed it; 1 opened since the start
input: 'list' took 3 down, 3 up, 0 turns since the start
```

A pack that overloads the audio thread shows up in `aud`, and slow UI code shows up in `frame cost:`. `module/build_q_quiet.h` provides a small rate-limiting helper so periodic diagnostic logs emit immediately when values change and stay quiet when idle (used by the examples).

## The four packs of open-field-packs

`8 tracks`, `fx train`, `lfo`, and `sidechain` are standard card-based packs hosted in a separate repository, [open-field-packs](https://github.com/LaP0573/open-field-packs), and serve as full-scale reference implementations of the base API. They rely on the same public interfaces available to any pack: frame callbacks, recipe-built SVGs, pack folders (`fx` for `fx train` presets, `lfo` for `lfo` presets), level 7 persistence in tape and sound files, and mode-scoped pages. From v12 onward, `lfo` registers as an LFO layer (`ufo` in the stock LFO list for synth and drum sounds, [layers](layers.md)). From v18 onward, `fx train` registers as an effect layer (`train` in the stock effect lists for synth and drum sounds) and exposes every level 8 pack effect on its wagons via the shared effect registry. The base has no special-case code for any of them. Anything not yet covered by the base API is handled through each pack's own patch table generated from its `profile.json`.

## What the base does not offer yet

- **Audio stages before an instrument's effect, or per tape track.** Level 6 provides three tap points: post-effect on an instrument, and pre-/post-effect on the master bus.
- **Multi-pack drum engines.** Level 9 engines target synth sounds only (base 43 adds a single-pack drum engine interface via `op1f_drum_engine_1`).
- **More than four knobs on an effect, or eight on a synth engine.** Extra parameters must be persisted via level 7 and edited on a custom page.
- **Subdirectories in USB disk mode.** A pack can create subdirectories on disk, but USB disk mode hides them and `op1f_list` skips them.
- **File writes from an input callback.** Always rejected (`OP1F_NOT_NOW`); defer writes to the frame callback.
- **Global settings inside the firmware's own settings file.** Starting in base 32, pack settings appear in the system settings menu and are persisted by the base in its own settings file ([level 6](level-6.md#settings-base-32)); anything else goes in a pack's level 3 folder.
- **Direct firmware patching through the card.** Packs that must hook stock firmware code directly carry a patch table, as shown in `examples/trampolines/` ([a first pack](first-pack.md), "A pack that changes the firmware"). Two packs cannot patch the same address: the later pack by filename is skipped, and if `base.pack` is skipped, every pack depending on the base is skipped too ([level 6](level-6.md), "Two packs at one place of the firmware").

Extending the base to add a missing capability requires a base change ([below](#a-change-to-the-base)). Open an issue before starting work ([CONTRIBUTING.md](../CONTRIBUTING.md)).

## A change to the base

Because the base is a pack, changing it produces a new `base.pack` from `packs/base.json` and its source files, which is copied onto the unit without reinstalling firmware.

1. **Sources.** `packs/base.json` lists modular source units for cards, pages, input, folders/files, text/canvas painting, sequencers, notes, audio stages, memory, persisted values, effects, and engines. Public API declarations live in `module/build_r6e_card.h`.
2. **Adding capabilities.** Preserve every existing struct field, `asks` kind, and symbol semantics so packs built for older bases continue working unchanged. New levels add a header and a new mark (e.g. `op1f_level_11`); post-level-10 extensions keep the 64-byte card and add a dedicated mark.
3. **Version and release fields in `packs/base.json`.** Leave `version` and `release` untouched in feature PRs—the maintainer bumps them during the base release step after merge ([building](build.md#a-change-to-the-base-and-its-release)). Only bump `interface` if an exported symbol changes semantics, in which case dependent packs must also be rebuilt against the new interface number.
4. **Build output.** `build_all.py` will report `ahead` for `base.pack`, which is expected when sources are ahead of the last release. Do not modify `builder/base.pack`, `builder/base-pack.json`, `catalog/packs/base.json`, or the `base.pack` entry in `packs/built.json`; PR checks reject changes to release artifacts.
5. **Hardware testing.** Copy `out/packs/base.pack` onto the unit over the existing file, reboot, and verify the log.

Changes to the base that also require new loader functionality are much rarer and require a loader update and firmware reinstall ([building](build.md), "A change to the loader"). In that case the base imports the new loader's capability mark so older loaders cleanly skip it and log the missing mark.
