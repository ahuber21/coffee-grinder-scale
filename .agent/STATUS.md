# Status

*Last updated: 2026-12-28 -- network dose requests are started or refused
(AR-085): accepted in IDLE and SCREENSAVER, otherwise "device busy" (HTTP 409,
or a `/ws` error), also during an OTA flash. Host tests (51) and firmware build
pass; flashed over WiFi, live settings and model parameters unchanged, backup in
`.agent/backups/`. No dose request was sent to the device, so neither path has
run on hardware yet. Next: see both work with the voice assistant's first
requests.*

*Last updated: 2026-12-08 -- fixed the landing learner's truncated training
shift, which left doses about 0.045g high, and the recording of failed grinds
and `completed_at` (AR-084). Next: re-check the landing bias after about 30
shots (before: mean +0.043g, sd 0.106g, 54% within 0.1g).*

*Last updated: 2026-10-22 (later) -- removed top-up entirely (AR-083): the
grinder is single-shot, the margins/min-gap/top-up-timeout settings and the
pre-session offset target are gone, `DosingModelState` is v4 (rate and coast
migrated from the old blob), and the Model page now charts the rate, coast and
per-mode landing-learner parameters per session from the new
`v2.model_snapshots` table. Host tests (41), firmware build, SPA build and the
display golden check pass; firmware and SPA are flashed; not yet seen on a
real grind. Migration `006_model_snapshots.sql` still has to be applied
(until then the device's snapshot POSTs fail harmlessly and the Model page
shows live values only). Rollback: tag `topup-final` plus
`.agent/backups/`.*

*Last updated: 2026-10-22 -- promoted the landing learner: both top-up margins
set to 0 on the device, so the main grind now aims at the real target and
topup only cleans up undershoots. Decided on 53 sessions: landing rms 0.106g
vs 0.097g final with topup, about equal, with fewer large overshoots. Before
the switch the device state was backed up with the new `GET /api/boot_backup`
(`.agent/backups/`); to restore topup behaviour set both margins back to 0.5.
The device had been running firmware without the AR-082 rate fix (saturated
rate precision) until this flash, so the rate model starts adapting now: the
margin change and the AR-082 change land together. `min_topup_grams` stays
0.08. Next: re-run the landing/final comparison after about 30 shots.*

*Last updated: 2026-10-13 (later) -- fixed the main-grind rate model
(AR-082): its precision grew per sample, so the persisted rate showed
0.9645 +/- 0.00002 from 1.25M "sessions" and could not adapt. Sessions are
now single observations with a 30-session window. Host tests and the
firmware build pass; not flashed yet.*

*Last updated: 2026-10-13 -- found why History showed almost no landing
data: PostgREST's schema cache was never reloaded after migration 005, so
landing PATCHes were rejected until the DB host rebooted on 10-12. The 37
missing sessions were backfilled from events; the learner's on-device
training was unaffected. Over all 46 sessions since the deploy, settled
landing vs the offset target is +0.03g mean, sd 0.15g, so the learner has
not visibly improved on the baseline yet. The learner's own session count is
still only visible on the serial `LAND` line. See AR-081.*

*Last updated: 2026-10-05 (audit) -- whole-tree maintainability audit.
Firmware: `DosingTask`'s 360-line loop split into per-concern handlers;
`DisplayTask`, `ScaleTask`, `InputTask` and `TelemetryTask` restructured;
every setting is now described once in `lib/Messaging/SettingsSchema.h`
(NVS, live writes and the WS JSON all loop over it; the `SettingsFieldId`
enum is gone) with host tests for its invariants; the persisted
`TopupModelV1` struct is `DosingModelState`; three settings nothing read
(`min_topup_runtime_ms`, `min_topup_interval_ms`,
`rate_calculation_percentage`) were removed end to end; ADS1232 driver
defects fixed (uninitialized `tareRaw`/gain pins, double-modified ring
index, zero ring size). Webapp: shared chart theme/stats helpers, settings
rows that read their own value, History split into components, the missing
`tare_debug`/`landing` message types added. Display changes are proven
pixel-identical by `tools/display_sim/check_golden.sh`. Comments follow the
style guide and carry no ticket references. Verified: 42 host tests,
firmware build, webapp typecheck/build, golden frames; the SPA was not
viewed in a browser. Known open items: `RAW_SAMPLE` is plumbed end to end
but never emitted, and API doses are recorded as `single`.*

*Last updated: 2026-10-05 -- built the landing learner (AR-081): an
on-device `LandingLearner` that shifts the main-grind stop by its
predicted landing excess (clamped to +-500ms around the unlearned stop),
trained only on settled weights, persisted as its own NVS blob, with
three Settings-page knobs. Topup and the 0.5g margin are untouched.
OTA-deployed (firmware and SPA); logging migration
`design/db-schema/005_landing_stats.sql` applied. Promotion
bar, margin 0 and topup removal are deferred to later sessions. See AR-081.*

*Last updated: 2026-09-16 (latest) — coupling/code-smell sweep of the
firmware tree (comment style was already covered in an earlier pass)
found `button_debounce_ms` was a fully wired-but-dead setting: validated,
persisted, broadcast, writable, and its own "Button debounce" control in
the webapp Settings page, but `InputTask.cpp` never read it -- only the
separate `button_min_hold_ms` did anything. Fixed by wiring it in as an
edge-to-edge debounce gate in `InputTask.cpp`, ahead of the existing
hold-time check (`g_min_hold_ms`, unchanged). Firmware builds clean;
OTA-deployed. Not yet confirmed against the real buttons. See AR-080 in
`ARS.md`.*

*Last updated: 2026-09-16 (earlier) — owner asked for two new Settings-page
knobs, "pixel density" and "gravity", to tune the falling-clumps animation
(GRINDING family + OTA_UPDATE) without reflashing. Added
`display_clump_density`/`display_clump_gravity` through the full settings
pipeline (NVS, NetworkTask WS field/JSON, a new `g_settings_mailbox_display`
-- Display task had no settings subscription at all before this) plus a
Settings page panel with debounced sliders. DisplayTask's clump array is
now a fixed 42-slot pool (was a compile-time 14); density picks how many
are active, gravity scales fall speed, both re-read once per ~16ms display
frame so a drag reaches the real screen in about a frame. Verified with a
scratch host-side harness sweeping both knobs (clump count and fall
distance both track correctly and independently); firmware + native tests
+ webapp typecheck all pass. OTA-deployed (firmware and the LittleFS SPA
image both), not yet visually confirmed by the owner. See AR-079.*

*Last updated: 2026-09-16 (even later) — owner reported "still
substantial flicker" after AR-077. Root cause: `drawGrindingBlock`
(current weight/target/time text) was blanking its whole field with a
full-width `fillRect` before every single redraw, then printing
transparent-background text on top -- and at GRINDING's ~500Hz scale
sample rate this blank-then-redraw pair fired on nearly every frame the
weight ticked up, not just the ~14fps clump animation. Fixed to
overwrite in place with an opaque text background whenever the redraw
is a plain value tick (no animation tick due, pile boundary not
currently inside that field's rows) -- safe because every field here is
anchored so a wider redraw always fully covers the narrower one it
replaces (current weight via AR-077's running-max filter, restricted to
GRINDING specifically since only that mode guarantees non-shrinking
width). Verified pixel-identical against the original across
`tools/display_sim`'s full scripted scenario (0/384 dose frames differ)
and a temporary instrumentation pass showed 29% fewer pixels repainted
during the scripted GRINDING segment -- neither is a direct flicker
measurement, since the offline framebuffer only captures completed
frames, not SPI transfer timing. OTA-deployed; needs the owner watching
the real device to confirm the flicker is actually gone. See AR-078.*

*Last updated: 2026-09-16 (later still) — two follow-ups from watching
AR-076's simulator captures (AR-077): removed the top progress bar
(redundant with the pile fill + falling clumps, all three showing the
same `frac`), and GRINDING now displays a smoothed running-max weight
(outlier-bounded, same plausibility check as `MainGrindModel::addSample`)
instead of the real noisy reading -- display-only, no control-loop
change. TOPUP/STOPPING/FINALIZE still show the real, unfiltered reading
on purpose. OTA-deployed. See AR-077.*

*Last updated: 2026-09-16 (later same day) — added `tools/display_sim`
(AR-076): `DisplayTask.cpp`'s real rendering code now also compiles
host-side (no ESP32, no physical panel) against an in-memory framebuffer
reusing the real Adafruit_GFX font, so a display change can be reviewed
as an actual animation instead of reasoned about blind. Paid for itself
immediately: reviewing the first capture (AR-075's falling-clumps
animation) caught two real bugs -- a falling clump showing through the
OTA percent text (transparent-background print, fixed like GRINDING's
fields already are), and the OTA pile growing visible "growth ring"
stripes since its color shifts with percent but only the newly-grown
band ever got repainted (fixed with a re-flood-whole-pile option, OTA
only). Published as an artifact for the owner to watch. See AR-076.*

*Last updated: 2026-09-16 — AR-074: a 9.5g dose landed at 10.4g. Fully
diagnosed from persisted `sessions`/`events`/`tare_debug` data alone: one
TOPUP pulse (bucket 2) overshot its own 0.255g aim by 4.5x, commanded at
an outlier 1335ms duration versus ~650-680ms for neighboring buckets --
a genuine (self-correcting) drift in the learned per-bucket LUT, not a
logic bug. The live WS listener that would have shown this directly via
AR-073's `sendLog()` diagnostics was in a network-unreachable gap for
exactly this session, which is what actually prompted the fix: those
diagnostics were never persisted anywhere. `v2.events` now has five new
columns (`004_stop_diagnostics.sql`) — `stop_reason`/`weight_estimate_g`
on MAIN_GRIND rows, `topup_bucket`/`topup_aim_weight_g`/
`topup_commanded_duration_ms` on TOPUP rows — so any future anomaly is
diagnosable from the database alone, no live listener required. Verified
via a synthetic PostgREST round-trip with this incident's real numbers;
firmware OTA-deployed, 23/23 native tests pass, not yet confirmed
against a live real dose. See AR-074 in `ARS.md` for full detail.*

*Last updated: 2026-09-14 (later same day) — AR-073, the long-standing
~0.3g dosing gap vs. an independent reference scale, is probably fixed.
Root cause: repeated dev/test sessions across this project's history
had been slowly corrupting the persisted `MainGrindModel` grind-rate
estimate; a batch of fake-calibration-weight test doses run to try to
repro AR-073 made this acute and visible live (`rate_hat_g_s` dropped
0.9596 -> 0.3759 across 5 sessions), got caught via new diagnostic log
lines, restored to the pre-test value (verified persisted across a
reboot), and two real coffee doses right after landed within the
owner's reference-scale accuracy (18g target -> 17.9g, 9.5g -> 9.5g) --
first time since AR-073 was opened. Also hardened: `addSample()` no
longer gets permanently stuck after one implausible jump (accepts a
step change past 500ms), and a new `discard_training` API flag keeps
future dev-time doses from poisoning the persisted model. See AR-073 in
`ARS.md` for full detail -- not yet closed, needs more real doses to
confirm.

*Last updated: 2026-09-14 — deployed the review pass's fixes live and
caught two real issues from owner feedback while watching the device.
First, OTA-deployed AR-063 through AR-071 (firmware + SPA). Owner then
reported the panel came up upside-down -- AR-071's MADCTL fix had
dropped the MX|MY mirror bits `setRotation(0)` needs (misread the
vendored library's switch statement), corrected and redeployed in the
same session. Separately, owner reported a dose landing 0.3g under
target and, from physical first principles ("grounds drop in clumps,
they have inertia, which reads high for a moment"), correctly guessed
the mechanism -- a raw scale sample used directly for a decision instead
of a settled one. First fix only addressed the one instance pointed
out (the raw-weight fallback stop check); the owner pushed back hard
("you keep making the same mistake, fix it everywhere"), which was
right -- a full sweep found the actual primary-path culprit
(`MainGrindModel`'s `m_last_weight_g`, feeding `predictStopTimeMs`'s
"have we reached target" check straight from every raw sample) plus two
more unguarded instances (SCREENSAVER wake, FINALIZE cup-lift). That
second pass's own fix for the GRINDING case was then also wrong --
gating it on `s.stable` doesn't work for a *continuously active* state
(relay held on for the whole grind, so the ADC's stability flag is
essentially never true there by definition), and the owner caught it
before it shipped a worse regression (silently disabling the fallback's
real job -- catching a bad time estimate mid-flow -- in exchange for
fixing a smaller undershoot risk, trading up to the worse failure mode,
overshoot). Third pass fixed it properly: protect the *value*
(`MainGrindModel::currentWeightEstimate()`, already spike-rejected) with
no stability requirement, rather than gate the decision. TOPUP's
DECIDING/SETTLING phases stay gated on stability correctly, since the
relay is off between pulses and the scale genuinely can settle there.
`AGENTS.md`'s standing rule (AR-072) now spells out that distinction
explicitly. All three rounds rebuilt (22/22 native tests) and
OTA-deployed in the same session; not yet confirmed against a live
dose/visual check.

*Last updated: 2026-09-13 — full-codebase review pass ("would a human
love to use this scale?"), fanned out across parallel sub-agents.
First committed a batch of uncommitted WIP found sitting in the tree at
session start (calibration_factor float->double precision fix, an
explicit per-dose hardware re-tare, a new debug-only tare/calibration
Advanced tab, boot-splash and OTA liquid-fill display animations --
none of it previously reviewed by anyone). Code review of that WIP then
found and fixed two real bugs before they ever reached hardware: the
per-dose re-tare could still latch a stale baseline on a same-tick race
(AR-063), and its ScaleTask retry loop had no timeout and could
livelock the whole scale subsystem forever (AR-063). Also fixed a
DisplayTask boot-splash edge case (AR-064), several bugs and papercuts
in the new Advanced pages found via code review plus a live read-only
browser walkthrough against the real device (AR-065), and a handful of
D21 comment-style violations (AR-066). Logged three items needing the
owner's input rather than acting unilaterally: no way to abort a
running dose from the web app (AR-067), dev mode connecting silently to
the real physical device with only a small status dot as indication
(AR-068, echoing AR-036), and a real ~8.7% session-to-session spread in
the tare baseline's raw ADC count that the new debug page itself
surfaced (AR-069). See `ARS.md` AR-063 through AR-070 for full detail.
See also `two_paragraph_breakdown.md` for a short, always-current
summary.*

## Where things stand

Planning and design are done; implementation is underway. Branch
`main` (the original code is on `legacy`). Standing rules in `AGENTS.md`, full decision log in
`DECISIONS.md` (D1-D23), all findings in `ARS.md` (AR-001-072, all
resolved or non-blocking), design docs in `.agent/design/`.

**Live deploy of the review pass, plus two owner-caught bugs (2026-09-14):**
OTA-deployed the full review pass (AR-063 through AR-071) to the
physical device. Owner then reported two real issues from actually
watching/using it. (1) The panel came up upside-down after the color
fix -- root cause: fixing AR-071's BGR/RGB mismatch required re-issuing
the ST7735's MADCTL register, and the first attempt sent only the BGR
bit, silently dropping the `MX`/`MY` mirror bits `setRotation(0)` sets
for this tab type (a misread of the vendored library's `setRotation()`
switch statement -- confused a different rotation case's plain RGB
value for rotation 0's actual `MX | MY | RGB`). Corrected to OR the BGR
bit into the same `MX | MY` bits, redeployed. (2) A dose landed 0.3g
under target (17.7g of 18.0g); the owner, reasoning from physical first
principles rather than the code ("grounds drop in clumps, they have
inertia, which reads high for a moment"), correctly guessed the
mechanism -- `handleGrindingSample`'s raw-weight fallback stop check had
no stability gate, unlike every decision in `handleTopupSample`, and
`ADS1232::getRaw()` passes a single unfiltered sample straight through
whenever the reading isn't stable. A clump's momentary impact spike
could trip the fallback and cut the relay before the reading actually
settled. First fix only gated that one fallback on `s.stable` -- the
owner pushed back immediately ("you keep making the same mistake, fix
it everywhere"), correctly: a full sweep found the real primary-path
culprit, `MainGrindModel::addSample` feeding every raw sample
unconditionally into `m_last_weight_g`, which `predictStopTimeMs` uses
directly to decide "have we reached target" -- upstream of the fallback
already fixed, and a much more direct explanation for the reported
undershoot. Added a symmetric `max_plausible_rise_g` bound (mirroring
the model's existing drop-rejection from AR-049), plus gated two more
previously-unguarded raw-sample checks (SCREENSAVER wake, FINALIZE
cup-lift) on `sample.stable`. Verified `TopupModel`/`CoastModel` already
had equivalent protection, no changes needed there. A new native test
locks in the model-level fix (22/22 passing).

That second pass's own fix for the GRINDING fallback was then also
wrong, caught by the owner before it went unnoticed: "will it now run
forever because during grind, the scale will never report a stable
weight? ... our transition into topup will be driven by an unstable
weight, because a running grinder produces by definition an unstable
weight." Correct -- GRINDING holds the relay on continuously for its
whole duration, so gating its fallback on `s.stable` doesn't add
safety, it silently disables the fallback (catching "the time estimate
is wrong while flow is still ongoing") for the entire time it's
actually needed, trading a smaller undershoot risk for a much worse
overshoot risk if the primary estimate ever misfires. Fixed properly in
a third pass: a new `MainGrindModel::currentWeightEstimate()` accessor
exposes the already-spike-rejected last-accepted sample, compared with
no stability requirement at all (none is ever available while
genuinely grinding); `handleTopupSample`'s DECIDING/SETTLING gate stays
as-is, correctly, since the relay is off between pulses and the scale
genuinely can settle there. `AGENTS.md`'s standing rule was rewritten
to spell out that distinction (continuously-active vs. genuinely-
settling process) rather than presenting "gate on stable" as a
universal fix. All three rounds rebuilt (22/22 native tests) and
OTA-deployed in the same session; not yet confirmed live.

**Full-codebase review pass (2026-09-13):** asked to review the whole
codebase broadly (code, comments, text, design, style) against "would a
human love to use this scale?", fanning work out across parallel
sub-agents and using the cheapest model suitable for each piece. Found
a substantial batch of uncommitted, never-reviewed WIP already sitting
in the working tree at session start -- the `calibration_factor`
float->double precision fix, an explicit per-dose hardware re-tare, a
new debug-only Advanced tab (Tare calibration / Calibration / Model
sub-pages), and boot-splash/OTA liquid-fill display animations.
Verified it built and passed all 21 native tests, then committed it as
four logical commits before reviewing it. That review (one sub-agent on
firmware correctness, one on the new webapp pages, one on comment
style, plus a live read-only browser walkthrough against the real
physical device) found and fixed real bugs before any of this reached
hardware: the per-dose re-tare could still latch a stale baseline on a
same-tick race, and its `ScaleTask` retry loop had no timeout and could
livelock the whole scale subsystem forever, with no recovery short of a
power cycle -- the first fix for the latter (silently proceed with a
stale reading after 5s) was wrong and the owner corrected it: keep
retrying, bound only to 20s to guarantee no permanent hang, and on that
timeout abort the dose outright rather than run it on an unproven
baseline (AR-063); a `DisplayTask` boot-splash edge case could replay
a stale command and skip the screensaver backlight toggle on one code
path (AR-064); the new Advanced pages had several real bugs (premature
"stable" reporting, a poll-rate input that snapped back to its default
mid-keystroke, a silently-mis-handled invalid-number filter) and UX
papercuts (a calibration input clipping the exact digits the precision
fix exists to preserve, a Model-tab formula that was scrollable with no
visual cue) (AR-065); and a few D21 comment-style violations, including
one this review's own comment-style sub-agent missed and a follow-up
grep for historical-reference phrasing caught independently (AR-066).
Three findings were logged rather than acted on unilaterally, since
each needs the owner's judgment: no way to abort a running dose from
the web app, only the physical BACK button (AR-067); dev mode
(`npm run dev`) connects directly and silently to the real physical
device with only a small status dot as indication, echoing AR-036's
exact lesson (AR-068); and the new tare-debug page's first real data
(8 doses) shows a genuine ~8.7% session-to-session spread in the tare
baseline's raw ADC count -- possibly normal drift, possibly worth a
physical look, too few samples yet to tell (AR-069). A handful of minor
code-quality-only items were bundled into one low-priority entry rather
than filed separately (AR-070). Firmware and webapp both build clean
and all 21 native tests pass after every change in this pass; nothing
was OTA-deployed (per the standing rule, building/testing is always
fine, flashing the physical device is the owner's call only).

**First real first-use session (2026-09-12):** the owner used the
device for actual dosing for the first time since the redesign work and
reported three issues, all fixed: (1) a session stopped GRINDING
correctly short of target but then never actually topped up, going
straight to FINALIZE after a delay -- traced to `computeTopupDecision`
structurally never being able to fire a pulse at the cold-start prior
(`2 x residual_sd` exactly consumed the entire 0.3g overshoot budget,
leaving zero margin for any pulse, permanently, since `TopupModelV1`
never persisted across reboots either) -- see AR-052/AR-028 for the
full root-cause and fix (a genuine reconstruction-accuracy bug plus a
deliberate, owner-approved margin change, `overshoot_k_sigma` 2.0 ->
1.5). (2) FINALIZE's displayed timer kept counting instead of freezing
-- AR-053. (3) Auto-tare fired almost immediately on returning to
IDLE -- AR-054, now a 10s grace period. Also, reviewing the codebase
turned up that `SCREENSAVER` was fully implemented in `DisplayTask` and
its timeout setting fully validated/exposed, but nothing ever actually
triggered the transition -- fixed with a real idle timer, and per the
owner's earlier "blank now" decision, it now cuts the backlight rather
than showing a clock (AR-055). Finally, since the topup-model
investigation required actually inspecting the algorithm to explain it
to the owner, that became a real feature: a new `MODEL_STATE` telemetry
event and a new SPA "Model" tab (`webapp/src/pages/Model.tsx`) show the
grind-rate/coast/topup models' current fitted values next to the exact
stop-time and topup-decision formulas, with today's numbers substituted
in. Reviewing that explanation, the owner caught two more real issues:
the rate/coast models decayed with a 45-day recency half-life for no
good reason (this specific grinder has run unchanged for 7+ years --
AR-056, now disabled, matching `TopupModel`'s existing no-decay
default), and the topup-pulse duration had no hard floor tied to the
physical relay's real minimum actuation time (~300ms, below which it
just stalls and produces zero output rather than a smaller dose --
AR-057, now a real 350ms floor independent of whatever the model
happens to have learned). Also added, per a follow-up request: SCREENSAVER
now wakes on a large weight change (configurable, default 2g), not just
a button press (AR-058). The max requestable manual dose (WS/HTTP API
and the SPA's "Request a dose" field) was also raised from 40g to 50g
per a direct request.

**Topup redesign (2026-09-12, same day):** continued live testing (a 4g
manual dose) showed the just-unstuck topup mechanism firing ~10 tiny,
inconsistent pulses -- "most did nothing, some clumped 0.05-0.15g,
nothing intentional about it" -- before settling 0.3g short every time.
Pulling the live model state confirmed real pulse noise had grown to
0.23g, large enough that AR-052's fix (k_sigma=1.5) was already back at
its own deadlock boundary. Root cause: the fitted-line topup model
doesn't hold at short pulse durations, which behave as a discrete,
clumpy release rather than a smooth function of time. Replaced
entirely with a self-tuning 10-bucket (0.1g granularity, 0.0-1.0g)
lookup table of pulse durations, closer to the pre-rewrite firmware's
own hand-tuned table (recovered its exact bucket scheme from git
history) but updated from real pulses via an asymmetric online rule
(corrects overshoot faster than it grows duration for undershoot). A
real architecture reversal of D7 -- see DECISIONS.md D23 and ARS.md
AR-059, including the disclosed side effect: the required `TopupModelV1`
schema bump (v2->v3) also reset `MainGrindModel`/`CoastModel`'s
accumulated confidence (rate_n_effective had reached 1407 real
samples), not just the topup fields -- the point estimates themselves
had already converged to match the compiled-in priors almost exactly,
so this is a confidence reset, not a wrong-value regression. Two other
owner corrections from the same review, applied at the same time:
`MainGrindModel`/`CoastModel` no longer decay with recency (this
grinder hasn't drifted in 7 years -- AR-056), and every topup pulse
duration is now hard-floored at 350ms regardless of what's learned,
since the relay physically stalls below ~300ms (AR-057). SPA's Model
tab now renders the live LUT as a table instead of slope/deadtime/noise
scalars. 21/21 native tests pass (rewritten for the new API); firmware
and SPA deployed and confirmed live.

**18g grind test and two follow-ups (2026-09-12, same day):** the owner
ran a full 18g grind live while watching WS telemetry; the LUT-based
topup behaved as designed (learning-rate updates moved the fired
bucket's duration in the expected direction, overshoot corrected faster
than undershoot grows), landing +0.21g over target. Satisfied with the
result, the owner asked for two small changes: raise the ADS1232 ring
buffer's max size from 48 to 96 samples for more configurable smoothing
headroom (AR-060 -- the `speed`/SPS setting itself is unchanged, still
a static, settings-driven value defaulting to 10 with no dynamic
switching, per AR-050's earlier revert), and add a historical time-
series chart of the topup LUT's 10 bucket durations to the Model tab
(AR-061) so a bucket settling in after real pulses land in it is
visible at a glance, not just its current value. Both built, tested,
and OTA-deployed.

**Per-target-dose accuracy histograms (2026-09-12, same day):** the
History tab now shows two Gaussian-fit histograms of final-minus-target
delta, one for single-dose sessions (blue) and one for double-dose
sessions (orange), x axis fixed to +/-0.5g so the two are visually
comparable (AR-062). Checking this against the real device turned up
that most `completed` sessions from earlier today are from before the
button/load-cell/gain fixes (AR-041/042/043) and have garbage final
weights (0g, negative, 100g+) -- real data, not a display bug, but not
representative of current accuracy. The Gaussian fit is computed only
from deltas inside the displayed window, with the excluded count shown
in the caption rather than silently dropped. As of this deploy there is
only 1 in-range completed sample for each of single/double -- the
histograms are correctly built and will fill in with real distributions
as more clean doses accumulate.

Reviewing that table, the owner then caught a real bug: the "Target"
column showed 8.7g/17g for doses they knew were 9.5g/18g. Root cause --
`sessions.target_weight_g` is `target_grams_corrected`, the margin-
reduced internal MAIN_GRIND stop threshold, not the actual requested
dose (`TelemetryTask.cpp:170-171`). That field was also feeding the
histogram deltas and the Accuracy panel, silently biasing every number
by roughly the topup margin's size. Fixed by switching the sessions
table, Accuracy panel, and both histograms to `requested_weight_g`;
`target_weight_g` is still shown, now explicitly labeled "main-grind
stop", in the per-session detail view where both numbers side by side
are actually useful. After the fix, double-dose deltas now cluster
tightly around +0.15-0.2g -- consistent with the live 18g test's
+0.21g overshoot -- confirming the fix, not just the display, was
correct. Surfaced but not yet acted on: since `CoastModel` now predicts
and cancels the physical coast contribution independently inside the
stop-time formula, `top_up_margin_single/double`'s only remaining job
is leaving room for TOPUP, not compensating for coast -- its *size*
could plausibly shrink, though the two-stage grind-then-topup design
itself still looks necessary for hitting the accuracy targets. Logged
as an open question below rather than acted on without live data.

**Live debugging session (2026-09-11, after the first OTA deploy):**
diagnosed and fixed, in order, using WS `"log"`-channel diagnostics
(no serial cable access) rather than guessing: buttons not registering
at all (AR-041, asymmetric active-high/active-low wiring the rewrite
had assumed was uniform), the scale reading a fixed value regardless of
force (AR-042, load-cell bridge excitation never powered), gain/speed
silently reverting to hardware power-on defaults (AR-043, settings
applied before `ADS1232::begin()` instead of after), and a display
flicker during OTA (AR-044, `DosingTask`/`NetworkTask` racing on the
same display mailbox). Then a batch of 5 owner-requested UX fixes: the
OTA flicker (same as AR-044), a full-integer display instead of a
"MAX" placeholder past the one-decimal layout's width (AR-045),
unconditional auto-tare while idle (AR-046), a display frame-rate floor
raised from 30fps to 60fps after confirming via live measurement that
30fps was hitting its floor with zero rendering overrun (so the cap
itself, not render time, was the limiting factor), and confirming
FINALIZE already showed live weight (no fix needed). Two more real bugs
surfaced from continued live use: GRINDING/TOPUP's stop-condition math
compared absolute scale weight against the target instead of the
weight change since the grind's software-tare baseline, causing a
session to jump straight to FINALIZE with no grinding when the
baseline wasn't near zero (AR-047); and the settings write
path/broadcast only ever covered 6 of ~23 `SettingsSnapshot` fields,
so gain/speed/read_samples and most timeout/topup-model tunables were
silently unreachable from the SPA despite already having validators in
`SettingsTask.cpp` (AR-048) — the Settings page now has a Basic section
plus a "Show advanced settings" section covering every field.

**Continued live use (2026-09-11, same session) surfaced two more real
bugs, both fixed:** a sensor glitch mid-grind (e.g. lifting the cup)
could corrupt the online rate model and force an immediate false
FINALIZE, since the per-sample regression had no plausibility guard and
a non-positive rate estimate was (wrongly) read as "stop now" rather
than "untrustworthy" (AR-049, two new native tests). Separately, the
owner asked for the ADC to dynamically run at 80 SPS while the reading
is actively changing and fall back to 10 SPS once settled, for snappier
response without sacrificing at-rest precision — three implementation
attempts all ended up oscillating live for the same underlying reason
(the ADS1232 driver's own "changing" flag isn't a reliable trigger for
a real-time decision at any single sample rate), and the owner asked to
drop the feature rather than keep iterating (AR-050, logged as a
standing finding for any future attempt). `ScaleTask` is back to
static, settings-controlled ADC speed.

**Handoff session (2026-09-11, owner stepped away with open-ended
direction):** "the transitions should not happen [dynamic speed] ...
work on reviewing the codebase and making everything better ... improve
the UI design ... it should look like an Apple product ... you have
full freedom." Completed: (1) the dynamic-speed revert above; (2) fixed
a structural `DisplayTask` bug where the boot splash was drawn via a
direct call before the main render loop's mode-change tracking existed,
bypassing it entirely rather than flowing through the same path as
every other screen (AR-051); (3) a real visual redesign of both the TFT
and the SPA around iOS/macOS system colors and (on the SPA) the
`-apple-system` font stack (D22) — the TFT gained a top-of-screen
progress bar and small accent underlines without any custom font (flash
headroom is too tight, ~85KB, to safely add one), and the SPA was fully
reskinned (segmented-control nav, grouped-list settings rows, translucent
status pills, tabular-number readouts) while keeping every existing CSS
class name so no component logic changed. Verified: firmware builds
clean and 24/24 native tests pass after every change in this session;
the SPA build was visually checked in a real Chrome tab (Live/Settings/
History, including the "Show advanced settings" section) against the
dev server — desktop width only; the sandboxed browser tooling couldn't
actually shrink its viewport to confirm phone width this session, so
that's leaning on the CSS having kept the same flex/wrap structure
already phone-verified pre-redesign (AR-035), not a fresh visual check.
Both firmware and the SPA are deployed to the device and confirmed
serving (HTTP 200, clean boot, settings snapshot round-trips
correctly).

**Design work completed:**
- **Audit** of the existing firmware (20 findings, `ARS.md`). Nothing
  contradicts "mostly bug-free day-to-day" — latent/edge-case issues, not
  live misbehavior. Most consequential: a second ISR/task shared-state
  race (AR-009), a fallback stop path that silently bypasses the
  topup-margin strategy (AR-011), a WebSocket client-cleanup gap
  (AR-013/014).
- **Topup/dosing model** (`design/topup-model.md`), built from live
  queries against real historical data. Replaces the static lookup table
  and single-point rate estimate with small recursive-least-squares
  models. Found and fixed in design: a firmware bug corrupting ~28% of
  historical topup logs (AR-021), a quantified real overshoot problem in
  the *current* system (~21% of shortest pulses breach the 0.3g cap,
  AR-023), and — the largest single finding — a ~0.49g "coast" effect
  (coffee still landing for ~1.4s after relay-off, 2.5-3x bigger than the
  topup-pulse noise floor) that the firmware currently doesn't anticipate
  at all (AR-025/D14, `design/coast-effect.md`). D13: the 80%/Δ0.05g
  accuracy target stands unchanged — owner confirmed the physical
  mechanism (clumping within the relay's minimum on-time) and the path to
  it is a better main-grind stop estimate (Models A + C), not a more
  precise topup pulse (capped by clumping).
- **FreeRTOS task architecture** (`design/rtos-architecture.md`): 7 tasks,
  strict single-writer state ownership, queues vs. overwrite-mailboxes
  chosen per link. Closes 15 audit findings by construction. D12: OTA is
  refused outright during a grind, not aborted.

**Implemented:**
- `lib/DosingModel/` — all three models (main-grind rate, topup pulse
  response, coast anticipation) from `topup-model.md` §4/§8, natively
  unit-tested (22/22 passing, independently re-verified). Not yet wired
  into any actual control loop — that happens once the FreeRTOS task
  implementation exists.
- PostgREST deployment on `<db-host>` (`design/postgrest-deployment.md`,
  `design/db-schema/001_sessions_schema.sql`). New `v2` schema
  (sessions/events/raw_samples, session-linked, coast fields included)
  applied additively; old tables/the still-running `coffee_grinder_api`
  untouched. Running as systemd service `postgrest`, verified end-to-end
  (POST/PATCH tested, test rows cleaned up, independently re-verified:
  service active+enabled, LAN-reachable, `v2` tables empty, legacy row
  counts unchanged). Nothing posts to it yet — that's the firmware's job,
  not built yet.

- **FreeRTOS task skeleton** (`design/rtos-architecture.md` implemented):
  all 7 tasks (`lib/ScaleTask`, `lib/DosingTask`, `lib/InputTask`,
  `lib/DisplayTask`, `lib/SettingsTask`, `lib/NetworkTask`,
  `lib/TelemetryTask`) created via `xTaskCreatePinnedToCore` with the
  design doc's priorities/cores/stack sizes (`lib/Messaging/TaskConfig.h`).
  `src/main.cpp` is now just `initQueuesAndEvents()` + 7 task-creation
  calls — no FSM/rendering/networking logic of its own (D15). Every §3
  queue/mailbox is real and wired: button ISRs push `ButtonEdge` with no
  shared-state writes (AR-001/AR-007's fix), Input task's one debounce path
  applies uniformly to every button/state (AR-008's fix), Scale task drains
  to a real queue Dosing task processes every tick, Settings task
  distributes a `SettingsSnapshot` via one overwrite mailbox per subscriber
  (AR-009's fix) with validated field writes (AR-016's fix) and NVS I/O
  stubbed to compiled-in defaults (real NVS read/write is follow-up work,
  per the task brief), the §8 startup event group gates Dosing/Network/
  Telemetry behind `SETTINGS_LOADED|SCALE_READY|DISPLAY_READY`, and D12's
  OTA-refuse-during-grind gate (`otaSafeToStart()`) is real against the
  shared status bits. `lib/DosingModel/` is genuinely wired into Dosing
  task's per-sample path (not a stub): `MainGrindModel::addSample`/
  `predictStopTimeMsWithCoast` drive the main-grind stop decision every
  `ScaleSample`, `TopupModel::computeTopupDecision`/`recordPulse` drive the
  TOPUP pulse loop, `CoastModel::recordCoast` closes the loop at STOPPING,
  and all three get folded into one `PersistRequest` at FINALIZE (§5 — a
  session-boundary event, never per-sample). AR-011's and AR-004's fixes
  are concrete in this code (`target_grams_corrected` as the one canonical
  stop-comparison value; `computeCorrectedTarget()` as the one function
  both the button and API/`DoseRequest` paths call).
  The ADS1232 driver is vendored in directly (D6, executed via D16 — the
  submodule was never checked out in this repo, so its two source files
  were copied from the sister checkout instead of running
  `git submodule update --init`). Old `lib/API`/`Display`/
  `WebSocketSettings`/etc. modules are left in place for reference
  (AR-026) but no longer compiled into `esp_wroom_02` (nothing includes
  their headers).

- **SettingsTask, DisplayTask, NetworkTask, TelemetryTask real bodies**
  (all four remaining stubs from the skeleton pass, implemented in
  parallel by four subagents in isolated git worktrees, then merged):
  - **SettingsTask**: real `SettingsSnapshot` NVS persistence via
    `Preferences` (`"settings"` namespace, one key per field, a
    `schema_ver` guard), sharing the same field-validation functions as
    the live write path (AR-016) rather than a second copy. `TopupModelV1`
    NVS persistence is a separate structure and is still stubbed
    (AR-028).
  - **DisplayTask**: real ST7735 rendering for all 11 `DisplayMode`
    values, porting the old code's already-correct dirty-rect redraw
    discipline (only repaint changed pixels, not full-screen) rather than
    a naive per-frame redraw — and fixing two latent bugs surfaced in the
    process (AR-018 full-redraw-on-CONFIRM, AR-012 stale connection
    indicator never erased). `current_color`/`target_color`/`time_color`,
    idle countdown, debug IP, and OTA percent aren't populated by their
    producer tasks yet (AR-032) — cosmetic gap, not a DisplayTask bug.
  - **NetworkTask**: real WiFiManager provisioning (AP name `"Eureka
    setup"`, ported from the old code), `<device-host>` mDNS, and real
    ArduinoOTA gated by the existing `otaSafeToStart()` (D12) — the gate
    works by never pumping `ArduinoOTA.handle()` while a grind is active
    (so the espota handshake never even starts), with an `onStart()`
    check as a narrow race backstop. AsyncWebServer is live with the D4
    consolidated single-websocket channel scaffolded (4-client cap per
    AR-014, `cleanupClients()` per AR-013, typed JSON envelope, real
    inbound `settings_write`/`dose_request` handling forwarded to the
    owning task) — the SPA content itself is explicitly out of scope here
    (placeholder root response) and AP-portal status during provisioning
    is currently log-only, not shown on-screen, since DisplayTask now
    exclusively owns the SPI bus (AR-033).
  - **TelemetryTask**: real PostgREST POST/PATCH against the live `v2`
    schema (`/sessions`, `/events`, `/raw_samples`), plain HTTP with no
    auth header per the deployment's actual `postgrest_anon`-by-port
    config, live-verified against `<postgrest-url>` and cleaned up
    afterward. TOPUP pulse timestamps are currently approximated from one
    value rather than DosingTask's two real ones (AR-029), session
    `outcome` (aborted vs. timed_out) is inferred heuristically rather
    than reported explicitly (AR-030), and `firmware_version` posts a
    hardcoded placeholder pending a real version-stamping scheme
    (AR-031).

  Verified after merging all four: `pio run -e esp_wroom_02` succeeds —
  **RAM 10.0%, flash 89.7%** (up from 4.4%/21.7% at the skeleton stage;
  flagged as AR-034, worth checking before the SPA/LittleFS work or any
  further library additions land, since the app partition now has
  limited headroom left). `pio test -e native` still 22/22
  (`lib/DosingModel` itself untouched by any of this).

- **Web SPA** (`webapp/`, D4/D19): React + TypeScript + Vite, plain CSS
  (no framework) matching the old `dev/graph`/`dev/settings` mocks' dark
  aesthetic. Three tabs (hash-routed, no router library): **Live** (real-time
  weight/target/session status off the `/ws` telemetry stream, a Chart.js
  weight-vs-time chart per session, a manual "request a dose" form via
  `dose_request`, recent log lines), **Settings** (read/write the 8
  `SettingsSnapshot` fields the firmware currently accepts writes for,
  armed-confirm WiFi reset/reboot buttons), **History** (queries PostgREST
  *directly from the browser*, per D9 — bypasses the device entirely;
  recent-sessions table, per-session event/raw-sample detail, and a live
  D13-accuracy scoreboard computed from whatever real completed sessions
  exist so far). `lib/NetworkTask/NetworkTask.cpp` now mounts LittleFS
  (`formatOnFail=true`, so a never-flashed device self-formats on first
  boot) and serves the SPA from `/` via `serveStatic`, replacing the old
  placeholder page; `buildSettingsJson` was extended to include
  `calibration_factor` (closing a gap found while building the Settings
  page — it was writable but not broadcast). `platformio.ini` gained
  `board_build.filesystem = littlefs` and a `[platformio] data_dir =
  webapp/dist` (a real gotcha: `data_dir` is a project-wide
  `[platformio]`-section option, not per-`[env]` — it's silently ignored
  if placed under `[env:esp_wroom_02]`, which is where it went on the
  first attempt here before being caught and fixed).

  Verified: `npm run build` (`tsc --noEmit && vite build`) succeeds, 40
  modules, ~312KB output (103KB gzipped) against the 1.375MB `spiffs`-
  labeled partition. `pio run -t buildfs -e esp_wroom_02` packages it into
  a real LittleFS image (**never** `uploadfs` — that's the owner's call).
  `pio run -e esp_wroom_02` and `pio test -e native` (22/22) both still
  pass with LittleFS enabled. **Also visually verified** in a real Chrome
  tab against `npm run dev` (desktop + 400px-phone widths): all three
  tabs render correctly, no console errors, hash routing works without a
  full reload, WS-disconnected states render correctly, and the History
  tab's direct browser→PostgREST fetch (D9) genuinely round-tripped
  against the live `<postgrest-url>` deployment with no CORS issues.
  Found and fixed two real phone-width layout bugs in the process (AR-035)
  — `.setting-row` not wrapping, and both History tables missing a
  horizontal-scroll container. **Still not verified**: the actual `/ws`
  contract against a live ESP32 running this firmware — no hardware has
  run this build yet (AR-035, still open on that half).

- **First real deployment to the physical device** (OTA, owner's explicit
  go-ahead each time). Found and fixed two stacked bugs live, in order:
  `calibration_factor`'s own compiled-in default was `0.0f`, silently
  zeroing the scale on first boot (AR-037) — fixed by changing the
  default to `1.0f`. A one-time migration was then added to fold the
  pre-rewrite firmware's still-present EEPROM-emulated settings forward
  (that data survives OTA/serial reflashing, since neither touches NVS)
  — its first version migrated `calibration_factor` but not
  `gain`/`speed`/`read_samples`, which silently broke the migrated
  factor since it's only meaningful relative to the gain it was measured
  under (AR-038, ~127x reading error, matching the real gain=128 vs.
  the compiled default gain=1). Fixed in the same migration pass; once
  the correct values (`gain=128`, `speed=10`, `read_samples=12`,
  `calibration_factor≈0.000922`) were confirmed live on the device, the
  migration code was deleted as a completed one-off and those values
  became the compiled-in defaults directly (D20) — this is a single
  fixed device, not a fleet, so the migration could only ever run once.
  Also logged: a "read-only" API smoke test
  (`/api/getDosage?grams=18`) actually triggered a real grind, since
  that endpoint enqueues a live `DoseRequest` (AR-036) — no harm done,
  logged as a process lesson about testing against live hardware.
- **Comment/documentation cleanup** (D21, owner-directed): every
  class/struct/function/enum across the rewritten `lib/` and `webapp/`
  code now has a doxygen-style doc comment; inline comments were
  tightened to plain, self-contained explanations (no bare
  `D12`/`§4.5`/`AR-016`-style citations requiring another file to
  understand); the fully-superseded old modules (`lib/API`, `lib/Display`,
  `lib/RawDataWebSocket`, `lib/WebSocketGraph`, `lib/WebSocketLogger`,
  `lib/WebSocketMetrics`, `lib/WebSocketSettings`, and the local-only
  `dev/graph`/`dev/settings` mock tooling) were deleted outright rather
  than left as dead weight (closing AR-026); `platformio.ini`'s
  `lib_ignore` updated to match. `README.md` rewritten to briefly
  describe the current rewrite (architecture, how to connect — SPA URL,
  `/ws`, OTA — repo layout) instead of the original pre-rewrite feature
  list. Verified after: `pio run -e esp_wroom_02` succeeds at the exact
  same flash size as before (93.2%, confirming no behavior changed),
  `pio test -e native` still 22/22.

- **SPA filesystem image uploaded to the physical device** (`pio run -t
  uploadfs -e esp_wroom_02_ota`, owner's go-ahead). Verified live:
  `GET /` on the device returns the real built `index.html`, and its
  referenced JS/CSS assets both serve with correct size/content-type.
  `http://<device-host>/` is now a fully working SPA end-to-end on real
  hardware, not just in `npm run dev`.

**Not yet started:** decommissioning `coffee_grinder_api` (waits until
the new pipeline is verified in real use). Everything else the original
7-task skeleton and the SPA left stubbed now has a real implementation,
deployed and verified on the physical device.

## Infrastructure on hand

- Read-only Postgres role `<agent-role>` on `<db-host>`
  (`.agent/secrets/pg_agent.env`, gitignored) — used for all the analysis
  above, scoped to old tables only, no access to the new `v2` schema.
- PostgREST live at `<postgrest-url>` (see `AGENTS.md`), with
  its own scoped `postgrest_anon`/`postgrest_authenticator` roles.
  `TelemetryTask` now posts to it for real (see above) — the `v2` tables
  are no longer purely theoretical, though nothing has posted from *actual
  hardware* yet (only build-time/native verification and a live curl-style
  request-shape check so far).
- `coffee_grinder_api` (Python trampoline on `<old-api-host>`) still
  running unchanged — retirement (D8) waits until firmware actually posts
  to PostgREST and the new pipeline is verified in real use.

## Standing constraints (full detail in `AGENTS.md`)

- **No OTA deploy to the physical device without the owner's explicit
  go-ahead, every time.** Building/testing freely is fine and expected.
- Hardware is fixed — firmware/software rewrite only.
- Cheapest model suitable for each task.

## Open questions for the owner

- **TFT burn-in / lifetime, part 2**: part 1 (a working idle timer that
  blanks the panel via the backlight after `screensaver_timeout_s`, see
  AR-055) is done. Part 2 -- tying the panel's power to the actual
  coffee machine's on/off state, either pulled from the owner's Home
  Assistant instance or by having the ESP32 poll the machine directly
  -- is a deliberate follow-up, not started ("blank now, HA later").
- **Shrinking `top_up_margin_single/double` now that `CoastModel`
  exists**: the margin originally had to cover both physical coast and
  leave room for TOPUP; now that coast is predicted and cancelled
  independently in the stop-time formula (`DosingTask.cpp:253-256`), the
  margin's only remaining job is the TOPUP buffer. Its current size
  (0.3g/0.5g) may be larger than that alone needs, but changing it
  touches the same overshoot/undershoot tradeoff as AR-052/AR-059 --
  wants live data on how tight the main grind lands relative to the
  coast prediction before touching the actual values, not a guess.

## Parked ideas (out of scope for this rewrite)

See `.agent/ideas.md` — currently: a possible future grinder/chute
modification to reduce topup-pulse clumping.
