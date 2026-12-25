# OPL Evolution roadmap

The order is from the project owner's master instructions (2026-12-25). Finish
one stable, testable step before the next one. Later steps get their own thread
or branch.

| # | Step | State |
| --- | --- | --- |
| 1 | Repository audit | Done |
| 2 | Reproducible baseline build | Done |
| 3 | Critical bug fixes | Done in code, hardware test open |
| 4 | Free McBoot start from external storage | Done in code, hardware test open |
| 5 | Smaller memory card footprint | Done in code, hardware test open |
| 6 | Storage detection and compatibility | Next |
| 7 | MMCE and in-game reset | |
| 8 | PS1 and PS2 launch reliability | |
| 9 | Unfinished dashboard functions | |
| 10 | Game details and pre-launch screen | |
| 11 | Theme engine | |
| 12 | Homebrew application center | |
| 13 | Companion application | |
| 14 | Network and remote management | |
| 15 | Plugin manager | |
| 16 | Marketplace | |
| 17 | Media center | |
| 18 | Final optimization and release | |

## Scope of the later steps

- **6 Storage:** show every source in one library (now only the first source with
  games is used), choose the source, capacity, duplicates, cached lists, manual
  refresh, safe removal. Test USB, HDD, MX4SIO, iLink, SMB, FAT32, and exFAT
  separately.
- **7 MMCE and reset:** return from a game to Evolution, Free McBoot, or a chosen
  ELF. Restore the last game and source. Find out how the OPL reset and the MMCE
  firmware reset work together. Keep options per game. Do not promise universal
  support.
- **8 Launch:** clear errors, UL and split games, ZSO, POPStarter checks, PS1
  settings and VMC.
- **9 Dashboard:** homebrew scan, real "Recent games", favorites, collections,
  search, sort, filter, grid and list views, startup screen, last selection.
- **10 Game details:** art, description, developer, date, genre, players, serial,
  size, compatibility, VMC, favorite, launch. The user can turn the screen off.
- **11 Themes:** versioned format, colors, fonts, icons, layouts, sounds, boot
  screen, preview, safe default. Concepts: Evolution Default, Midnight Black,
  Electric Blue, Frost White, Classic PS2, Modern Minimal, Cinematic, Retro.
  A bad theme must never stop the start.
- **12 Homebrew:** ELF discovery, custom paths, icons, categories, favorites.
- **13 Companion:** desktop application, Windows first. Library, art, metadata,
  VMC, saves, themes, configuration, deployment. Shared versioned data formats.
- **14 Network:** discovery, pairing, file transfer, sync, logs, remote library.
  No unprotected PS2 service on the internet. No remote control during a game
  unless it is proven.
- **15 and 16 Plugins and marketplace:** packages or external ELF files if native
  plugins are not practical. Local catalog first, integrity checks, rollback.
- **17 Media:** start an existing player (SMS) before any new decoder. No claim of
  H.264, H.265, or AV1 playback.
- **18 Release:** package layout, install guides for each storage type, recovery
  and rollback guide, full compatibility matrix.
