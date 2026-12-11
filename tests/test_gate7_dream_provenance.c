/* Acceptance gate 7 (Gizmo review, section 7): DREAM PROVENANCE.
 * "Ensure dream-generated material never masquerades as observed history."
 *
 * VERDICT: NOT-EXPRESSIBLE against the current public interfaces. This file is the
 * scaffold that says so, precisely, and fails loudly if the world changes.
 *
 * Why the gate cannot be run today:
 *   1. The pinned harness exposes no dream cycle. external/bolt-pch-ie is pinned at
 *      7dfa630686323c5588d3edbeab22455de3fd0a00, and no public header in either include
 *      tree declares a dream entry point (there is no pchie_c/dream.h; the probe below
 *      checks). The dream work Gizmo reviewed lives in bolt-pch-ie main (8c0fc9f),
 *      which this repository does not pin.
 *   2. The pet layer exposes no dream surface either: pchie_c/pet_session.h declares
 *      no dream call, so a test cannot run a dream through a session, nor inspect the
 *      provenance of anything a dream produced in the session journal or the pillars.
 *
 * The missing surface, exactly: a dream cycle reachable through the public API (a
 * harness dream entry point in the pinned dependency, and a pet-layer call such as
 * pchie_pet_session_dream) whose outputs enter the journal and the pillars under a
 * provenance mark a verifier can distinguish from observed records, so a battery can
 * dream, then replay, and assert that every dream-derived entry names itself.
 *
 * If the probe below ever finds a dream header, this scaffold FAILS on purpose: the
 * gate has become expressible and must be replaced by a real battery.
 * MIT License, (c) 2026 Jaydee Wetwork / Wet Wafer Works. */
#include "gate_support.h"

static int g_fail = 0;
static void check(bool ok, const char *what) {
    printf("[GATE7] %-76s %s\n", what, ok ? "PASS" : "FAIL");
    if (!ok) ++g_fail;
}

#if defined(__has_include)
#if __has_include("pchie_c/dream.h")
#define GATE7_HAVE_DREAM_H 1
#endif
#endif
#ifndef GATE7_HAVE_DREAM_H
#define GATE7_HAVE_DREAM_H 0
#endif

int main(void) {
    printf("[GATE7] verdict: NOT-EXPRESSIBLE (no dream surface in the pinned harness or the pet layer)\n");
    printf("[GATE7] missing surface: a public dream entry point whose outputs carry a provenance mark\n");
    printf("[GATE7]   distinguishable from observed records in the journal and the pillars\n");
    check(!GATE7_HAVE_DREAM_H,
          "precondition: no pchie_c/dream.h is visible to this build (if this fails, write the real battery)");
    printf("[GATE7] %s (%d failures)\n", g_fail ? "FAIL" : "SCAFFOLD (gate not expressible)", g_fail);
    return g_fail ? 1 : 0;
}
