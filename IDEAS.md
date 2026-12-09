# Idea list

Prioritized ideas for the jump mat, web app, Google Script backend and the planned VBT sensor.
Written December 2026 from a read-through of the repo.

## Where things stand

- **Jump mat works end to end.** `Hoppmätare/Jump_mat.ino` measures flight time and, for depth jumps, contact time and RSI. It sends results over Bluetooth to `index.html`, which saves them to Google Sheets through `Google Script.js`.
- **The VBT barbell sensor is only a spec.** `VBT_sensor/docs/SPEC.md` describes it, `TASKS.md` is empty and there is no firmware yet. The backend already accepts VBT sets (`addVbtSet`).

## Do first: risks and broken things

- [ ] **Lock down the Google Script.** Its URL is in the public GitHub Pages site and it has no auth, so anyone can read, edit or delete athletes and jumps. Add a shared secret or Google sign-in (SPEC user story 13).
- [ ] **Stop losing jumps when the network drops.** A failed save to Sheets only shows an error and the jump is gone. Add a local retry queue (IndexedDB) in the web app.
- [ ] **Fix dead links.** The mode switcher points to `Hemsida.html`, `VBT.html` and `Båda mätarna.html`, none of which are in the repo.
- [ ] **Make flight-time measurement more precise.** The firmware polls the mat with `millis()` and has a `delay(350)` in the loop. Pin interrupts with `micros()` would help, since 10 ms of flight time is about 1–2 cm of height.

## Next: the VBT sensor

- [ ] Break `SPEC.md` down into `TASKS.md`, starting with a minimal version: read the IMU, detect reps, show peak and mean velocity.
- [ ] Reuse the jump mat's BLE protocol (Nordic UART service, text lines) so the web app talks to both devices the same way.
- [ ] Gravity compensation and drift reset between reps, which is the hard part of IMU-based VBT accuracy.
- [ ] Calibrate and validate against a reference (video or a linear encoder) before trusting the numbers.
- [ ] Decide on the board: the spec names the 1.54" 240×240 board, while the jump mat code drives a 320×172 display.

## Later: product polish

- [ ] Velocity-zone feedback and load–velocity profiles (estimated 1RM from bar speed).
- [ ] Live velocity-loss cut-off per set, e.g. warn at 20 % velocity loss.
- [ ] A service worker so the PWA works offline in the gym (there is a manifest but no service worker).
- [ ] Reduce per-request work in the Apps Script: every call rewrites headers and backfills IDs, and there is no `LockService`.
- [ ] A README with setup steps (board, libraries, deploying the Script, pairing), and update the spec, which still says Node/Express.
- [ ] Unit tests for the jump math and the Script's validation functions.
