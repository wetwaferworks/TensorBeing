/* Acceptance gate 1 (Gizmo review, section 7): CRASH RECOVERY.
 * "Interrupt every persistence stage and recover a consistent checkpoint."
 *
 * A turn persists in stages: the five pillar files (each replaced atomically), then the
 * sitting's journal file, then the sitting record that points at it. This battery builds
 * three real checkpoints of one self (C2A after sitting 2 loads, C2B after an emotion
 * write, C3 after a completed turn), then reconstructs, file by file, the exact disk
 * state a crash at each stage boundary would leave, and opens the self again.
 *
 * The gate's standard for every interruption point: opening the self either refuses, or
 * recovers EXACTLY one completed checkpoint, a state the on-disk journal chain accounts
 * for in full. Silently adopting a mixture of generations, or refusing a complete
 * checkpoint that is sitting on disk, fails the gate at that point.
 *
 * Expected on current code (Gizmo H1): the pillar files carry no generation binding and
 * there is no commit manifest, so P1 and P2 adopt mixed generations silently and P3
 * refuses a recoverable checkpoint. P4 (stray temp files) is expected to pass.
 * MIT License, (c) 2026 Jaydee Wetwork / Wet Wafer Works. */
#include "gate_support.h"
#include <stdarg.h>
#include <unistd.h>

static int g_fail = 0;
static void check(bool ok, const char *what) {
    printf("[GATE1] %-76s %s\n", what, ok ? "PASS" : "FAIL");
    if (!ok) ++g_fail;
}
static void evidence(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    printf("[GATE1]   evidence: ");
    vprintf(fmt, ap);
    printf("\n");
    va_end(ap);
}

#define WORK "gate1-work"
#define SELF WORK "/self"
static const char *PACK = WORK "/pack.nq2";
static const char *const SELF_FILES[] = {"personality.pchie", "preferences.pchie", "memory.pchie",
                                         "mood.pchie",      "emotion.pchie",     "sitting.pchie",
                                         "journal-sitting-0001.jsonl", "journal-sitting-0002.jsonl",
                                         "journal-sitting-0003.jsonl"};

static void path2(char *out, size_t cap, const char *dir, const char *name) { snprintf(out, cap, "%s/%s", dir, name); }

static bool snap(const char *dst) {
    gs_mkdir(dst);
    bool ok = true;
    for (size_t i = 0; i < sizeof SELF_FILES / sizeof SELF_FILES[0]; ++i) {
        char a[512], b[512];
        path2(a, sizeof a, SELF, SELF_FILES[i]);
        path2(b, sizeof b, dst, SELF_FILES[i]);
        if (gs_file_exists(a)) ok = gs_copy_file(a, b) && ok;
    }
    return ok;
}
static void wipe_self(void) {
    for (size_t i = 0; i < sizeof SELF_FILES / sizeof SELF_FILES[0]; ++i) {
        char a[512];
        path2(a, sizeof a, SELF, SELF_FILES[i]);
        remove(a);
    }
    /* interrupted writes can also leave these behind */
    static const char *const tmps[] = {"journal-sitting-0002.jsonl.tmp", "sitting.pchie.tmp", "memory.pchie.tmp"};
    for (size_t i = 0; i < sizeof tmps / sizeof tmps[0]; ++i) {
        char a[512];
        path2(a, sizeof a, SELF, tmps[i]);
        remove(a);
    }
}
static bool put(const char *src_dir, const char *name) {
    char a[512], b[512];
    path2(a, sizeof a, src_dir, name);
    path2(b, sizeof b, SELF, name);
    if (!gs_file_exists(a)) return true;
    return gs_copy_file(a, b);
}
static bool restore(const char *src_dir) {
    wipe_self();
    bool ok = true;
    for (size_t i = 0; i < sizeof SELF_FILES / sizeof SELF_FILES[0]; ++i) ok = put(src_dir, SELF_FILES[i]) && ok;
    return ok;
}

/* Open a fresh sitting on SELF and report what was recovered. Returns load success. */
static bool probe(size_t *mem, bool *emo3_set, uint8_t *emo3, bool *prev_verified, char *errbuf, size_t errcap) {
    static pchie_pet_session ps;
    pchie_err err;
    pchie_err_clear(&err);
    bool ok = gs_open_seated(&ps, PACK, &err) && pchie_pet_session_load_self(&ps, SELF, NULL, &err);
    if (errbuf) snprintf(errbuf, errcap, "%s", err.msg);
    if (ok) {
        const pchie_pet_state *st = pchie_pet_session_shown(&ps);
        *mem = st->memory_entries;
        *emo3_set = st->has_emotion[3];
        *emo3 = st->emotion[3];
        *prev_verified = st->prev_verified;
        ok = pchie_pet_session_verify(&ps);
        if (!ok && errbuf) snprintf(errbuf, errcap, "the recovered session's records do not recompute to its head");
    }
    pchie_pet_session_close(&ps);
    return ok;
}

int main(void) {
    gs_mkdir(WORK);
    wipe_self();
    check(gs_write_pack(PACK, 8, "w.weight", 3, NULL), "synthetic U8 pack written");
    pchie_err err;
    pchie_err_clear(&err);

    /* ---- build the checkpoints ---- */
    static pchie_pet_session s1;
    check(gs_open_seated(&s1, PACK, &err) && pchie_pet_session_load_self(&s1, SELF, "gate one persona", &err) &&
              pchie_pet_session_turn(&s1, PCHIE_IV_LEFT, "checkpoint alpha", NULL, &err),
          "sitting 1 completes a turn (checkpoint C1)");
    pchie_pet_session_close(&s1);
    check(snap(WORK "/c1"), "checkpoint C1 snapshotted");

    static pchie_pet_session s2;
    check(gs_open_seated(&s2, PACK, &err) && pchie_pet_session_load_self(&s2, SELF, NULL, &err), "sitting 2 loads");
    const pchie_pet_state *st = pchie_pet_session_shown(&s2);
    check(st->sitting == 2 && st->linked && st->prev_verified && st->memory_entries == 2,
          "sitting 2 is linked and verified, with sitting 1's two memories");
    check(snap(WORK "/c2a"), "checkpoint C2A snapshotted (post-load)");
    uint8_t emo[PCHIE_EMOTION_COUNT] = {0};
    emo[3] = 42;
    check(pchie_metacognate_system_update_emotion(&s2.sys, emo, &err) && pchie_pet_session_refresh(&s2, &err),
          "sitting 2 writes an emotion (a non-memory pillar changes)");
    check(snap(WORK "/c2b"), "checkpoint C2B snapshotted (post-emotion)");
    check(pchie_pet_session_turn(&s2, PCHIE_IV_LEFT, "crashed beta", NULL, &err), "sitting 2 completes a turn");
    st = pchie_pet_session_shown(&s2);
    check(st->memory_entries == 4 && st->has_emotion[3] && st->emotion[3] == 42, "checkpoint C3 state: 4 memories, emotion set");
    pchie_pet_session_close(&s2);
    check(snap(WORK "/c3"), "checkpoint C3 snapshotted (post-turn)");

    size_t mem = 0;
    bool emo3_set = false, pv = false;
    uint8_t emo3 = 0;
    char eb[PCHIE_ERR_CAP + 64] = "";

    /* ---- control: the untouched C3 state recovers as C3 ---- */
    check(restore(WORK "/c3") && probe(&mem, &emo3_set, &emo3, &pv, eb, sizeof eb) && mem == 4 && emo3_set && emo3 == 42 && pv,
          "control: an uninterrupted self recovers exactly checkpoint C3");

    /* ---- P2: crash after the pillar save, before the journal and sitting writes ----
     * Disk: pillars at C3, journal and sitting record still at C2B. The journal chain the
     * sitting record names accounts for 2 memories; the pillar files hold 4. */
    check(restore(WORK "/c3") && put(WORK "/c2b", "journal-sitting-0002.jsonl") && put(WORK "/c2b", "sitting.pchie"),
          "P2 disk state reconstructed (pillars C3, journal and sitting C2B)");
    {
        const bool loaded = probe(&mem, &emo3_set, &emo3, &pv, eb, sizeof eb);
        evidence("P2 recovered: loaded=%d memories=%zu prev_verified=%d (journal accounts for 2)", (int)loaded, mem, (int)pv);
        check(!loaded || mem == 2, "P2: crash after the pillar save recovers a journal-accounted checkpoint or refuses");
    }

    /* ---- P1: crash between two pillar files ----
     * Disk: memory at C3, emotion still at C2A, journal and sitting at C2B. No completed
     * checkpoint has (4 memories, emotion unset): C2A is (2, unset), C2B is (2, 42), C3
     * is (4, 42). */
    check(restore(WORK "/c3") && put(WORK "/c2a", "emotion.pchie") && put(WORK "/c2b", "journal-sitting-0002.jsonl") &&
              put(WORK "/c2b", "sitting.pchie"),
          "P1 disk state reconstructed (memory C3, emotion C2A, journal and sitting C2B)");
    {
        const bool loaded = probe(&mem, &emo3_set, &emo3, &pv, eb, sizeof eb);
        evidence("P1 recovered: loaded=%d memories=%zu emotion3=%s (checkpoints: (2,unset) (2,42) (4,42))", (int)loaded, mem,
                 emo3_set ? "42" : "unset");
        const bool one_checkpoint = (mem == 2 && !emo3_set) || (mem == 2 && emo3_set && emo3 == 42) ||
                                    (mem == 4 && emo3_set && emo3 == 42);
        check(!loaded || one_checkpoint, "P1: crash between pillar files recovers exactly one checkpoint or refuses");
    }

    /* ---- P3: crash after the journal write, before the sitting write ----
     * Disk: everything at C3 except the sitting record, still at C2B. A complete, newer
     * checkpoint is on disk; the gate asks that it be recovered. */
    check(restore(WORK "/c3") && put(WORK "/c2b", "sitting.pchie"), "P3 disk state reconstructed (all C3, sitting C2B)");
    {
        const bool loaded = probe(&mem, &emo3_set, &emo3, &pv, eb, sizeof eb);
        evidence("P3 recovered: loaded=%d error=%s", (int)loaded, loaded ? "(none)" : eb);
        check(loaded && mem == 4 && emo3_set && emo3 == 42 && pv,
              "P3: crash after the journal write still recovers the completed checkpoint");
    }

    /* ---- P4: interrupted writes leave stray temp files behind ---- */
    check(restore(WORK "/c3"), "P4 disk state reconstructed (clean C3)");
    {
        char p[512];
        path2(p, sizeof p, SELF, "journal-sitting-0002.jsonl.tmp");
        const bool t1 = gs_write_all(p, "partial journal", 15);
        path2(p, sizeof p, SELF, "sitting.pchie.tmp");
        const bool t2 = gs_write_all(p, "partial sitting", 15);
        path2(p, sizeof p, SELF, "memory.pchie.tmp");
        const bool t3 = gs_write_all(p, "partial pillar", 14);
        check(t1 && t2 && t3, "P4 stray temp files planted");
        const bool loaded = probe(&mem, &emo3_set, &emo3, &pv, eb, sizeof eb);
        check(loaded && mem == 4 && emo3_set && emo3 == 42 && pv, "P4: stray temp files are ignored; C3 recovers intact");
    }

    printf("[GATE1] %s (%d failures)\n", g_fail ? "FAIL" : "PASS", g_fail);
    return g_fail ? 1 : 0;
}
