# Drum engines (base 43)

At [level 9](level-9.md), a pack adds a synth engine that rides the stock `dsynth`. From base 43 onward, a pack can also add an entry to the **drum** engine list (Shift+T1 in drum mode, alongside the stock drum sampler and `dbox`). A drum engine rides the stock **drum sampler** and produces no audio of its own: underneath, the drum sampler runs normally with its kit, sample buffer, and slice points, and the firmware saves and loads the kit as usual. Your pack provides the engine name in the list and in saved sound files, plus a custom T1 page that receives key and knob events first. This fits packs that edit or manipulate drum kits — for example, slicing a kit's sample across keys.

This does not increment the card level, which remains 10. Base 43 adds one ask kind, `OP1F_ASK_DRUM_ENGINE` (12), valid on cards of level 8 or later, and the marker symbol `op1f_drum_engine_1` ([below](#the-mark)). From base 47 the base accepts up to 128 drum engines across all packs ([below](#the-ask)); before, one.

The API declarations are in `module/build_r6e_card.h`, under "Base 43: a drum engine". If this document and the header disagree, the header is authoritative.

## What the owner meets

- **Drum engine list** (Shift+T1 in drum mode): displays your engine's name alongside the stock engines. Because the firmware sorts the list alphabetically (just like the synth list), your engine appears in alphabetical order rather than at the end. Its entry has no preset list underneath it.
- **Selected on a drum sound playing the drum sampler**: the sound remains unchanged (same kit, same slice points) and T1 displays your page. Until your frame callback registers a document with `op1f_page_stand_in(card, ask, document)`, the base shows a blank stand-in page with your ask name for direct painting (document pointer `0`), just like a synth engine page.
- **Selected on a drum sound playing `dbox`**: nothing changes and the base logs a message. Switch that slot to the drum sampler (any kit) first, then select your engine.
- **Keys and knobs**: delivered to your input callback first, as on any custom page (all four encoders, Shift, and the keyboard). Events your callback does not consume pass through to the stock drum sampler page: keys trigger slices and encoders adjust the stock parameters.
- **Other screens** (T2–T4, Shift+T1, or another mode): hide your page like any stand-in page, and pressing T1 brings it back immediately.
- **The list loads every kit its cursor passes**: each row the cursor stops on is selected right away. A folder's row loads that folder's first kit, and a kit's row loads that kit. So on the way to your engine's row, the list loads the kits of the folders it passes, and the unit loads them one after another, some of them after your pick (0.1–2 s on hardware). When the list loaded kits on that sound on the way, the base then asks the unit, after them, for the kit the sound had before: the kit the list was last closed on or, if nothing has been picked since boot, the kit the list's cursor opened on (looked up at the list's first pick on that sound, never on a pick over MIDI). The sound ends up with its own kit. A kit loaded within about 2.5 s of your pick, or of the previous kept load, preserves the ride. If the sound's own kit is not known (the list cannot find the sound among its rows, and nothing has been picked since boot), the last kit the list loaded stays, and a log line says so.
- **Moving the cursor off your engine's row**: moving to a kit or to a stock engine ends the ride immediately, like any pick; moving to another pack's drum engine moves the ride there. Coming back to an engine's row from a kit's row starts the ride again and asks for the sound's own kit again. This applies to every drum engine in the list.
- **Ending the ride**: ends when the user selects the drum sampler (one of its kits) or `dbox` from the list on that slot, or loads a sound that does not name your engine. T1 returns to the stock page.
- **Saved files**: the sound file records your engine name in the base's `op1f_engine` field, just like a synth sound riding a pack engine ([level 9](level-9.md)). Reloading the file restores the ride. Without your pack — or on stock firmware — the same file loads as the drum sampler with its kit and slice points intact, because all stock fields remain untouched.
- **`shown(where, how)`**: notified when your page enters or leaves the screen. `where` is the drum slot (`OP1F_PLACE_DRUM + slot`, `8`–`15`); `how` is `OP1F_SHOWN_UP` when shown and `0` when hidden.

Each of the eight drum slots rides one engine or none, independently; selecting your engine on one drum slot does not affect the others. Selecting another pack's drum engine on a slot that already rides one moves the ride, and T1 shows that engine's page.

MIDI drum engine selection (CC 111) carries 7 bits, so it reaches only entries up to 127; the on-screen list reaches all of them.

## The ask

```cpp
static const Op1fDrumEngine chop_engine = {{sizeof(Op1fDrumEngine), "chop", 0, chop_shown}};
static const Op1fAsk asks[] = {{OP1F_ASK_DRUM_ENGINE, &chop_engine, sizeof chop_engine}};
```

In a recipe, declare the ask as `{"kind": "drum engine", "name": "chop", "shown": "chop_shown"}` (`shown` may be `null`); `tools/pack_build.py card` generates the descriptor table and marker reference automatically.

The descriptor is level 5's 28-byte header: `name` must be 1–15 characters from `a`–`z`, `0`–`9`, space, `-`, and `_`, excluding reserved stock names (`dbox`, `drum`, `drums`, `sampler`, `drum sampler`, `drum_sampler`, `synth`) and any name already present in the drum list; `flags` is `0`, or `OP1F_DRUM_ENGINE_DEFAULT` from base 59 ([below](#the-default-drum-engine-base-59)); `shown` is your callback or `0`. It references no firmware addresses.

**Up to 128 drum engines.** From base 47 the base accepts up to 128 drum engines across all packs (before, one). Each gets its own row in the drum engine list, entries 32 to 159, in load order: packs by filename, then each card's asks in order. The first 128 are registered; the rest are skipped, and those packs load without them. The log has a line for each of the first 16 skipped, then one line counting the rest ([below](#the-lines-the-base-writes)).

A card may request several drum engines, each with its own name. The pack tool rejects two with the same name on one card. A name already in the list (a stock engine, or an earlier pack's drum engine) is skipped with a log message. Only request this ask if your pack needs it.

## The default drum engine (base 59)

A drum engine may ask to be the **default**: `OP1F_DRUM_ENGINE_DEFAULT` (`4`) in its head's `flags`, or `"default": true` in the recipe's ask. It then rides every drum sound that plays the drum sampler and names no engine in its file: whenever such a sound is loaded, and at start, it rides the default engine as if the owner had picked it, with the engine's page on T1.

- **Nothing is written into the sound.** Its file stays the kit's. Without the pack, or on another unit, it plays the drum sampler as before.
- **A sound that names an engine keeps it.** A sound saved with an engine (picked in the list) rides that engine. If that engine is not installed, the sound rides none and plays its kit; the default does not take it.
- **Picking still works.** Picking another engine or `dbox` in the list works as before. Picking a kit ends the ride, and when that kit loads, the sound rides the default again, since it names no engine.
- **One holder.** The first registered engine that asks (load order: packs by filename, then each card's asks) holds the default. A later one is a plain engine, and the log says so.
- **Mark.** A base before 59 reads the flag as nothing, so there the engine is a plain one. A pack that needs the default (not just prefers it) references `op1f_drum_default_1` so older bases skip it.

It suits a pack that stands in for the drum sampler itself. A pack whose engine plays only its own sounds does not ask for it: the owner picks it in the list, and the sound remembers it.

## Beside the other pages

The drum engine page shares the base's engine screen-table entry with synth engine pages: because synth engines belong to synth mode and drum engines belong to drum mode, the two never conflict. Full-mode overlays (pages opened with `op1f_page_open` or sequencer stand-in pages) sit above it just as over any single-screen stand-in page. Pack drum effect pages (T3) and drum LFO pages (T4) occupy separate screen entries and coexist independently.

## The mark

A pack with a drum engine ask references `op1f_drum_engine_1` (constant `1`) so bases earlier than 43 skip loading it. On an earlier base, a pack that omits the marker symbol loads with the unrecognized ask skipped and logged.

## The lines the base writes

| Line | Meaning |
| --- | --- |
| `drum: '<name>' of '<pack>' rides the drum sampler, entry <n> of the drum's engine list` | Drum engine registered in the list (logged once per boot; one line each for the first 16 engines) |
| `drum: <k> more ride the drum sampler, entries <a> to <b> of the drum's engine list, from '<x>' to '<y>': not said one by one` | Summary line for the other registered drum engines |
| `drum: the drum engine of '<pack>' (its ask <n>) is left aside: <why>` | Registration skipped: invalid or conflicting name, the base already holds 128 pack drum engines, or the catalog is missing its drum engine list or `dbox` entry (one line each for the first 16) |
| `drum: <k> more drum engine ask(s) left aside, not said` | Summary line for the other skipped asks |
| `drum: '<name>' is the default drum engine: it rides every drum sampler sound that names no engine` | Base 59: the default drum engine (once per boot) |
| `drum: <k> more drum engine(s) asked to be the default, from '<x>': '<name>' is, the first in the list` | Base 59: later engines that asked to be the default are plain engines |
| `drum: '<name>' picked on drum <n>, which plays another engine: pick the drum sampler there first` | Selected on a slot running `dbox`; nothing changed |
| `drum: drum <n> rides '<name>'` | Drum slot is now riding your engine (via selection or preset load) |
| `drum: drum <n> plays the drum sampler's own page again` | Ride ended on that drum slot |
| `drum: drum <n> keeps '<name>' over the kit loaded just after the pick` | A kit the list requested landed after your pick (within ~2.5 s of it, or of the previous kept load); the ride persists and your engine name is written into that kit's sound |
| `drum: drum <n> rides '<name>' with its own kit (<id>), asked again behind the kits the list loaded on the way` | The list loaded kits on that sound on the way to your engine's row, so the base requested the sound's own kit again after them |
| `drum: drum <n> rides '<name>' over the kit the list loaded last: its own kit is not known` | Same situation, but the sound's own kit is not known, so the last kit the list loaded stays |
| `drum: drum <n>'s own kit, as the list opened on it: <id>` | No kit has been picked on that sound since boot, so the base used the kit the list's cursor opened on |
| `cards: '<pack>' asks for a drum engine (its ask <n>) that is left aside: its table is not a head` | Ask descriptor pointer is null or smaller than 28 bytes |
| `page: '<pack>' stands in for the drum engine's page of drum <n>, its document at 0x...` | Your custom page was displayed |

The `drum:` lines originate from `../src/main/op1f_drum.cpp` in the log. The pick, ride and kit messages (picked on another engine, rides, plays the drum sampler's own page again, keeps over the kit, and its own kit) are rate-limited to 32 log lines combined per boot.

## A lifted cut dropped into the drum sound

Your engine can drop lifted tape audio into the drum sound it rides using the base's [sample helpers](sample.md): call `op1f_sample_drop(card, ask, OP1F_PLACE_DRUM + slot)` from your input callback (typically key 11, Drop, on your page), then poll `done` with `op1f_sample_get` in your frame callback. The firmware runs the stock drum sampler page's asynchronous drop job. This patches one additional firmware site — the entry point of the drum drop job (`0x8f00ba38`, [the change list](changes.md)) — while drops not requested by a pack proceed unchanged.

## A sample your pack wrote itself

If your pack writes directly into a drum sound's sample buffer (for example, `veffchop` pasting a copied slice's audio after the kit's sample data), call `op1f_sample_changed(card, ask, OP1F_PLACE_DRUM + slot)` to tell the firmware to persist the modified buffer. Like a drop, this may only be called from your input callback on an `OP1F_KEY_THREAD` event — a pack that writes the buffer in its frame callback calls it on the next eligible input event on its page; calling from anywhere else returns `OP1F_NOT_NOW` without queuing anything. When the job executes asynchronously, the base marks the drum sound modified (just as the stock drum drop does after importing), so the firmware saves the sample buffer as it does for a dropped clip. Returns a positive ticket (poll `done` with `op1f_sample_get`; `answer` is `0` once marked) or an error code (`OP1F_NOT_NOW`, `OP1F_BAD_NAME`, `OP1F_NOT_HERE`, `OP1F_BUSY`, or `OP1F_FAILED`), matching `op1f_sample_drop`. Logs `sample: mark <t> into drum <n> for '<name>': queued` and `sample: mark <t>: drum <n> marked changed after <k> frame(s): the unit keeps its sample`.

## What the base reads and changes of the firmware

Two firmware sites are patched: the entry point of the drum engine selection function called by the drum engine list and MIDI with the selected engine ID and drum slot ([the change list](changes.md), `0x8d4eb160`), and the entry point of the drum drop job ([above](#a-lifted-cut-dropped-into-the-drum-sound)). Selecting your engine on a slot playing the drum sampler is intercepted completely — the firmware's selection function is skipped and the sound remains unchanged; if the list loaded kits on the way, the base calls the firmware's selection function once more itself, with the sound's own kit. Every other selection passes through to the firmware after the base ends any active ride. The base records the kit of every pick (its id: 0 or below) and treats it as the sound's own kit while the list is closed (any frame that shows a screen other than the list, 45).

The base inserts your engine's entry into `drum_types` when reading the catalog (just as level 9 inserts synth engines into `synth_types`) and strips it when writing the catalog back. The `op1f_engine` field on drum sounds is handled by the base's values unit, which already reads and writes base metadata fields in drum sound files. The base also reads the currently selected drum slot, each drum slot's active engine type and the screen shown, and calls the drum's own firmware function that maps a drum engine type to its screen (once) and, at the list's first pick after boot, the one that gives the row the list's cursor opens on for a sound ([the firmware's functions](firmware-interfaces.md)).
