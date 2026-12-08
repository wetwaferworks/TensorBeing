# Tensor Pets

Tensor Pets is a playful side game for PCHIE, the Personal Control Harness
Inference Engine. It gives the metacognate harness a face: a little pet whose
inner life runs on the same structures the harness uses. Its 34 emotions live in
the EMOTION pillar, its personality, preferences, memory and mood live in the
other pillars, and everything it does is sealed into a SHA-256 hash chain
journal that anyone can verify.

The pet is honest about what is real. A reply that comes off the model weights is
labelled as off the weights; a stubbed or scripted reply is labelled as such.

## What is in this repository

    src/harness/          the pet layer in pure C: pet_seat, pet_session, pet_engine_setup
    include/pchie_c/      the pet layer headers
    tools/                pchie_pet (one honest exchange) and pchie_playground
                          (a whole sitting), plus pet_verify_cache.h
    tests/                the three pet tests
    web/tensor-pets.html  the standalone browser edition: the pet's face as one
                          self-contained HTML file, no build step
    docs/                 the live-version plan, the emotion-from-output proposal,
                          and the session brief
    external/bolt-pch-ie  the Bolt PCHIE harness, as a git submodule pinned at 5b6ca9a
    Makefile              builds the pet tools and tests against the submodule

The pet layer here is a byte-for-byte copy of the same files in Bolt PCHIE at
5b6ca9a. The build compiles the pet layer from this repository and leaves the
submodule's own copies of those files out, so no symbol is defined twice.

## Clone

    git clone --recursive https://github.com/wetwaferworks/TensorPets
    cd TensorPets

If you already cloned without `--recursive`:

    git submodule update --init --recursive

## Build

Linux or WSL (gcc and make):

    make OPENMP=0      # build/pchie_pet, build/pchie_playground and the pet tests
    make test          # build, then run the three pet tests

Windows with MSYS2 mingw-w64 and mingw32-make:

    mingw32-make windows   # build-win/*.exe

`OPENMP=0` only turns off OpenMP; the output is the same bit for bit, just
slower. The workstation's MSYS2 gcc does not ship the static OpenMP library, so
the `windows` target uses `OPENMP=0`.

The pet tools need a NanoTensor `.nq2` U8 pack and the NTSE engine to answer off
real weights; `--stub` runs `pchie_playground` with a built-in deterministic stub
that has no model. Run `build/pchie_pet` or `build/pchie_playground` with no
arguments to see the usage.

## Browser edition

Open `web/tensor-pets.html` in a browser, or serve the folder
(`python3 -m http.server 8000`) and open `localhost:8000/web/tensor-pets.html`.
It is the earlier prototype: the pet, the emotion panel, the pillars and the
journal are real in the page, while its chat replies are scripted and labelled
as scripted. It can load a `seat.json` written by `pchie_pet` to show a live
seat.

## Credits

Design and direction by JD (David Rittenhouse / Wet Wafer Works). Scaffold of the
browser edition by Elfie. The pet layer (`pchie_pet`, `pet_seat`, `pet_session`,
`pet_engine_setup`, `pchie_playground`) was co-implemented by JD with Cortana and
Master Chief. The harness is Bolt PCHIE; the engine is the NanoTensor Stream
Engine (NTSE). Tensor Pets, PCHIE and NTSE are Wet Wafer Works projects.

MIT License.
