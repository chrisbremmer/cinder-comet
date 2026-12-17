# Cinder Comet • Overdrive

Release **v1.1.0** ships the 512 KiB CGB-only game in `dist/cinder-comet.gbc`. The release digest is `533498933733c514354d2e6c8b78d376a3baf4cacf29e605be076b1aaaba2381`.

The original Classic engine is unchanged. Select Voyage for twelve relics and a duel or Overdrive for a separate scale meter and walking dragon. The schema 2 reader imports valid 1.0 SRAM. Preserve a backup before switching builds. Cartridge programming may erase saves.

Run `make check` for the full host and emulator suite. See [testing](TESTING.md) for measured results, media and recovery, [Overdrive rules](docs/OVERDRIVE.md) for bounds and replay seeds and [the player guide](README.md) for controls. The clean rebuild and preview cartridge matched the release.

The physical cartridge was last programmed with v1.0.0. There has been no authorization to replace it with this update. Remaining hardware checks include speaker tone, contrast, game feel and cold-boot save retention.
