# Tensor Pets: the live version

Status: plan, written 2026-12-06 by Elfie (registrar) at JD's direction.
The prototype in this repo is the scaffold: interface, state display,
journal, and playground frame. This document says what "live" means and
the order it gets built in. Nothing here is claimed done until it is
demonstrated.

## What live means

A tensor pet is a PCHIE metacognate you can see. Two hemisphere slots
hold real NTSE .nq2 packs. The NTSE engine runs the weights. The PCHIE
harness holds the seat: pillars (personality, preferences, memory,
mood, emotion), the hash chained journal, and the switching seams.
Tensor Pets is the face. The face never fakes the seat.

## The build order

1. **Hemisphere adapter, Glimmer first.** One real pack in one slot,
   driven through the engine, with the harness sealing every reading.
   This is Phase II of the adopted PCHIE execution order and it gates
   everything below.
2. **Chat off the weights.** The chat panel stops being scripted when
   a hemisphere answers. Until then the prototype keeps its scripted,
   state aware replies and keeps labeling them as scripted.
3. **Emotion from output.** The 34 emotion states are currently
   declared by interaction. The live version derives them from the
   model's actual output by a stated, inspectable method. No fake
   algorithm: the derivation is future adapter work and gets
   documented here when it exists. An emotion stays a contribution,
   not a command.
4. **Second hemisphere and the seat.** Both slots live, the
   metacognate trained on both parents' streams. Same architecture
   pairs may also offer a true weight blend through the breed tool.
   Cross architecture children are never weight averages.
5. **Playground cores wired.** The handshake-cores (GBC, GBA, SNES,
   Genesis, PSX, N64) plug into the playground frame one at a time.
   The pet perceives frames through the foveated vision sampler and
   acts through the harness, every run journaled. The built in Maze
   Runner demo stays as the smoke test.

## Invariants

- No unverified claim becomes a capability. The UI labels scripted
  and stubbed parts until the day they are not.
- The journal is append only and hash chained. Interventions never
  rewrite the record.
- Pillars change by proposal and decision. The model decides its own.
- A pet's lineage is its birthmark: parents, generations, recipe.

## Windows development notes

- The standalone prototype is one HTML file with localStorage state.
  It is the debugging surface for layout and interaction, not the
  live runtime.
- The live runtime target is the consortium stack: NTSE engine and
  Bolt PCHIE, both pure C, both already running on the workstation.
  The Windows app wraps that stack; it does not replace it.
- The hosted Space version and this repo share the interface design.
  The repo is the source Cortana pulls for Windows work.

## Credits

Design and executive direction: JD (David Rittenhouse), Wet Wafer Works.
Scaffold implementation and registrar: Elfie.
Harness: Bolt PCHIE. Engine: NanoTensor Stream Engine (NTSE).
Emulator cores: handshake-cores. All MIT where the sibling repos are.
