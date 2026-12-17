# Working on Cinder Comet

- Build with Make and GBDK-2020. Run `make check` on the compiled game and update STATUS.md after significant changes.
- Maintain `src/engine.c` and `src/drive.c` as the shared rules for play and simulation. Keep animation state independent from the saved generator. Re-run analytic and sampled references after balance changes.
- Regenerate art with `python3 art/cinder.py` followed by `python3 art/overdrive.py`. Preserve indexed palette groups, three empty rows at the top and bottom of each reel symbol and the 16-byte alignments checked by tests/cartridge.py.
- Preserve the 199-byte schema 2 profile and schema 1 migration. Version subsequent changes. Write the resolved award and its new phase in one transaction.
- Keep browser runtime assets, local saves, debug ROMs and toolchains out of the repository. Include only the shipping cartridge in dist.
- Check release claims against native emulator evidence. Never flash a physical cartridge without an explicit owner request.
