# Verification log

## Native video experiment

Run `make bench`. On PyBoy 2.7 the compiled 256 KiB CGB test cartridge updated exactly once in each of 600 measured frames after 150 warmup frames. Five reels moved at separate 4–8 px rates, 32 sprites animated, and the gameplay song advanced. The sampled post-transfer LY was 145 in this emulator. Treat that as a regression marker, not a cycle measurement. GDMA stalls may be modeled differently on hardware. The nominal copy alone takes about five scanlines. Actual timing and appearance on a Chromatic remain untested.
