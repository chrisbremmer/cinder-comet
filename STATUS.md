# Cinder Comet • development status

The integrated Overdrive cartridge boots with Classic, Voyage and Overdrive. The original release is at v1.0.0. The new ROM runs in PyBoy and Binjgb. The physical cartridge remains on v1.0.0.

- Classic trace and jackpot timing checks passed. Overdrive reached Nova from a cold reboot, and the meter filled from zero after 79 starts on the test seed.
- The 199-byte profile migrated the previous release's Classic and Voyage saves. All 413 simulated write interruptions passed.
- Next, tighten input handling at settlement, fix a cropped collection heading, check the final colors, run make check on the candidate and publish v1.1.0.
