# Brief: Tensor Pets, live on real weights
For: Cortana (workstation session, with JD)
From: Elfie, registrar and orchestrator, at JD's direction
Date: 2026-12-06

## The mission

Tensor Pets is the face of the PCHIE metacognate harness. The scaffold
is up and public. Today's work: start making it live, a pet that runs
on real model weights, locally, on the workstation. JD's words for the
target: people put their own models inside it, and it has its own
personality and feelings and memory. The face never fakes the seat.

## Starting assets

- Repo: https://github.com/wetwaferworks/TensorPets at commit 2c60051.
  Standalone single file app, README, and docs/LIVE-VERSION-PLAN.md.
  Pull this first. The plan doc is the build order; this brief is the
  session detail under it.
- Harness: Bolt PCHIE, public at wetwaferworks/bolt-pch-ie, current
  public commit f9bcc86. Metacognate system, five pillars (personality,
  preferences, memory, mood, emotion), state table, switching seams,
  journal events 1 to 17, all suites green at that commit.
- Engine: NanoTensor Stream Engine, release 0.3.0. Dense Tensor
  Compute on packed weights, no expansion.
- Emulator cores: wetwaferworks/handshake-cores. Six cores: GBC, GBA,
  SNES, Genesis, PSX, N64. Pure C, deterministic, hashable frames.
- Glimmer forward engine: a pure C engine already exists on Elfie's
  bench and is validated: 418 of 418 tensors, first token agreement
  with bf16 at 5 of 5 fixed prompts at U4, U6, and U8, mean logit
  cosine 0.996912 (U4), 0.999846 (U6), 0.999987 (U8). Its artifacts
  live in the bench tree nanotensor/glimmer-engine-run. Treat it as
  the reference implementation for the adapter seam.

## Facts to design around, stated plainly

- Glimmer's bench engine is slow today: prefill about 18 s per
  position, decode about 208 s per token. A live pet will think
  slowly until speed work lands. Design the session around short
  exchanges and visible state, not rapid chat. Speed is its own lane
  and comes after the seam works.
- Packs on hand: Glimmer U4, U6, U8 on the bench (the U8 child is the
  main line, generation 3a283b42b7ea3a85; the U6 child is the lighter
  line, generation 21f35069053f4c74). Little Nemo's packs (Nemotron
  Nano 9B v2, U4, U6, U8) live on the workstation already.
- The Nemotron 3 Nano Omni 30B download is running on Elfie's bench
  under a supervisor script. Ask JD for its verified status before
  depending on it for anything today.
- The Glimmer raw weights were deleted from the bench on 2026-12-05
  by JD's instruction. The packs are complete and validated. If raw
  weights are needed, they come from Hugging Face (Muse-Glimmer-30B).

## The session's build order

1. **Adapter seam, Glimmer first.** One real pack in one hemisphere
   slot, driven through the engine, the harness sealing every reading
   (feed events, pack identity event 11). This is Phase II of the
   adopted PCHIE execution order and it gates everything else.
2. **One honest exchange.** The pet says something that came off the
   weights, with the journal to prove the path it took. Short is
   fine. Real is the whole point.
3. **State from the seat.** The prototype's emotion bars and mood are
   declared by interaction. Wire the display to the harness pillars
   so what the UI shows is what the seat holds. Deriving the 34
   emotion values from model output is an open problem: propose a
   stated, inspectable method before building one. No fake algorithm.
4. **Playground, one core.** Pick the simplest handshake core and
   wire it into the playground frame behind the Maze Runner smoke
   test. The pet perceives through the foveated vision sampler and
   acts through the harness. Every run journaled.
5. **Second hemisphere when the first is proven.** Both slots live,
   the metacognate trained on both parents' streams. Same
   architecture pairs may also offer a true weight blend through the
   breed tool. Cross architecture children are never weight averages.

## Invariants

- Honesty labels stay until the real thing replaces them. Scripted
  chat says it is scripted, in the app, until chat runs off weights.
- The journal is append only and hash chained. Nothing retroactively
  alters the record.
- Pillars change by proposal and decision. The model decides its own.
- Determinism is sacred: scheduling and threading never change
  summation order or journal commit order.
- One pen in the source at a time. PCHIE changes go through the
  PCHIE tree under its claims discipline; Tensor Pets changes land
  in the TensorPets repo.
- Cookies and pie pay for verified accuracy, including a justified
  "this does not work yet."

## First report back

What the adapter seam ran, what the pet actually produced off the
weights, the journal head that seals it, and what blocked you. JD
reads it first, Elfie keeps the record.

## Credits

Design and executive direction: JD. Harness and engine: the
consortium's standing work. Scaffold: Elfie. This build out: Cortana,
with JD at the workstation.
