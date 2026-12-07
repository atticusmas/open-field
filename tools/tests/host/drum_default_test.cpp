// Host test of base 59's default drum engine (module/build_r21_drum.cpp, OP1F_DRUM_ENGINE_DEFAULT): the first engine
// registered that asks holds it and a later one is said; a drum sampler sound loaded or read at the start that names no
// engine rides the default and nothing is written into it; a sound that names an engine rides that one; one that names
// an engine not there, or plays another engine, rides none; an explicit kit pick ends the ride and the kit's load
// gives it back; without a default nothing changes.
//   em++ -std=c++17 -DOP1F_HOST -I module tools/tests/host/drum_default_test.cpp -o <out>.js && node <out>.js
// tools/tests/test_drum_default.py runs it.
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>

typedef unsigned int u32;
static u32 types[8];                                     // the drum slots' engine types (9 the drum sampler)
static u32 screen;
static u32 mock_rd32(u32 a) {
    if (a >= 0x11904734u && a < 0x11904734u + 32u) return types[(a - 0x11904734u) / 4u];
    if (a == 0x848d2540u) return screen;
    return 0;
}

#include "build_r6d_base.h"
#include "build_r3_base.h"

extern "C" unsigned char op1f_drum_pick_room[4];
unsigned char op1f_drum_pick_room[4];
Op1fCards2 op1f_cards_2;
extern "C" void op1f_cards_lists() {}
extern "C" int op1f_cards_verdict(unsigned) { return 0; }
static std::string said;
extern "C" void op1f_log(int, const char*, int, const char* format, ...) {
    char line[256];
    va_list v;
    va_start(v, format);
    vsnprintf(line, sizeof line, format, v);
    va_end(v);
    said += line;
    said += "\n";
}
static std::string member[8];                            // a drum sound's op1f_engine, "" for none
static int writes;
extern "C" int op1f_keeps_drum_engine_get(unsigned slot, char* out, unsigned room) {
    if (member[slot].empty()) return -1;                 // OP1F_NO_FILE
    snprintf(out, room, "%s", member[slot].c_str());
    return (int)member[slot].size();
}
extern "C" int op1f_keeps_drum_engine_set(unsigned slot, const char* text) {
    ++writes;
    member[slot] = text ? text : "";
    return 0;
}

#include "../../../module/build_r21_drum.cpp"

static int failures;
#define CHECK(c) do { if (!(c)) { ++failures; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static Op1fCard card_a, card_b;

static void add(const char* name, u32 card, u32 flags) {
    u32 n = drum_count;
    copy_name(drums[n].name, name);
    drums[n].slot = (u8)card;
    drums[n].ask = 0;
    note_default(flags, n);
    drum_count = n + 1u;
}
static void load(u32 slot, const char* m, u32 type) {   // a sound loaded on a drum slot, then a frame
    member[slot] = m;
    types[slot] = type;
    op1f_drum_changed(OP1F_KEEP_DRUM, slot, OP1F_KEPT_LOADED);
    op1f_drum_frame();
}
static u32 rider(u32 slot) {
    u32 c = 9, a = 9;
    return op1f_drum_ride(slot, &c, &a, 0) == 1u ? c : 99u;
}

int main() {
    strcpy(card_a.name, "chop");
    strcpy(card_b.name, "superior");
    op1f_cards_2.count = 2;
    op1f_cards_2.slots[0].card = &card_a;
    op1f_cards_2.slots[1].card = &card_b;
    // Registration: 'chop' (card 0) asks first and holds it; 'grand' (card 1) asks after and is said.
    add("chop", 0, DRUM_DEFAULT);
    add("superior", 1, 0);
    add("grand", 1, DRUM_DEFAULT);
    CHECK(default_engine == 1u && default_also == 1u);
    for (u32 s = 0; s < 8; ++s) types[s] = 9;
    types[7] = 10;                                       // dbox
    member[6] = "\"superior\"";                        // told at the start below: read back, not the default's
    op1f_drum_changed(OP1F_KEEP_DRUM, 6, OP1F_KEPT_START);
    screen = 1;
    op1f_drum_frame();
    // The first frame: every drum sampler sound the start told nothing of rides the default; dbox's does not.
    CHECK(rider(0) == 0u && rider(5) == 0u && rider(7) == 99u && rider(6) == 1u);
    CHECK(said.find("drum 1 rides 'chop'") != std::string::npos);
    CHECK(said.find("'chop' is the default drum engine") != std::string::npos);
    CHECK(said.find("1 more drum engine(s) asked to be the default, from 'grand': 'chop' is") != std::string::npos);
    writes = 0;
    // A drum sampler sound that names no engine rides the default; nothing is written into it.
    load(0, "", 9);
    CHECK(rider(0) == 0u && op1f_drum_rides(0, 0, 0) == 1);
    // A sound that names another engine rides that one.
    load(1, "\"superior\"", 9);
    CHECK(rider(1) == 1u);
    // A sound that names an engine not there rides none (its own kit); so does one on another engine (dbox).
    load(2, "\"gone\"", 9);
    CHECK(rider(2) == 99u);
    load(3, "", 10);
    CHECK(rider(3) == 99u);
    // At the start, the same rule.
    member[4] = "";
    op1f_drum_changed(OP1F_KEEP_DRUM, 4, OP1F_KEPT_START);
    op1f_drum_frame();
    CHECK(rider(4) == 0u);
    for (int f = 0; f < 4; ++f) op1f_drum_frame();
    CHECK(writes == 0 && member[0].empty() && member[4].empty());
    // A kit picked on the default's sound ends the ride, as op1f_drum_pick_do does before it hands the pick on (the
    // firmware's pick is not on the PC); the kit's load gives it back, and nothing is written into it.
    rides &= ~1u;
    member_due |= 1u;
    CHECK(rider(0) == 99u);
    load(0, "", 9);
    CHECK(rider(0) == 0u);
    op1f_drum_frame();
    CHECK(member[0].empty());
    // No default: a sound that names no engine rides none, as before.
    default_engine = 0;
    load(5, "", 9);
    CHECK(rider(5) == 99u);
    printf(failures ? "%d failure(s)\n" : "all default drum engine cases passed\n", failures);
    return failures ? 1 : 0;
}
