# Acceptance gates: results

Crew N4, December 9, 2026. Gizmo's eight proposed acceptance gates (TensorBeing
engineering review, section 7) as executable batteries against main f5e2fb5, the exact
revision he reviewed. New test files only; no product code was touched. A gate that
fails on current code is a successful delivery: red is the honest result for several
of these, and a gate that cannot fail is worthless.

## Build and run

The batteries are not wired into the Makefile (that would be a build change, outside
this crew's pen). Build the libraries with `make`, then compile each battery with the
Makefile's own flags:

```
make
FLAGS="-Iinclude -Itools -Iexternal/bolt-pch-ie/include -Iexternal/bolt-pch-ie/src/ternary \
  -std=c11 -Wall -Wextra -Werror -O2 -ffp-contract=off -fno-fast-math -fno-builtin \
  -mfpmath=sse -msse2 -fopenmp"
for g in 1_crash_recovery 2_concurrent_ownership 3_journal_tampering 4_deterministic_replay \
         5_model_replacement 6_extended_operation 7_dream_provenance 8_resource_limits; do
  cc $FLAGS tests/test_gate$g.c build/libtensorpets.a build/libpchie_harness.a \
     -lm -lpthread -o build/test_gate$g
  ./build/test_gate$g
done
```

The three existing suites still pass (`make test`: test_pet_session,
test_pet_engine_setup, test_pet_verify_cache, all green).

## Verdicts

| Gate | Verdict |
| --- | --- |
| 1. Crash recovery | **FAIL** |
| 2. Concurrent ownership | **FAIL** |
| 3. Journal tampering | **FAIL** |
| 4. Deterministic replay | **PASS** |
| 5. Model replacement | **FAIL** |
| 6. Extended operation | **PASS** |
| 7. Dream provenance | **NOT-EXPRESSIBLE** |
| 8. Mobile resource limits | **NOT-EXPRESSIBLE** (memory half executed and passing) |

## Gate 1: Crash recovery... FAIL

Checkpoints C2A (sitting 2 post-load), C2B (post-emotion), C3 (post-turn) were built
for real, then the disk state a crash leaves at each stage boundary was reconstructed
file by file and the self reopened. Control (untouched C3) and P4 (stray temp files)
pass. The three real interruption points all fail, in both directions:

- P2 (crash after the pillar save, before the journal and sitting writes): the self
  loads with 4 memories and prev_verified=true, while the journal chain the sitting
  record names accounts for 2. The crashed turn's memories are adopted silently,
  with no sealed record anywhere on disk that they were ever remembered.
- P1 (crash between two pillar files): the recovered state is (4 memories, emotion
  unset), a combination no completed checkpoint ever had: (2, unset), (2, 42), (4, 42).
  Mixed generations, adopted silently.
- P3 (crash after the journal write, before the sitting write): the load refuses
  ("replays to 133 records and a different head than sitting.pchie names"). Safe
  direction, but a complete, consistent, newer checkpoint sits on disk and no API
  path can recover it.

This is Gizmo's H1 measured: the pillar files carry no generation binding and there
is no commit manifest. His recommended fix (generation checkpoints with a single
atomic commit manifest, previous generation retained) addresses all three points,
including P3, which a pillars-only fix would not.

## Gate 2: Concurrent ownership... FAIL

Two sessions hold the same self at once (the interleave is sequential in one process,
the mildest form of the race). The second writer is admitted without any refusal.
Both take a turn; a third sitting finds 4 memories where 6 were written: writer A's
turn is silently lost. Worse, A's journal file is still on disk, complete and
self-consistent (it replays to A's final head 0287ca83...), but no sitting record in
the surviving chain names that head, and the third sitting reports prev_verified=true
for the chain that replaced it. The fork is not just lossy, it is silent and the
survivor is certified. Gizmo's H2, measured.

## Gate 3: Journal tampering... FAIL

A real 26-record journal was edited class by class and handed to
pchie_pet_journal_verify_file. Caught: a payload digit (T1), a stated head (T2), an
appended garbage line (T6a), a duplicated last line (T6c), a deleted middle line (T7).
Not caught: the "what" description (T3), the "event" name (T4), the "seq" number
(T5), and junk appended to the last line after its closing brace (T6b). The first
three are Gizmo's H3 exactly: the verifier recomputes from kind and payload only and
never reads the human-readable fields. T6b is a fourth leniency in the same family:
the line parser searches for fields anywhere in the line, so arbitrary suffix
content on a record line is tolerated.

## Gate 4: Deterministic replay... PASS

The identical script (same pack, same persona, same two turns, same emotion write)
ran in two separate folders: identical journal head, identical canonical state text,
byte-identical journal files, sitting records, and memory pillars, and the journal
file replays from zeros to the run's head. Determinism holds in full.

## Gate 5: Model replacement... FAIL

The honest paths pass. An untouched pack is seated from the verify cache with its
hash matching the file (control). An outright replacement (new size, new mtime) is
refused by pchie_metacognate_system_trust_verified, and the sitting falls back to a
full verification that reports the replacement's own hash (stale).

The forged path fails completely. Pack B keeps pack A's header byte for byte but
carries different tensor bytes, with the file size unchanged and the mtime restored
to the nanosecond (the battery confirms via pchie_pack_file_stamp that both stamp
keys match the memo). Trust says yes. The sitting then seats pack B from the cache
under pack A's file hash and seals 5 VERIFY_REUSED records for a file that was never
verified... while a full verification of the very same file is refused ("pack stream
failed verification (generation or byte count)"). Gizmo's M3 was a warning about a
trust boundary; this is the boundary crossed end to end, with the journal itself
attesting to the reuse.

Identity change also fails: a different model (generation 144402325abfc6ce) seats
and loads over a self built under another (generation cc8633fdbb7b9175) with no
refusal, and pchie_pet_state carries no pack identity field, so no caller could
detect the change even if it wanted to. There is no surface on which an
"incompatible identity change" could be rejected.

## Gate 6: Extended operation... PASS

240 complete sittings in one process (open, seat, load, two turns, close), standing
in for a 72-hour lifecycle of sittings; the session API takes no clock, so cycles
stand in for hours. Every sitting after the first verifies its link. Resident memory
grows 444 KiB between sitting 40 and sitting 240 (a plateau, well inside the 8 MiB
slack), and closing returns the process near baseline. One long sitting of 2000 turns
grows at 176.1 bytes per record in the first half and 167.3 in the second: linear in
the record count, as designed (the journal is the sitting's memory), and released at
close. Note the battery measures memory, not the per-refresh journal rewrite cost
Gizmo flagged in section 6; that is a timing question and would be a ninth battery.

## Gate 7: Dream provenance... NOT-EXPRESSIBLE

There is nothing to test against. The pinned harness (external/bolt-pch-ie at
7dfa630686323c5588d3edbeab22455de3fd0a00) contains no dream code at all: no
pchie_c/dream.h, no dream entry point in any public header, and the pet layer
(pchie_c/pet_session.h) declares no dream call. The dream cycle Gizmo reviewed lives
in bolt-pch-ie main (8c0fc9f), which this repository does not pin. The battery is a
compiling scaffold that names the missing surface (a public dream entry point whose
outputs carry a provenance mark distinguishable from observed records in the journal
and the pillars) and fails loudly if a dream header ever becomes visible to the
build, so it cannot rot silently. Unblocking this gate is a pin decision, which
belongs to the cross-synchronization work, not to a test crew.

## Gate 8: Mobile resource limits... NOT-EXPRESSIBLE (memory half PASS)

Memory half, executed for real: the full session scenario runs in forked children
under RLIMIT_AS ceilings of +256 MiB, +32 MiB, and +4 MiB over the child's own
virtual size. The generous and mid ceilings complete the scenario; the tight ceiling
fails cleanly through the API (no signal), and the folder it leaves behind loads
into a chain that recomputes to its head. Graceful under memory pressure: PASS.

Battery and thermal halves have no surface: pchie_pet_engine_opts carries resident,
gpu, spec, twin, stream, prefix_kv, bare, reverify, legacy and three file paths, and
the session API takes no resource budget, so there is no battery, thermal, power, or
budget input a test could set and observe. The scaffold half of the battery names
the missing surface exactly: a resource budget input to the engine setup or the
session that the engine is required to honor.

## Beyond Gizmo's list

- Gate 5's forgery is stronger than M3 states: the cache file itself is not the weak
  point (it is checked against size, mtime, and header identity). The weak point is
  that header identity is all trust ever consults, and a header can be preserved
  while the body it vouches for is replaced. Any fix must make trust re-derive
  something from the body, or bind the memo to a body sample, not just better cache
  hygiene.
- Gate 1's P3 shows the persistence risk is bidirectional: the same missing manifest
  that lets mixed generations in (P1, P2) also strands a good checkpoint (P3). A fix
  should be judged against both directions.
- Gate 2's fork leaves forensic evidence the product never looks at: a complete,
  verifiable journal whose head no sitting claims. A recovery or audit tool could
  detect forks by scanning for exactly that, even before ownership lands.
- Gate 7 is blocked by the submodule pin, not by missing product work in this repo:
  the dream cycle exists upstream. Advancing the pin is a synchronization decision
  with its own review, and this gate becomes expressible the day it lands.
