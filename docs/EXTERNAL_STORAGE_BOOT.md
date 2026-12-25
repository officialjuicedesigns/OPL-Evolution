# Start OPL Evolution from USB with Free McBoot

There are two ways. Both keep the 1.7 MB program on the USB drive, and neither
one needs wLaunchELF in normal use.

| | Way 1: Free McBoot only | Way 2: OPL-EVO-BOOT |
| --- | --- | --- |
| Memory card space | 0 KB (a changed line in the settings file) | about 140 KB |
| Drive format | FAT32 | FAT32 or exFAT |
| Waits for a slow drive | Not configurable | 10 seconds, configurable |
| Finds a damaged copy | No | Yes, and it says so |
| Recovery menu | Other Free McBoot buttons | Hold SELECT |
| MX4SIO | No | Optional, not tested |

**Use way 1 first.** Use way 2 if the screen stays black, if the start works
only sometimes, or if the drive is exFAT.

Status: way 1 uses a standard Free McBoot function. Way 2 compiles and its
logic passes automated tests, but it has **not run on a real PS2 yet**.

## Before you start

- Do not delete the OPL program that you have on the memory card until the new
  way has worked a few times.
- Do not reinstall or format Free McBoot. Only its menu entry changes.
- Copy `USB/OPL-EVOLUTION.ELF` to the top folder of the USB drive.

## Way 1: Free McBoot only

1. Start the Free McBoot Configurator. (In many installations: hold START while
   the PS2 starts, or select "Free McBoot Configurator" in the menu.)
2. Load the settings from the memory card (`mc0:` or `mc1:`).
3. Open the page for the OSDSYS menu items. Select an empty item.
4. Name it `OPL Evolution`. Set path 1 to `mass:/OPL-EVOLUTION.ELF`.
   Set path 2 to the OPL that you have on the memory card, as a fallback.
5. Save the settings to the memory card, and restart the PS2.
6. Select `OPL Evolution` in the PS2 menu.

For an automatic start, do this only after the menu item works: open the launch
keys page, and set `Auto`, path 1, to `mass:/OPL-EVOLUTION.ELF`. Set path 2 to
`OSDSYS`, so that the normal menu opens when the drive is missing. Keep one
button (for example R1) set to wLaunchELF for recovery.

These are the same settings in `mc?:/SYS-CONF/FREEMCB.CNF`. Change only these
lines, and keep a copy of the original file. Use an item number that is free:

```
name_OSDSYS_ITEM_7 = OPL Evolution
path1_OSDSYS_ITEM_7 = mass:/OPL-EVOLUTION.ELF
path2_OSDSYS_ITEM_7 = mc?:/BOOT/OPL.ELF
LK_Auto_E1 = mass:/OPL-EVOLUTION.ELF
LK_Auto_E2 = OSDSYS
```

`mc?:/BOOT/OPL.ELF` is an example. Use the real path of your OPL.

## Way 2: OPL-EVO-BOOT

1. With wLaunchELF, copy the folder `MEMORY-CARD/OPL-EVO` to the memory card, so
   that `mc0:/OPL-EVO/OPL-EVO-BOOT.ELF` exists.
2. In the Free McBoot Configurator, use the steps of way 1 with the path
   `mc?:/OPL-EVO/OPL-EVO-BOOT.ELF`.

The program shows a short text screen, waits for the drive, checks that the file
is complete, and starts it. Hold **SELECT** for the recovery menu:

- CROSS: try OPL Evolution again
- TRIANGLE: start wLaunchELF (`mc?:/BOOT/BOOT.ELF`, then `mass:/BOOT/BOOT.ELF`)
- CIRCLE: return to the PS2 Browser

The same menu opens when OPL Evolution is not found. OPL-EVO-BOOT never writes
to a memory card or a drive. `OPL-EVO-BOOT.CFG` sets the paths and their order,
the wait time, the automatic start, and MX4SIO. Without the file, the program
uses the same values as the supplied file.

## Free memory card space

After the USB start has worked a few times:

1. Delete the old `OPL-EVOLUTION.ELF` from the memory card. This frees about
   1.7 MB. Keep wLaunchELF, and keep one stable OPL if there is space.
2. Optional: move the settings. Copy the `conf_*.cfg` files from `mc?:/OPL/` to
   the top folder of the USB drive, and then delete them from **both** memory cards.
   A stable OPL on the memory card then uses the USB settings too.

A settings file on a memory card has priority. When no settings file exists
anywhere and Evolution started from USB, version 0.28 and later saves new
settings on the USB drive. Earlier versions used the memory card.

## Supported storage

| Storage | Way 1 | Way 2 |
| --- | --- | --- |
| USB flash drive, FAT32 | Yes | Yes |
| USB flash drive, exFAT | No | Yes (same driver as OPL) |
| External USB hard drive | Yes, if the PS2 can power it | Yes, same limit |
| MX4SIO | No | `mx4sio=1`, not tested |
| MMCE cards (SD2PSX, MemCard PRO2) | Works as a normal memory card (`mc?:`) | Same. The `mmce:` device is not supported |
| Internal hard drive | Use Free HDBoot | Not supported. The SCPH-75001 has no drive bay |

## Go back

1. In the Free McBoot Configurator, set the item (and `Auto`) to the previous
   path, or put back your copy of `FREEMCB.CNF`.
2. If an automatic start hangs, remove the USB drive and restart. You can also
   hold the button that starts wLaunchELF while the PS2 starts.
3. Delete `mc?:/OPL-EVO` if you do not need it.
