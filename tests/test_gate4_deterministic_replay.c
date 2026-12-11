/* Acceptance gate 4 (Gizmo review, section 7): DETERMINISTIC REPLAY.
 * "Reproduce the same state using identical recorded inputs."
 *
 * The identical script (seat the same pack, bring the self home with the same persona,
 * the same two turns, the same emotion write) runs in two separate folders. The gate's
 * standard: both runs land on the same journal head, the same canonical state text, and
 * byte-identical journal and sitting files, and each journal replays to its own head.
 * Determinism is a load-bearing claim of this design (no clocks or randomness reach
 * the journal), so this gate is expected to pass; any divergence is a finding.
 * MIT License, (c) 2026 Jaydee Wetwork / Wet Wafer Works. */
#include "gate_support.h"

static int g_fail = 0;
static void check(bool ok, const char *what) {
    printf("[GATE4] %-76s %s\n", what, ok ? "PASS" : "FAIL");
    if (!ok) ++g_fail;
}

#define WORK "gate4-work"
static const char *PACK = WORK "/pack.nq2";

typedef struct {
    uint8_t head[32];
    char canonical[4096];
    bool ok;
} run_result;

static void run_script(const char *self_dir, run_result *r) {
    memset(r, 0, sizeof *r);
    static pchie_pet_session ps;
    pchie_err err;
    pchie_err_clear(&err);
    bool ok = gs_open_seated(&ps, PACK, &err) && pchie_pet_session_load_self(&ps, self_dir, "gate four persona", &err) &&
              pchie_pet_session_turn(&ps, PCHIE_IV_LEFT, "first line for replay", NULL, &err) &&
              pchie_pet_session_turn(&ps, PCHIE_IV_RIGHT, "second line for replay", NULL, &err);
    if (ok) {
        uint8_t emo[PCHIE_EMOTION_COUNT] = {0};
        emo[0] = 7;
        emo[5] = 99;
        ok = pchie_metacognate_system_update_emotion(&ps.sys, emo, &err) && pchie_pet_session_refresh(&ps, &err);
    }
    if (ok) {
        const pchie_pet_state *st = pchie_pet_session_shown(&ps);
        memcpy(r->head, st->head, 32);
        pchie_buf b;
        pchie_buf_init(&b);
        ok = pchie_pet_state_canonical(st, &b) && b.len < sizeof r->canonical;
        if (ok) {
            memcpy(r->canonical, b.data, b.len);
            r->canonical[b.len] = '\0';
        }
        pchie_buf_free(&b);
    }
    r->ok = ok && pchie_pet_session_verify(&ps);
    pchie_pet_session_close(&ps);
}

static bool files_equal(const char *a, const char *b) {
    size_t na = 0, nb = 0;
    char *x = gs_read_all(a, &na), *y = gs_read_all(b, &nb);
    const bool eq = x && y && na == nb && memcmp(x, y, na) == 0;
    free(x);
    free(y);
    return eq;
}

int main(void) {
    gs_mkdir(WORK);
    gs_mkdir(WORK "/self-a");
    gs_mkdir(WORK "/self-b");
    gs_clean_self(WORK "/self-a");
    gs_clean_self(WORK "/self-b");
    check(gs_write_pack(PACK, 8, "w.weight", 11, NULL), "synthetic U8 pack written");

    run_result r1, r2;
    run_script(WORK "/self-a", &r1);
    run_script(WORK "/self-b", &r2);
    check(r1.ok, "run A completes and its records recompute to its head");
    check(r2.ok, "run B completes and its records recompute to its head");
    check(r1.ok && r2.ok && memcmp(r1.head, r2.head, 32) == 0, "identical inputs land on the identical journal head");
    check(r1.ok && r2.ok && strcmp(r1.canonical, r2.canonical) == 0, "identical inputs produce the identical canonical state");
    check(files_equal(WORK "/self-a/journal-sitting-0001.jsonl", WORK "/self-b/journal-sitting-0001.jsonl"),
          "the two journal files are byte-identical");
    check(files_equal(WORK "/self-a/sitting.pchie", WORK "/self-b/sitting.pchie"), "the two sitting records are byte-identical");
    check(files_equal(WORK "/self-a/memory.pchie", WORK "/self-b/memory.pchie"), "the two memory pillars are byte-identical");

    uint8_t rh[32];
    size_t rn = 0;
    pchie_err err;
    pchie_err_clear(&err);
    check(pchie_pet_journal_verify_file(WORK "/self-a/journal-sitting-0001.jsonl", rh, &rn, &err) &&
              memcmp(rh, r1.head, 32) == 0,
          "replaying run A's journal file from zeros reaches run A's head");

    printf("[GATE4] %s (%d failures)\n", g_fail ? "FAIL" : "PASS", g_fail);
    return g_fail ? 1 : 0;
}
