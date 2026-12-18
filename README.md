# FISO & MISO — open audio CD images

**FISO** (Flac ISO) and **MISO** (MP3 ISO) are open, royalty-free disc image formats for audio CDs. One file holds a whole disc: the audio, the exact disc structure (tracks, indexes, pre-gaps, hidden track one audio, ISRC, MCN, TOC), metadata including multi-disc albums, artwork, and SHA-256 integrity data.

| | **FISO** `.fiso` | **MISO** `.miso` |
|---|---|---|
| Audio | FLAC, lossless | MP3 (LAME), lossy |
| What it is for | The archive: bit-exact copy of the disc | The everyday copy: the same disc at a fraction of the size |
| Typical size of an album | 250 to 450 MB | 100 to 170 MB at 320 kbps |
| Made from | CD, FLAC/WAV files, BIN/CUE | CD, MP3/FLAC/WAV files, BIN/CUE, a FISO image |
| Gap-less playback | ✓ sample-exact | ✓ encoder delay and padding recorded |
| Disc structure, metadata, artwork | ✓ | ✓ |
| Verified rip (AccurateRip) | ✓ | — (MP3 is not the exact audio of the CD) |

Both formats share the same container: a reader for one is almost a reader for the other.

**FISO & MISO Explorer** is the desktop application to create, open, play, verify and convert FISO and MISO images.

<p align="center"><a href="../../releases/latest"><b>Download FISO &amp; MISO Explorer</b></a> · <a href="spec/FISO_FORMAT_v1.0.md">FISO specification</a> · <a href="spec/MISO_FORMAT_v1.0.md">MISO specification</a> · <a href="#players-with-fiso-support">Players with FISO support</a> · <a href="docs/PRESENTATION_FR.md">Présentation en français</a></p>

## Why FISO and MISO?

* **One disc, one file.** Audio, structure, metadata and covers travel together. A box set is a group of images sharing an album identifier.
* **Lossless and exact (FISO).** Decoding a FISO image gives back the original audio bit for bit, with the original track boundaries, pre-gaps and indexes — not just a folder of tracks.
* **Compact, without compromise on structure (MISO).** A MISO image keeps everything a FISO image keeps except the lossless audio: the disc layout, pre-gaps, indexes, ISRC, metadata and artwork are the same.
* **Gap-less by design.** The disc timeline is stored continuously, so playback and track export never add or lose a single sample between tracks — in MISO too, thanks to the recorded encoder delay and padding.
* **Honest conversions.** MP3 files are copied into a MISO image without re-encoding. A FISO image converts to MISO in one click; the reverse is refused, because MP3 audio cannot become lossless again. MP3 files are never accepted into a FISO image.
* **Verifiable.** Three separate integrity states: *valid file* (structure), *intact audio* (the stored audio matches its checksums), *verified rip* (FISO, matched against an external reference such as AccurateRip).
* **Open.** The specifications are public domain (CC0) and the reference code is Apache-2.0: any program may read and write FISO and MISO files.

## Download

Installers are attached to each [release](../../releases/latest):

| System | File | Notes |
|---|---|---|
| macOS 12 or later, Apple Silicon (M1 and later) | `FISO-MISO-Explorer-<version>-mac-arm64.dmg` | |
| macOS 12 or later, Intel | `FISO-MISO-Explorer-<version>-mac-x64.dmg` | |
| Windows 10/11, 64-bit | `FISO-MISO-Explorer-<version>-win-x64.exe` | installer |
| Linux, 64-bit (x86_64) | `FISO-MISO-Explorer-<version>-linux-x86_64.AppImage` | no installation needed |

The source code of each version is available on the same page (*Source code* zip or tar.gz).

### Installing

**macOS** — Open the `.dmg` and drag *FISO & MISO Explorer* to *Applications*. The app is not notarized by Apple, so the first launch is blocked: open *System Settings › Privacy & Security*, scroll down and click **Open Anyway** next to the message about FISO & MISO Explorer, then confirm. This is needed only once.

**Windows** — Run the installer. If Microsoft Defender SmartScreen shows *Windows protected your PC*, click **More info**, then **Run anyway** (the installer is not code-signed).

**Linux** — Make the AppImage executable and run it:

```sh
chmod +x FISO-MISO-Explorer-*-linux-x86_64.AppImage
./FISO-MISO-Explorer-*-linux-x86_64.AppImage
```

On Ubuntu 22.04 and later, AppImages need FUSE 2: `sudo apt install libfuse2` (Ubuntu 24.04: `sudo apt install libfuse2t64`).

Coming from FISO Explorer 1.x? Install version 2.0: it keeps your settings, and you can then remove FISO Explorer.

## Features

| Feature | macOS | Windows | Linux |
|---|:-:|:-:|:-:|
| Create FISO images from FLAC/WAV files or BIN/CUE (FLAC files are stored without re-encoding when possible, or re-encoded on request with the same settings for every track) | ✓ | ✓ | ✓ |
| Create MISO images from MP3 files (stored without re-encoding), FLAC/WAV files or BIN/CUE; MP3 encoding at 320, 256 or 192 kbps CBR or V0 VBR | ✓ | ✓ | ✓ |
| Convert a FISO image to a MISO image (titles, artwork, ISRC, indexes and disc identifiers carried over) | ✓ | ✓ | ✓ |
| Batch creation: add folders of albums, FISO or MISO images are created automatically from the tags and artwork of the files, completed with MusicBrainz; FISO images found in the folders are converted to MISO | ✓ | ✓ | ✓ |
| Tabs: several creations and images side by side, up to 4 creations at the same time | ✓ | ✓ | ✓ |
| Rip audio CDs to FISO or MISO: secure mode, C2 error pointers, read offset, pre-gaps, hidden track, ISRC, MCN, CD-Text | ✓ | ✓ | ✓ |
| AccurateRip verification (FISO) | ✓ | ✓ | ✓ |
| MusicBrainz metadata and Cover Art Archive artwork | ✓ | ✓ | ✓ |
| Gap-less playback, integrity check, metadata editing (audio is never touched) | ✓ | ✓ | ✓ |
| Export FLAC (FISO), MP3 with ID3 tags and cover (MISO) or WAV tracks, artwork, metadata (JSON) | ✓ | ✓ | ✓ |
| Convert to a burnable audio CD image (BIN/CUE for any burning software) | ✓ | ✓ | ✓ |
| Front cover shown as the file icon | ✓ (Finder) | — | optional thumbnailer |
| Interface languages: English, French, Spanish, German, Portuguese, Italian, Dutch, Japanese | ✓ | ✓ | ✓ |

On Linux, reading a CD requires your user to be a member of the group that owns the drive, usually `cdrom` (Debian, Ubuntu) or `optical` (Arch, Fedora): run `sudo usermod -aG cdrom $USER`, then log out and back in. On Windows, no administrator rights are needed.

FISO images are archives: they keep the audio exactly as created, including high-resolution audio. To burn a CD, use **Convert to a burnable audio CD image**, then open the `.cue` file with your usual burning software and burn in Disc-at-Once (DAO) mode. A CD burned from a MISO image contains the decoded MP3 audio.

## Players with FISO support

[**Blaze Player for Browser**](https://chromewebstore.google.com/detail/blaze-player-for-browser/lcceeboanbnanhcpmfjgidceiiaknlmk) is the first media player with native FISO support. It opens `.fiso` images directly in the browser and shows them as albums, with the cover, the track list and the audio format of each track.

<p align="center"><a href="https://chromewebstore.google.com/detail/blaze-player-for-browser/lcceeboanbnanhcpmfjgidceiiaknlmk"><img src="docs/images/blaze-player-for-browser.webp" alt="Blaze Player for Browser playing a FISO image: album view with cover, track list and format details (FISO, FLAC, 24 bit / 48 kHz)" width="900"></a></p>

<p align="center"><a href="https://chromewebstore.google.com/detail/blaze-player-for-browser/lcceeboanbnanhcpmfjgidceiiaknlmk">Get Blaze Player for Browser on the Chrome Web Store</a></p>

Developers who want to add FISO support to another player can start from the [specification](spec/FISO_FORMAT_v1.0.md) and [docs/DEVELOPERS.md](docs/DEVELOPERS.md).

## Command-line tool

The `fiso` tool does everything the application does (the application is built on top of it). The extension of the output file chooses the format:

```sh
# FISO (lossless)
fiso create "Album.fiso" --from-files *.flac --album "Album" --artist "Artist" --front cover.jpg
fiso create "Album - Disc 1.fiso" --from-cue album.cue --disc 1 --disc-total 2
fiso create "Album.fiso" --from-files *.flac --album "Album" --reencode   # same FLAC encoding for every track
fiso rip "Album.fiso" --offset 6                                # secure rip from the CD drive
fiso accuraterip "Album.fiso"

# MISO (MP3)
fiso create "Album.miso" --from-files *.mp3 --album "Album"      # MP3 files stored without re-encoding
fiso create "Album.miso" --from-files *.flac --mp3 v0            # encoded with LAME, V0 VBR
fiso convert "Album.fiso" "Album.miso" --mp3 256                 # FISO to MISO
fiso rip "Album.miso"                                           # rip a CD straight to MP3

# both formats
fiso info   "Album.miso"
fiso verify "Album.miso"
fiso extract "Album.fiso" --format flac --out tracks/
fiso extract "Album.miso" --format mp3 --out tracks/            # MP3 files with ID3 tags and cover
fiso extract "Album.fiso" --format bin-cue --out cd/            # audio CD image for burning software
fiso meta set "Album.fiso" --title "3=New title" --genre Jazz
fiso group *.fiso *.miso                                        # multi-disc albums
```

Run `fiso --help` for every command and option.

## Building from source

Requirements: CMake 3.20 or later, a C++20 compiler (Xcode 14+, GCC 11+ or Visual Studio 2022), Node.js 20 or later and git. libFLAC 1.4.3 is downloaded and linked statically during the first build; LAME 3.100 is downloaded and built as a separate shared library (`build/bin/`), which the tool loads when it encodes MP3.

```sh
# engine, command-line tool and tests
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
cd build && ctest -C Release --output-on-failure

# application, in development mode
cd fiso-explorer && npm install && npm start
```

Installers: `./packaging/macos/build-mac.sh x64|arm64` (on a Mac), `packaging\windows\build-windows.ps1` (on Windows), `./packaging/linux/build-linux.sh` (on Linux). Details in [docs/BUILDING.md](docs/BUILDING.md); the C API is described in [docs/DEVELOPERS.md](docs/DEVELOPERS.md).

## Repository layout

| Folder | Contents |
|---|---|
| [`spec/`](spec/) | FISO v1.0 specification ([English](spec/FISO_FORMAT_v1.0.md), [French](spec/FISO_FORMAT_v1.0_FR.md)), MISO v1.0 specification ([English](spec/MISO_FORMAT_v1.0.md), [French](spec/MISO_FORMAT_v1.0_FR.md)) and JSON schema of the metadata |
| [`libfiso/`](libfiso/) | Reference library (C++20) with a stable C API: [`fiso.h`](libfiso/include/fiso/fiso.h) |
| [`fiso-cli/`](fiso-cli/) | The `fiso` command-line tool, built only on the public C API |
| [`fiso-explorer/`](fiso-explorer/) | FISO & MISO Explorer, the desktop application (Electron), and the macOS Quick Look extension |
| [`tests/`](tests/) | Conformance tests, including a simulated CD drive |
| [`test-files/`](test-files/) | Freely redistributable sample images (synthetic audio) |
| [`packaging/`](packaging/) | Build scripts for the installers |

## Project status

Version 2.0.1 is the current release (2.0.0 added the MISO format). The format, the library and the application are covered by automated tests on macOS, Windows and Linux. CD ripping and the Finder icons have been tested with a simulated drive and are awaiting confirmation on real hardware; please [open an issue](../../issues) if something does not work with your drive.

## Contributing

Bug reports and pull requests are welcome — see [CONTRIBUTING.md](CONTRIBUTING.md).

## License

* Code: [Apache License 2.0](LICENSE).
* Specifications and schema: [CC0 1.0](spec/LICENSE) — implement FISO and MISO in free or commercial software, without royalties.
* Third-party components: libFLAC (BSD-3-Clause, Xiph.Org Foundation), LAME (LGPL-2.0-or-later, shipped as a separate library that you can replace), minimp3 (CC0), Electron (MIT), nlohmann/json (MIT), Instrument Sans (SIL OFL 1.1). See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
* MP3 patents have expired; MP3 encoding and decoding are free to use.
* MusicBrainz data is CC0; artwork from the Cover Art Archive remains subject to its owners' rights. AccurateRip is a service of Illustrate; FISO & MISO Explorer only reads its public database and the check can be turned off in Settings.

© 2026 [Rillettes Studio](https://rillettes-studio.fr)
