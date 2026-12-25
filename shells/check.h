/* The same minute of play in every app, with no window: `--check` prints PASS and a number that must match everywhere. */
#include <stdio.h>
#include <string.h>
static int self_check(void) {
    unsigned all = 0;
    hh_boot(9); hh_size(480, 270); hh_bot(1);
    for (int i = 0; i < 3600; i++) { hh_tick(); if (i % 60 == 0) { hh_frame(); all = all * 31 + hh_hash(); } }
    printf("%s APP %08x\n", hh_look(HH_KILLS) > 0 ? "PASS" : "FAIL", all);
    return hh_look(HH_KILLS) <= 0;
}
