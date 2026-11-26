# Part C handoff

Local branch: feature/display-i2c. Initial implementation commit: 2340006.

Implemented only the group's display/I2C responsibility in lcd.c, dht20.c and display.c; original header contracts remain unchanged.

- LCD address detection skips DHT20 0x38; 4-bit initialization and diff-only padded row updates.
- DHT20 CRC-8, fixed-point conversion, initialization, trigger/read, failure counting and recovery.
- Auto/manual/tuning LCD screens, countdown clamping, error display and negative temperatures without floating-point printf.

Existing tests: LCD 13 checks, DHT20 31, display 19; all 63 passed. Display tests use the repository's existing fake application state, so they do not depend on unfinished A/B code.

The feature_display-i2c folder intentionally remains a part C development branch based on main; the complete board project and integrated application are in the sibling merge folder. Hardware measurements are still required on the real kit.

Review follow-up: manual mode shows a countdown only on the amber road, matching group PDF p. 8; the held red road shows --. The original contradictory test expectation was corrected and both amber directions are covered.
