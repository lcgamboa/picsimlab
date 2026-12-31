# Third-party notices

PICSimLab itself is licensed under the GNU General Public License, version 2 or later (GPL-2.0-or-later). See [COPYING](./COPYING).

PICSimLab is built with and/or distributes the following open-source components. All of them are open-source software; each component remains under its own license and copyright, and the corresponding source code is available from the upstream projects linked below.

## Simulation libraries and tools

| Component | Use in PICSimLab | Upstream |
| --- | --- | --- |
| picsim | PIC microcontroller simulation | https://github.com/lcgamboa/picsim |
| simavr (PICSimLab fork) | AVR microcontroller simulation | https://github.com/lcgamboa/simavr |
| uCsim (PICSimLab fork) | 8051, STM8 and Z80 simulation | https://github.com/lcgamboa/uCsim_picsimlab |
| QEMU (PICSimLab forks) | STM32 and ESP32 simulation | https://github.com/lcgamboa/qemu |
| gpsim | PIC simulation | http://gpsim.sourceforge.net/ |
| lxrad | GUI library | https://github.com/lcgamboa/lxrad |
| wxWidgets | GUI toolkit | https://www.wxwidgets.org |
| Lua | Scripting/configuration support (where bundled) | https://www.lua.org |

## Graphic, data visualization and development tools

The following tools are optional external programs used by the documentation, workflows or development process, and are not required for PICSimLab runtime:

- GTKWave - http://gtkwave.sourceforge.net/
- PulseView / sigrok - https://sigrok.org/wiki/PulseView
- GIMP - https://www.gimp.org/
- Inkscape - https://inkscape.org/
- PcbDraw - https://github.com/yaqwsx/PcbDraw
- KiCad - https://kicad.org/
- picsimlab_md - https://github.com/lcgamboa/picsimlab_md
- com0com - http://com0com.sourceforge.net/
- tty0tty - https://github.com/lcgamboa/tty0tty

## Windows runtime libraries

The Windows packages bundle open-source runtime dependencies built from MSYS2 packages, including wxWidgets, OpenAL Soft, libcurl, GLib, libgcrypt, libslirp, libpng, libjpeg-turbo, libtiff, libwebp, zlib, zstd, xz, expat, gettext runtime, PCRE2, pixman, libffi, and their runtime dependencies. The exact package versions used by CI are pinned in `bscripts/build_w64_msys2.sh` and `bscripts/build_w32_msys2.sh`. These libraries are distributed under their respective open-source licenses (for example wxWindows Library Licence, LGPL, MIT, BSD, zlib, Apache-2.0 and others).

## Project templates and bundled data

- `share/prj_wizard/mplabx_freertos.zip` contains FreeRTOS Kernel V10.4.4 source files, Copyright (C) Amazon.com, Inc. or its affiliates, licensed under the MIT License (https://www.freertos.org/). The full license text is included in the archive as `LICENSE`.
- `share/bootloaders/arduino_atmega2560.hex` and `share/bootloaders/arduino_atmega328p.hex` are Arduino bootloader binaries from the Arduino AVR core project (https://github.com/arduino/ArduinoCore-avr), distributed under its open-source license.
- Other files under `share/prj_wizard/` are PICSimLab project templates.

## Notes

- No proprietary or closed-source components are intentionally included in PICSimLab packages.
- If you redistribute PICSimLab or a modified version, keep this file, `COPYING` and the license notices of the bundled third-party components with the distribution.
- For license questions about a specific component, consult the upstream project or open an issue in the PICSimLab repository.
