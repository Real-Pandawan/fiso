# Third-party notices

FISO & MISO Explorer, the `fiso` tool and libfiso include or use the following components. Their license texts are in the [`licenses/`](licenses/) folder of the source code and in the `licenses` folder of the installed application.

| Component | Version | License | Use |
|---|---|---|---|
| [libFLAC](https://github.com/xiph/flac) | 1.4.3 | BSD-3-Clause (Xiph.Org Foundation) | FLAC encoding and decoding, linked statically |
| [LAME](https://lame.sourceforge.io) | 3.100 | LGPL-2.0-or-later | MP3 encoding, shipped as a separate library |
| [minimp3](https://github.com/lieff/minimp3) | 2021 | CC0 1.0 | MP3 decoding, included in libfiso |
| [nlohmann/json](https://github.com/nlohmann/json) | 3.11.3 | MIT | JSON, included in libfiso |
| [Electron](https://www.electronjs.org) | 45 | MIT | Desktop application |
| [Instrument Sans](https://github.com/Instrument/instrument-sans) | variable font | SIL Open Font License 1.1 | Typeface of the application |

## LAME

LAME is distributed under the GNU Library General Public License, version 2 or later. It is not linked into FISO: it is built from its unmodified official source release (`lame-3.100.tar.gz`, SHA-256 `ddfe36cab873794038ae2c1210557ad34857a4b6bdc515785d1da9e175b1da1e`, https://sourceforge.net/projects/lame/files/lame/3.100/) as a shared library and loaded by the `fiso` tool at run time, only when it encodes MP3.

You can replace it with your own build of LAME: put `libmp3lame.dylib` (macOS), `mp3lame.dll` (Windows) or `libmp3lame.so` (Linux) in the `bin` folder of the application, next to the `fiso` tool. The build used for the installers is described in [`cmake/lame.cmake`](cmake/lame.cmake).

## Data services

MusicBrainz data is CC0. Artwork from the Cover Art Archive remains subject to its owners' rights. AccurateRip is a service of Illustrate; the application only reads its public database.
