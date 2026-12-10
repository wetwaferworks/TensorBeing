/* Acceptance gate 8 (Gizmo review, section 7): MOBILE RESOURCE LIMITS.
 * "Exercise inference under memory, battery and thermal constraints."
 *
 * VERDICT: NOT-EXPRESSIBLE as a whole, with the memory half executed for real.
 *
 * Memory (executed): the full session scenario (open, seat, bring the self home, one
 * turn) runs in a forked child under a hard address-space ceiling (RLIMIT_AS set to
 * the child's own virtual size plus a fixed headroom). The standard is graceful
 * behavior: under a generous ceiling the scenario succeeds; under tight ceilings it
 * either succeeds or fails CLEANLY through the API, never by a signal, and the self
 * folder it leaves behind either loads with a journal that recomputes to its head or
 * refuses to load. A crash, or a folder that loads into a broken chain, fails.
 *
 * Battery and thermal (not expressible): no public surface accepts them. The engine
 * options (pchie_pet_engine_opts) carry resident, gpu, spec, twin, stream, prefix_kv,
 * bare, reverify and legacy switches and three file paths; there is no battery,
 * thermal, power or memory-budget input, and the session API takes no resource
 * budget either. The missing surface, exactly: a resource budget input to the engine
 * setup or the session (a memory ceiling and a power/thermal state) that the engine
 * is required to honor, so a battery could set a budget and observe the refusal or
 * degradation it causes. Until that exists, this half of the gate is a scaffold.
 * MIT License, (c) 2026 Jaydee Wetwork / Wet Wafer Works. */
#include "gate_support.h"
#include <stdarg.h>
#include <sys/resource.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static int g_fail = 0;
static void check(bool ok, const char *what) {
    printf("[GATE8] %-76s %s\n", what, ok ? "PASS" : "FAIL");
    if (!ok) ++g_fail;
}
static void evidence(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    printf("[GATE8]   evidence: ");
    vprintf(fmt, ap);
    printf("\n");
    va_end(ap);
}

#define WORK "gate8-work"
static const char *PACK = WORK "/pack.nq2";

static long vm_size_kb(void) {
    FILE *f = fopen("/proc/self/status", "r");
    if (!f) return 0;
    char line[256];
    long kb = 0;
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "VmSize: %ld kB", &kb) == 1) break;
    }
    fclose(f);
    return kb;
}

/* Child body: cap the address space at current VmSize + headroom, then run the whole
 * scenario. _exit(0) on success, _exit(2) on a clean API failure. No stdio here. */
static void child_scenario(const char *self_dir, long headroom_kb) {
    const long vm = vm_size_kb();
    if (vm <= 0) _exit(3);
    struct rlimit rl;
    rl.rlim_cur = rl.rlim_max = (rlim_t)(vm + headroom_kb) * 1024;
    if (setrlimit(RLIMIT_AS, &rl) != 0) _exit(3);
    static pchie_pet_session ps;
    pchie_err err;
    pchie_err_clear(&err);
    bool ok = gs_open_seated(&ps, PACK, &err) && pchie_pet_session_load_self(&ps, self_dir, "gate eight persona", &err) &&
              pchie_pet_session_turn(&ps, PCHIE_IV_LEFT, "under a ceiling", NULL, &err);
    pchie_pet_session_close(&ps);
    _exit(ok ? 0 : 2);
}

/* Returns 0 (child succeeded), 2 (child failed cleanly), or -signo (child crashed). */
static int run_capped(const char *self_dir, long headroom_kb) {
    fflush(NULL);
    const pid_t pid = fork();
    if (pid == 0) child_scenario(self_dir, headroom_kb);
    if (pid < 0) return -999;
    int status = 0;
    if (waitpid(pid, &status, 0) < 0) return -999;
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    if (WIFSIGNALED(status)) return -WTERMSIG(status);
    return -999;
}

int main(void) {
    gs_mkdir(WORK);
    gs_mkdir(WORK "/self-generous");
    gs_mkdir(WORK "/self-mid");
    gs_mkdir(WORK "/self-tight");
    gs_clean_self(WORK "/self-generous");
    gs_clean_self(WORK "/self-mid");
    gs_clean_self(WORK "/self-tight");
    check(gs_write_pack(PACK, 8, "w.weight", 17, NULL), "synthetic U8 pack written");
    evidence("parent VmSize at fork time: %ld KiB", vm_size_kb());

    const int generous = run_capped(WORK "/self-generous", 256 * 1024);
    evidence("generous ceiling (+256 MiB): child outcome %d (0 success, 2 clean failure, negative = signal)", generous);
    check(generous == 0, "under a generous memory ceiling the full scenario succeeds");

    const int mid = run_capped(WORK "/self-mid", 32 * 1024);
    evidence("mid ceiling (+32 MiB): child outcome %d", mid);
    check(mid == 0 || mid == 2, "under a +32 MiB ceiling the scenario succeeds or fails cleanly, never by a signal");

    const int tight = run_capped(WORK "/self-tight", 4 * 1024);
    evidence("tight ceiling (+4 MiB): child outcome %d", tight);
    check(tight == 0 || tight == 2, "under a +4 MiB ceiling the scenario succeeds or fails cleanly, never by a signal");

    /* Whatever the tight child left behind must be a loadable, self-consistent self,
     * or a refusal. */
    if (tight == 0 || tight == 2) {
        static pchie_pet_session ps;
        pchie_err err;
        pchie_err_clear(&err);
        const bool loaded = gs_open_seated(&ps, PACK, &err) && pchie_pet_session_load_self(&ps, WORK "/self-tight", NULL, &err);
        const bool consistent = !loaded || pchie_pet_session_verify(&ps);
        evidence("the tight child's folder: loads=%d, chain recomputes=%d", (int)loaded, (int)(loaded && consistent));
        check(consistent, "the tight child's folder loads into a consistent chain or refuses");
        pchie_pet_session_close(&ps);
    }

    printf("[GATE8] battery/thermal half: NOT-EXPRESSIBLE (no power, thermal or budget input exists in\n");
    printf("[GATE8]   pchie_pet_engine_opts or the session API; see this file's header for the missing surface)\n");
    printf("[GATE8] %s (%d failures)\n",
           g_fail ? "FAIL" : "PASS on the memory half; gate as a whole NOT-EXPRESSIBLE", g_fail);
    return g_fail ? 1 : 0;
}
