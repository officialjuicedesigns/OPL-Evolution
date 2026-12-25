# OPL Evolution: project instructions

OPL Evolution is an unofficial fork of Open PS2 Loader (OPL) by Juice Designs. It
is a modern dashboard for PS2 and PS1 games that runs on a real PlayStation 2.
Claude Code and OpenAI Codex both work on it. This file is the shared source of
instructions, and `AGENTS.md` points here.

## Every session

1. Read `docs/DEVELOPMENT_STATUS.md` (state, known problems, next task) and
   `docs/ROADMAP.md` (order of work).
2. Work on a branch. The primary branch is `evo-development`.
3. At the end, update `docs/DEVELOPMENT_STATUS.md`, `docs/EVOLUTION_CHANGELOG.md`,
   and the test plan. Update this file when a rule, command, or structure changes.
4. Report: findings, changes, files, build result, ELF sizes, tests, known
   problems, hardware tests to do, install steps, branch and commit, next task.

## Rules from the owner

- Continue the existing project. Do not start over, and do not rewrite working
  systems without a reason.
- Keep the interface, the branding, and the working functions.
- No fake functions. A menu option works, or it says that it is not available.
- Never invent test results. Use the status words of the test plan. "Compiled" is
  not "tested on hardware".
- Ask before a merge to the primary branch, a release, or any overwrite of a
  recovery installation. Never force-push or destroy Git history.
- Never format storage or delete user data without explicit confirmation.
- Do not distribute games, BIOS files, POPStarter, or secrets. Keep the AFL-3.0
  license and the upstream credits.
- Make small commits that build.

## Build

```sh
sudo scripts/setup-ps2dev.sh    # once, x86-64 Linux with Docker
source scripts/ps2env.sh
make clean && make evolution    # OPL-EVOLUTION.ELF, about 30 seconds
make -C boot                    # boot/OPL-EVO-BOOT.ELF
make -C boot test               # host tests, no PS2 toolchain needed
scripts/package-evolution.sh    # dist-out/*.zip and size report
```

- `make` alone builds the upstream-style OPL (`OPNPS2LD.ELF`). Keep it working.
- Do a clean build after a header change. The dependency files are not reliable.
- The build downloads language files and lwNBD from GitHub.
- CI: `.github/workflows/evolution.yml` builds and packages Evolution.
  `compilation.yml` is the upstream build. `check-format.yml` uses clang-format 12.

## Structure

| Path | Content |
| --- | --- |
| `src/evo_main.c` | `main()` of the Evolution ELF |
| `src/evo_ui.c` | All screens, input, PS1 library, VMC page |
| `src/evo_engine.c` | PS2 list, selection, covers, launch, VMC assignment |
| `src/evo_settings.c`, `evo_startup.c`, `evo_boot.c`, `evo_ps1_art.c` | Settings page, start screen, launch animation, PS1 covers |
| `src/opl.c` | Shared runtime: init, configuration, device support |
| `src/*support.c` | Storage backends (BDM = USB, MX4SIO, iLink, exFAT HDD) |
| `ee_core/`, `modules/` | In-game loader and IOP modules. Change only with a strong reason |
| `boot/` | OPL-EVO-BOOT, the optional memory card starter |
| `docs/` | Status, roadmap, changelog, test plan, architecture, USB start guide |
| `design/`, `gfx/evo_*.png` | Approved visual references and embedded art |

`OPL_EVO` marks Evolution code. `OPL_EVO_STANDALONE` marks code for the ELF without
the original OPL menu (`menusys.c` is not linked). `make evolution` sets both.

Things that are easy to break:

- The GUI thread draws the backend game arrays directly. The I/O thread changes
  them. Use `guiLock()` when you free data that a frame can draw. Do not hold it
  while the I/O thread must finish work.
- `handleInput` runs outside the frame, so it can use `guiMsgBox()`. The old OPL
  dialogs can lock Evolution. Do not open them.
- After `deinit()` there is no way back to the interface. Check everything first.
- `sysCheckVMC()` with a size deletes a file that has a different size.
- The version is in `include/evo_ui.h`.

## Hardware limits

- 294.912 MHz EE, 32 MB RAM, 4 MB video memory, 2 MB IOP memory, USB 1.1 (about
  1 MB/s at best). An 8 MB memory card.
- NTSC and PAL, 4:3 and 16:9, CRT and modern displays. The layout space is 640x480.
- No I/O and no allocation in render code. Load art on demand, with bounded caches.
  Every wait needs a time limit.
- Owner's test console: PS2 Slim SCPH-75001, Free McBoot, USB. It has no HDD.

## Conventions

- C, 4 spaces, `.clang-format`. Evolution files start with `evo_`, and functions
  with `evo`. Boot files start with `boot`.
- Use `snprintf`, and give every buffer size.
- Comments say why, not what.

## Feature status

Works on hardware (0.27, owner's reports): dashboard, PS2 scan and launch, PS1
launch through POPStarter, covers, status widgets, settings, system menu.
Compiled, hardware test open: everything in 0.28 (see the changelog).
Not implemented: homebrew scan, source selection, network and controller settings,
per-game options other than VMC, and all roadmap steps after 9.

## History

Codex developed 0.2 to 0.27 in July 2026 on upstream commit `3e3f34e`. Git holds
that work as one commit (`2a4d113`), so the test plan is the best record of the
steps between. Claude Code continued on 2026-12-25 with 0.28.
