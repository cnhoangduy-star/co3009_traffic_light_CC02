# Independent timing edits and invalid-save error

Restored at the user's request on 2026-11-27. This supersedes AUTO_BALANCE_CHANGE.md.

INC/DEC changes only the selected R, G or A field, bounded to 1–99 seconds. Other fields do not change automatically. Press/hold repeat follows the same rule; simultaneous INC and DEC cancel.

MODE validates Red = Green + Amber. If invalid, the LCD displays `ERR: R != G+A` for 2 seconds, stays in Tuning, and leaves all saved timings unchanged. Correct the draft and press MODE to save. USER or a held SEL cancels; 30-second inactivity still cancels.

Example: saved R5/G3/A2 → increase Red → draft R6/G3/A2 → MODE shows error → select Green and increase → R6/G4/A2 → MODE saves and returns to Auto with the all-red startup interval.

Applied to feature/display-i2c, integration/complete, and simulation/merge_copy. Existing cleaned folder organization is preserved. Web binaries and helper scripts stay under simulation.

Verification: 10 integrated native suites, 216,352 checks, zero failures. The focused tuning suite performs 203,760 checks for independent edits, clamping, draft isolation, invalid-save errors and corrected commits. Feature suites total 203,823 checks. The actual C-backed web API displays the error for an invalid save and accepts the corrected draft. STM32CubeIDE 1.7.0 clean build: zero errors, zero warnings.
