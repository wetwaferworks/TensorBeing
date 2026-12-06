# Emotion from the model's own output: a proposed method

Status: proposal only. Nothing in this repository or in PCHIE computes the 34
emotion values from model output yet. JD and Elfie decide whether to build this,
change it, or pick something else. Written by Cortana, December 6, 2026.

## 1. What is fixed already

1.1 The EMOTION pillar holds 34 categories (Cowen et al.'s category set, as used by
Du et al., arXiv:2509.24298, and Lu et al., Nature Machine Intelligence). Each is a
byte, 0 to 255. Names and order come from `pchie_pillars_emotion_name`.

1.2 The harness already has the seam for it. A hemisphere's reading may carry a
34-value vector (`has_emotion`, `emotion[34]` on `pchie_rec_reading`). The harness
seals it as that side's contribution (journal event 16, EMOTION_CONTRIB) and
writes it into the pillar as proposals. A contribution is not a command: the values
stay PROPOSED until the model decides them.

1.3 What is missing is the derivation: how a reply turns into 34 numbers. That is
what this document proposes.

## 2. Requirements any method must meet

2.1 Stated and inspectable. Anyone can recompute the 34 numbers from logged inputs.
No hidden heuristics and no randomness.

2.2 It reads the model, not the person. The numbers come from the model's own
computation on its own reply, not from scoring the user's words.

2.3 It is deterministic. The same pack, prompt and thread count give the same bytes,
like the reply itself (greedy decoding, fixed summation order).

2.4 It fits the slow pet. On the workstation CPU a Glimmer U4 token costs about
17 s and a prefill position about 2.7 s. The method may add tens of seconds per
exchange, not minutes.

2.5 It is journaled. The probe text, the token ids read, the raw values and the
final bytes are all sealed, so the journal shows how each byte was made.

## 3. Proposed method: a fixed probe read off the next-token distribution

3.1 After the pet replies, the adapter extends the same context (the chat plus the
reply) with one fixed probe turn, for example:

    <|start|>user<|message|>One word: how does that leave you feeling?<|eot|>
    <|start|>assistant to=user<|message|>I feel

3.2 One extra prefill over the probe (about 15 positions, roughly 40 s on this CPU)
gives the model's next-token distribution. No tokens are generated.

3.3 For each category c, take the token id t(c) of the first token of " " + the
lower-case category word (for example " joy", " calm"). Read its log-probability
lp(c) from the distribution.

3.4 Map to a byte with a stated scale, relative to the strongest category:

    v(c) = round(255 * exp(lp(c) - max over all c of lp(c)))

The strongest category is 255. A category 1/e as likely is 94, one 1/100 as likely
is 3. The formula is two lines and can be recomputed from the logged lp values.

3.5 The vector goes up as the left hemisphere's contribution (event 16) and lands
as 34 proposals. Whether and when the model accepts them stays the pillar's own
rule; this method does not decide anything.

## 4. Known limits, stated plainly

4.1 First-token collisions. Several categories share a first token or are two
words (Aesthetic Appreciation, Empathic Pain, Sexual Desire). The adapter must
publish the 34-row table of (category, probe word, token id) and list any
collisions. Colliding categories get the same value until a multi-token read is
affordable.

4.2 The probe word list is a choice. "calm" or "calmness", "fear" or "afraid" give
different numbers. The table in 4.1 fixes the choice and is versioned.

4.3 This measures what the model would say it feels in one word, at that moment.
It is not a measurement of any inner state, and the app should say so.

4.4 One snapshot per exchange. Integration over time (for example
new = old + (v - old) / 4) is a separate decision and is not part of this
proposal.

## 5. What it needs to be built

5.1 An engine mode in NTSE's `nq2_glimmer_infer` that prints the log-probabilities
of a given list of token ids after a prefill (today it prints only the top five).
That is an NTSE change, Elfie's tree, and needs her go.

5.2 The PCHIE Glimmer adapter (`src/harness/glimmer_process.c`) runs the probe after
the reply, fills `has_emotion` and `emotion[34]`, and logs the table version and the
raw values.

5.3 The app already shows whatever the seat's EMOTION pillar holds, so no app
change is needed beyond a line naming the method and its limits.

## 6. Alternatives considered

6.1 Score the reply's words with an emotion word list. Cheap, but it measures
vocabulary, not the model, and fails requirement 2.2.

6.2 Project a hidden state onto 34 learned directions, the approach closest to the
Du et al. and Lu et al. papers. The most faithful option, but it needs a labelled
calibration set and a fitting step. A good later stage once the probe in section 3
has shown what the numbers look like.

6.3 Ask the model to write out 34 numbers. About 100 or more generated tokens per
exchange (around half an hour on this CPU) and easy to drift. Rejected for cost.

## 7. Decisions for JD and Elfie

7.1 Build the probe method in section 3, change it, or choose another.
7.2 Approve the probe text and the 34-word table (section 4.1).
7.3 Approve the scale in 3.4, or name another.
7.4 Decide whether values integrate over time (4.4), and how.