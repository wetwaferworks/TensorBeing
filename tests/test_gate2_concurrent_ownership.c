/* Acceptance gate 2 (Gizmo review, section 7): CONCURRENT OWNERSHIP.
 * "Start two writers against one identity; prevent lost updates."
 *
 * Two sessions bring the same self home at the same time, each takes a turn, both close
 * cleanly, and a third sitting counts what survived. The gate's standard: every writer's
 * work survives (or the second writer is refused at the door). On current code there is
 * no ownership mechanism at all (Gizmo H2): both writers are admitted, both save, and
 * one writer's turn is silently overwritten, leaving an orphaned journal file whose
 * head no sitting record reaches. The interleave here is sequential inside one
 * process, which is the mildest possible form of the race: no simultaneous writes,
 * no temp-file collisions, just two holders of one self.
 * MIT License, (c) 2026 Jaydee Wetwork / Wet Wafer Works. */
#include "gate_support.h"
#include <stdarg.h>

static int g_fail = 0;
static void check(bool ok, const char *what) {
    printf("[GATE2] %-76s %s\n", what, ok ? "PASS" : "FAIL");
    if (!ok) ++g_fail;
}
static void evidence(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    printf("[GATE2]   evidence: ");
    vprintf(fmt, ap);
    printf("\n");
    va_end(ap);
}

#define WORK "gate2-work"
#define SELF WORK "/self"
static const char *PACK = WORK "/pack.nq2";

int main(void) {
    gs_mkdir(WORK);
    gs_mkdir(SELF);
    gs_clean_self(SELF);
    check(gs_write_pack(PACK, 8, "w.weight", 5, NULL), "synthetic U8 pack written");
    pchie_err err;
    pchie_err_clear(&err);

    /* Sitting 1 gives the self a history both writers will inherit. */
    static pchie_pet_session s1;
    check(gs_open_seated(&s1, PACK, &err) && pchie_pet_session_load_self(&s1, SELF, "gate two persona", &err) &&
              pchie_pet_session_turn(&s1, PCHIE_IV_LEFT, "sitting one memory", NULL, &err),
          "sitting 1 completes (2 memories on disk)");
    pchie_pet_session_close(&s1);

    /* Two writers bring the same self home. Nothing refuses the second. */
    static pchie_pet_session a, b;
    check(gs_open_seated(&a, PACK, &err) && pchie_pet_session_load_self(&a, SELF, NULL, &err), "writer A opens the self");
    const bool b_in = gs_open_seated(&b, PACK, &err) && pchie_pet_session_load_self(&b, SELF, NULL, &err);
    check(b_in, "writer B opens the SAME self while A holds it (no ownership refusal)");
    const pchie_pet_state *sa = pchie_pet_session_shown(&a);
    const pchie_pet_state *sb = pchie_pet_session_shown(&b);
    evidence("A is sitting %llu, B is sitting %llu; both loaded the same folder", (unsigned long long)sa->sitting,
             (unsigned long long)sb->sitting);

    check(pchie_pet_session_turn(&a, PCHIE_IV_LEFT, "alpha from writer A", NULL, &err), "writer A takes a turn");
    check(pchie_pet_session_turn(&b, PCHIE_IV_LEFT, "beta from writer B", NULL, &err), "writer B takes a turn");
    uint8_t head_a[32], head_b[32];
    memcpy(head_a, pchie_pet_session_shown(&a)->head, 32);
    memcpy(head_b, pchie_pet_session_shown(&b)->head, 32);
    pchie_pet_session_close(&a);
    pchie_pet_session_close(&b);

    /* A third sitting inherits whatever the two writers left behind. */
    static pchie_pet_session c;
    check(gs_open_seated(&c, PACK, &err) && pchie_pet_session_load_self(&c, SELF, NULL, &err), "a third sitting opens the self");
    const pchie_pet_state *sc = pchie_pet_session_shown(&c);
    evidence("third sitting sees %zu memories (sitting 1 left 2; each writer's turn adds 2; both surviving means 6)",
             sc->memory_entries);
    evidence("third sitting links to sitting %llu with prev_verified=%d", (unsigned long long)(sc->sitting - 1),
             (int)sc->prev_verified);
    check(sc->memory_entries == 6, "both writers' turns survive: no lost updates");

    /* The losing writer's journal file is still on disk. Whose head does it reach, and
     * does any sitting in the surviving chain claim it? */
    uint8_t rh[32];
    size_t rn = 0;
    char jp[512];
    snprintf(jp, sizeof jp, "%s/journal-sitting-%04llu.jsonl", SELF, (unsigned long long)(sc->sitting - 2));
    if (pchie_pet_journal_verify_file(jp, rh, &rn, &err)) {
        char hx[65], pa[65], pb[65];
        gs_hex32(rh, hx);
        gs_hex32(head_a, pa);
        gs_hex32(head_b, pb);
        evidence("%s is complete and self-consistent: it replays to writer A's final head %s...", jp, hx);
        evidence("writer A final head %.16s, writer B final head %.16s; the third sitting linked to B's chain only", pa, pb);
        evidence("no sitting record in the surviving chain names A's final head: A's sitting was forked away silently");
        check(memcmp(rh, head_a, 32) == 0 && memcmp(sc->prev_head, head_a, 32) != 0,
              "the losing writer's journal is orphaned: complete on disk, claimed by no sitting");
    }
    pchie_pet_session_close(&c);

    printf("[GATE2] %s (%d failures)\n", g_fail ? "FAIL" : "PASS", g_fail);
    return g_fail ? 1 : 0;
}
