# Third-Party Components

Silicium contains code, libraries, fonts, and ROMs by other authors, which keep
their own licenses. This file lists all of them. The Credits window of the apps
only shows the most important ones.

The license texts are located in the folders [Assets/licenses](Assets/licenses)
(shown in the Credits window) and [Licenses](Licenses) (all others).

The showcases are not listed here. They are included with the permission of
their authors or under an open license, and the license of Silicium does not
apply to them. The authors are named in the file `manifest.json` of each
showcase. If a showcase has an open license, it contains the license text.

## Code from other projects

| Component | Copyright | License | Remarks |
|---|---|---|---|
| [reSID](http://www.zimmers.net/anonftp/pub/cbm/crossplatform/emulators/resid/) | Copyright (C) 2010 Dag Lem | [GPL-2.0-or-later](Assets/licenses/GPL-2.0.txt) | The emulator of the SID sound chip. |
| [Berkeley SoftFloat](http://www.jhauser.us/arithmetic/SoftFloat.html) | Copyright 2011-2018 The Regents of the University of California | [BSD-3-Clause](Licenses/SoftFloat.txt) | The library is not a part of the app. The FPU emulation follows its rules for propagating NaNs and for converting numbers that do not fit into an integer. |
| [Jigo2600](https://github.com/jigo2600/jigo2600) | Copyright 2018 The Jigo2600 Team | [BSD-2-Clause](Licenses/BSD-2-Clause.txt) | The emulator is not a part of the app. Some parts of Tiara have been adapted from it: the audio channels, the drawing priorities, a part of the ball logic, a color table, and the Activision cartridge. The cartridge database is based on its cartridge list. |
| [crt-easymode](https://github.com/libretro/common-shaders) | EasyMode | [GPL](Assets/licenses/GPL-3.0.txt) | The CRT Easy shader is based on it. |
| [Atari Test Cartridge BR](https://github.com/giacomeli/AtariTestCartridgeBR) | Copyright (c) 2026 Juliano Giacomeli | [MIT](Assets/licenses/MIT.txt) | The built-in test cartridge of Si2600. |
| xDMS | Andre Rodrigues de la Rocha | Public domain | Unpacks DMS disk images. |
| [JSON for Modern C++](https://github.com/nlohmann/json) | Copyright (c) 2013-2025 Niels Lohmann | [MIT](Assets/licenses/MIT.txt) |  |
| [cpp-httplib](https://github.com/yhirose/cpp-httplib) | Copyright (c) 2024 Yuji Hirose | [MIT](Assets/licenses/MIT.txt) |  |
| [LZ4](https://github.com/lz4/lz4) | Copyright (C) 2011-2023, Yann Collet | [BSD-2-Clause](Licenses/BSD-2-Clause.txt) |  |
| [miniz](https://github.com/richgel999/miniz) | Copyright 2013-2014 RAD Game Tools and Valve Software<br>Copyright 2010-2014 Rich Geldreich and Tenacious Software LLC | [MIT](Assets/licenses/MIT.txt) |  |
| [zip](https://github.com/kuba--/zip) | Kuba Podgorski and contributors | [MIT](Assets/licenses/MIT.txt) |  |
| [SDL_GameControllerDB](https://github.com/mdqinc/SDL_GameControllerDB) | Copyright (C) 1997-2025 Sam Lantinga | [Zlib](Assets/licenses/Zlib.txt) | The database of game controllers. |
| [Qt example "Aerospace Hub"](https://www.qt.io) | Copyright (C) 2026 The Qt Company Ltd. | [BSD-3-Clause](Licenses/BSD-3-Clause.txt) | A part of the dashboard tiles. |

## Libraries

Most of them are dependencies of Qt that are bundled with the macOS version of
the apps.

| Component | Copyright | License | Remarks |
|---|---|---|---|
| [Qt](https://www.qt.io) | Copyright (C) The Qt Company Ltd. and other contributors | [GPL-3.0](Assets/licenses/GPL-3.0.txt) | Qt contains code from other projects, which are listed at https://doc.qt.io/qt-6/licenses-used-in-qt.html. The source code is available at https://download.qt.io. |
| [SDL](https://www.libsdl.org) | Copyright (C) 1997-2026 Sam Lantinga | [Zlib](Assets/licenses/Zlib.txt) | Game controllers. |
| [Brotli](https://github.com/google/brotli) | Copyright (c) 2009, 2010, 2013-2016 by the Brotli Authors | [MIT](Licenses/brotli.txt) |  |
| [D-Bus](https://www.freedesktop.org/wiki/Software/dbus/) | The D-Bus authors | [GPL-2.0-or-later](Licenses/D-Bus.txt) |  |
| [double-conversion](https://github.com/google/double-conversion) | Copyright 2006-2011, the V8 project authors | [BSD-3-Clause](Licenses/double-conversion.txt) |  |
| [FreeType](https://www.freetype.org) | David Turner, Robert Wilhelm, Werner Lemberg, and others | [GPL-2.0-or-later](Licenses/FreeType.txt) |  |
| [GLib](https://docs.gtk.org/glib/) | The GLib authors | [LGPL-2.1-or-later](Licenses/LGPL-2.1.txt) |  |
| [Graphite2](https://graphite.sil.org) | Copyright 2010, SIL International | [LGPL-2.1-or-later](Licenses/LGPL-2.1.txt) |  |
| [HarfBuzz](https://github.com/harfbuzz/harfbuzz) | The HarfBuzz authors | [MIT](Licenses/HarfBuzz.txt) |  |
| [ICU](https://icu.unicode.org) | Copyright (C) Unicode, Inc. and others | [Unicode-3.0](Licenses/ICU.txt) |  |
| [libb2](https://blake2.net) | Samuel Neves and others | [CC0-1.0](Licenses/libb2.txt) |  |
| [libintl (GNU gettext)](https://www.gnu.org/software/gettext/) | The Free Software Foundation, Inc. | [LGPL-2.1-or-later](Licenses/LGPL-2.1.txt) |  |
| [libjpeg-turbo](https://libjpeg-turbo.org) | The libjpeg-turbo project and the Independent JPEG Group | [IJG AND BSD-3-Clause AND Zlib](Licenses/libjpeg-turbo.txt) | This software is based in part on the work of the Independent JPEG Group. |
| [liblzma (XZ Utils)](https://tukaani.org/xz/) | The authors of XZ Utils | [0BSD](Licenses/xz.txt) |  |
| [libpng](http://www.libpng.org) | The PNG Reference Library Authors | [libpng-2.0](Licenses/libpng.txt) |  |
| [libtiff](https://libtiff.gitlab.io/libtiff/) | Copyright (c) 1988-1997 Sam Leffler<br>Copyright (c) 1991-1997 Silicon Graphics, Inc. | [libtiff](Licenses/libtiff.txt) |  |
| [MD4C](https://github.com/mity/md4c) | Copyright (c) 2016-2026 Martin Mitáš | [MIT](Licenses/MD4C.txt) |  |
| [OpenSSL](https://www.openssl.org) | The OpenSSL Project Authors | [Apache-2.0](Licenses/Apache-2.0.txt) |  |
| [PCRE2](https://www.pcre.org) | Philip Hazel, Zoltan Herczeg, and others | [BSD-3-Clause](Licenses/PCRE2.txt) |  |
| [WebP](https://developers.google.com/speed/webp) | Copyright (c) 2010, Google Inc. | [BSD-3-Clause](Licenses/WebP.txt) |  |
| [Zstandard](https://facebook.github.io/zstd/) | Copyright (c) Meta Platforms, Inc. and affiliates | [BSD-3-Clause](Licenses/zstd.txt) |  |

## Fonts

| Component | Copyright | License | Remarks |
|---|---|---|---|
| [Azeret Mono](https://github.com/displaay/azeret) | Copyright 2021 The Azeret Project Authors | [OFL-1.1](Licenses/OFL-1.1.txt) |  |
| [Bellefair](https://github.com/shinntype/bellefair) | Copyright 2015 The Bellefair Project Authors | [OFL-1.1](Licenses/OFL-1.1.txt) |  |
| [C64 Pro Mono](http://style64.org/c64-truetype/license) | Copyright (C) 2010-2014 Style | Style's own license | The unmodified font may be included in software that is free of charge. The font must not be sold or be a part of a font collection. |
| [DejaVu](https://dejavu-fonts.github.io) | Copyright (c) 2003 by Bitstream, Inc.<br>Copyright (c) 2006 by Tavmjong Bah | [Bitstream Vera license](Licenses/DejaVu.txt) |  |
| [DM Mono](https://github.com/googlefonts/dm-mono) | Copyright 2020 The DM Mono Project Authors | [OFL-1.1](Licenses/OFL-1.1.txt) |  |
| [EB Garamond](https://github.com/octaviopardo/EBGaramond12) | Copyright 2017 The EB Garamond Project Authors | [OFL-1.1](Licenses/OFL-1.1.txt) |  |
| [Font Awesome Free](https://fontawesome.com) | Copyright (c) 2026 Fonticons, Inc., with Reserved Font Name: "Font Awesome" | [OFL-1.1](Licenses/OFL-1.1.txt) |  |
| [Inter](https://github.com/rsms/inter) | Copyright 2016 The Inter Project Authors | [OFL-1.1](Licenses/OFL-1.1.txt) |  |
| [Josefin Sans](https://github.com/ThomasJockin/JosefinSansFont-master) | Copyright 2010 The Josefin Sans Project Authors, with Reserved Font Name "Josefin Sans" | [OFL-1.1](Licenses/OFL-1.1.txt) |  |
| [Libertinus Mono](https://github.com/alerque/libertinus) | Copyright (C) 2012-2024 The Libertinus Project Authors, with Reserved Font Name "Linux Libertine", "Biolinum", "STIX Fonts" | [OFL-1.1](Licenses/OFL-1.1.txt) |  |
| [Material Symbols](https://github.com/google/material-design-icons) | Copyright 2026 Google LLC | [Apache-2.0](Licenses/Apache-2.0.txt) |  |
| [Phosphor Icons](https://phosphoricons.com) | Copyright (c) 2020-2021 Phosphor Icons | [MIT](Assets/licenses/MIT.txt) |  |
| [Saira Stencil](https://github.com/Omnibus-Type/Saira) | Copyright 2020 The Saira Project Authors | [OFL-1.1](Licenses/OFL-1.1.txt) |  |
| [Sofia Sans](https://github.com/lettersoup/Sofia-Sans) | Copyright 2019 The Sofia Sans Project Authors | [OFL-1.1](Licenses/OFL-1.1.txt) |  |
| [Sono](https://github.com/sursly/sono) | Copyright 2020 The Sono Project Authors | [OFL-1.1](Licenses/OFL-1.1.txt) |  |

## ROMs

| Component | Copyright | License | Remarks |
|---|---|---|---|
| [AROS](https://github.com/aros-development-team/AROS) | Copyright (C) The AROS Development Team | [AROS Public License 1.1](Assets/licenses/APL-1.1.txt) | A free replacement for the Kickstart ROM. The source code is available under the terms of the AROS Public License at the address above. |
| [DiagROM](https://github.com/ChuckyGang/DiagROMV2) | John Hertell | [Author's own terms (version 2), MIT with a request (version 1)](Assets/licenses/DiagROM.txt) | A diagnostic ROM for the Amiga. It is free to use, but modified versions of DiagROM 2 must not be distributed. |
| [EmuTOS](https://emutos.sourceforge.io) | The EmuTOS development team | [GPL-2.0-or-later](Assets/licenses/GPL-2.0.txt) | A free operating system for the Atari ST, which also runs on the Amiga. The source code is available at https://sourceforge.net/projects/emutos/files/emutos/. |
| [KickSlopStart](https://github.com/Thaolia/KickSlopStart) | Copyright (c) 2026 Thaolia | [MIT](Assets/licenses/MIT.txt) | A free replacement for the Kickstart 1.3 ROM. |
| [Open ROMs](https://github.com/MEGA65/open-roms) | Copyright Paul Gardner-Stephen, 2019<br>Copyright Roman Standzikowski (FeralChild64), 2019-2021 | [LGPL-3.0-or-later](Assets/licenses/OpenROMs.txt) | A free replacement for the ROMs of the C64, made by the MEGA65 project. |

## Trademarks

Amiga, Atari, Commodore, and all other product names and logos belong to their
owners. Silicium is not affiliated with them.
