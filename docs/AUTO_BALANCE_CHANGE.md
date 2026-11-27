> Superseded on 2026-11-27: independent timing edits and invalid-save errors have been restored. See [current behavior](TIMING_VALIDATION.md). The text below is historical.

# Automatic timing balance

This change follows the user request overriding the PDF's invalid-duration error workflow.

Every timing edit maintains Red = Green + Amber. Green and Amber are at least 1 second; Red is 2–99 seconds.

- Editing Green preserves Amber and recalculates Red.
- Editing Amber preserves Green and recalculates Red.
- Editing Red preserves Amber where possible and recalculates Green. If necessary, Amber becomes Red minus 1 and Green becomes 1.
- Values stop at their valid bounds. Opposite simultaneous inputs cancel; held-button repeats follow the same rules.
- MODE saves the balanced draft. Cancellation restores the previously saved timings. Defensive validation remains for corrupted input.

Example: R5/G3/A2 → increase Red → R6/G4/A2 → increase Green → R7/G5/A2 → increase Amber → R8/G5/A3.

The feature/display-i2c and integration/complete branches contain the same tuning implementation. HTML controls execute that C code through the native simulation bridge.

Verification: 174,680 tuning checks cover every valid starting combination, each field and both directions, limits, repeat, simultaneous inputs, save and cancel. Complete integrated run: 10 suites, 187,275 checks, zero failures. Feature run: 174,743 checks. CubeIDE 1.7.0 clean build: zero errors and warnings.
