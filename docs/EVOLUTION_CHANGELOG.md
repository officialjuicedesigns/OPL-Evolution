# OPL Evolution changelog

The file `CHANGELOG` in the top folder is the upstream Open PS2 Loader changelog.

## 0.28.0-alpha (not released)

Compiled. Not yet tested on a real PS2.

Added

- `OPL-EVO-BOOT.ELF`, a small memory card program that starts Evolution from a
  USB drive. See `EXTERNAL_STORAGE_BOOT.md`.
- Settings: "Write operations". Without it, a new installation could not create
  virtual memory cards, because this value is off by default.
- Toolchain setup script, package script, and a CI build with size report.

Fixed

- Create / verify VMC deleted an existing card, with its saves, when the selected
  size was different. It now asks first.
- The user could leave the VMC page while a card was being created, and start a
  game or power off during the write. All buttons are now locked until it ends.
- Create VMC reported success when no PS2 game was selected.
- PS1 games were missing when the USB drive mounted after the first scan. The PS1
  list now follows drive changes.
- A PS1 start with a missing `POPSTARTER.ELF` closed the interface and then hung.
- The game list could be freed while the screen was drawing it.
- Settings on USB were not found when the drive was slow, and a start from a
  folder such as `mass:/OPL/` was not seen as a USB start.
- In 4:3 mode, PS2 covers were wider than their frame and overlapped the game
  details. They now fit the frame and keep their shape.
- Text was cut off in the status panels, Settings, Library, and the PS1 page.
- The help bar on Controllers and Diagnostics covered half of the button legend.
  It now replaces the legend there.

Changed

- With no settings file on any device, a start from USB keeps new settings on the
  USB drive and not on the memory card.

## 0.27.0-alpha (2026-07-25)

First public release. See `../dist/OPL-EVOLUTION/README-DEPLOYMENT.txt`.
