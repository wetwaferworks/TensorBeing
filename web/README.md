# Tensor Pets: standalone browser edition

`tensor-pets.html` is the pet's face as one self-contained HTML file, with no build step and no
external requests. It is the earlier prototype: the pet, emotion panel, pillars and hash chain
journal are real in the page, and its chat replies are scripted and labelled as scripted. It can
load a `seat.json` written by `pchie_pet` to show a live seat off real weights.

Open it directly in a browser, or serve this folder (`python3 -m http.server 8000`) and open
`localhost:8000/tensor-pets.html`. The C pet layer and its build are described in the top-level README.
