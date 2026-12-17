# Working on Cinder Comet

- Build with Make and GBDK-2020. Run `make check` on the compiled game and update STATUS.md after significant changes.
- Maintain `src/engine.c` as the one source of truth for play and simulation. Keep animation state independent from the saved generator. Re-run analytic and sampled references after balance changes.
- Regenerate art with `python3 art/cinder.py`. Preserve indexed palette groups, three empty rows at the top and bottom of each reel symbol and the 16-byte alignments checked by tests/cartridge.py.
- Keep the 123-byte profile compatible with schema 1 or version and migrate it. Write the resolved award and its new phase in one transaction.
- Keep browser runtime assets, local saves, debug ROMs and toolchains out of the repository. Include only the shipping cartridge in dist.
- Check release claims against native emulator evidence. Never flash a physical cartridge without an explicit owner request.
