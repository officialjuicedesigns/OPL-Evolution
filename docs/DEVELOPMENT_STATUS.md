# Development status

Shared state for Claude Code and OpenAI Codex. Read it at the start of a session,
and update it at the end.

## Now

- Version in the source: 0.28.0-alpha (not released). Last release: 0.27.0-alpha.
- Next task: the hardware tests BT-01 to BT-14 in `OPL_EVOLUTION_TEST_PLAN.md`, on
  the owner's SCPH-75001. Then roadmap step 6.

## Builds

EE GCC 15.2.0, image digest in `scripts/setup-ps2dev.sh`, language files at
`b23b743`, lwNBD at `15f1c14`.

| Build | File | Bytes |
| --- | --- | --- |
| 0.27.0-alpha, release download | `OPL-EVOLUTION-0.27.0-NATIVE-VMC.ELF` | 1,778,660 |
| 0.27.0-alpha, commit `47119b7`, this toolchain | `OPL-EVOLUTION.ELF` | 1,781,828 |
| 0.28.0-alpha | `OPL-EVOLUTION.ELF` | 1,782,372 |
| 0.28.0-alpha | `OPL-EVO-BOOT.ELF` | 138,660 |

The language files come from the newest upstream commit, so a later build can
have a slightly different size.

## Known problems

- Only the first source that has games is shown. There is no source selection.
- The homebrew scan is not implemented. The tab says so.
- "Recent games" on Home is the normal game list, not a history.
- Network settings and controller settings are read-only.
- Square and Triangle always open the menus. The refresh and game option code
  behind them in the Library cannot be reached.
- No in-game reset path returns to Evolution on USB (roadmap step 7).
- The VMC page does not check that the new file exists after a creation.
- `OPL_EVOLUTION_ARCHITECTURE.md` describes the 0.2 design in some sections. The
  source and `CLAUDE.md` are correct where they differ.
- PCSX2 needs a PS2 BIOS file, which this project must not supply. So the cloud
  environment has no emulator test.

## Decisions

- **2026-12-25: Free McBoot starts the USB file directly.** Its own sample
  `FREEMCB.CNF` has `mass:/` paths for menu items and launch keys, and the owner
  already starts POPSLoader from `mass:/` in this way. No code is necessary.
- **2026-12-25: OPL-EVO-BOOT is optional.** Free McBoot gives no setting for the wait
  time, no check of the file, and no exFAT. The program adds these. It uses the
  same drivers as OPL, and never writes.
- **2026-12-25: a memory card settings file keeps priority** over a USB file, so
  existing installations do not change.

## Sessions

### 2026-12-25, Claude Code

Audit, toolchain, baseline build, bug fixes, OPL-EVO-BOOT, documentation. Details
are in `EVOLUTION_CHANGELOG.md`. No emulator or hardware test was done.
