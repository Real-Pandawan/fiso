# Changelog

All notable changes to this project are documented in this file. Versions follow [Semantic Versioning](https://semver.org/).

## 2.0.1

* Batch creation of MISO images also finds the FISO images in the chosen folders and converts them, keeping their metadata and artwork. In FISO mode they are skipped.
* Finder icons: a copy of the Quick Look extension left by FISO Explorer 1.x is unregistered, so `.miso` files show their cover too.

## 2.0.0

### MISO, the MP3 disc image
* New format: **MISO** (`.miso`), the MP3 counterpart of FISO. Same container, disc layout, pre-gaps, indexes, metadata, artwork and integrity data; the audio is MP3. Specification in `spec/MISO_FORMAT_v1.0.md` (and French).
* MISO images are created from MP3 files (stored without re-encoding), FLAC/WAV files, BIN/CUE, an audio CD, or a FISO image. Encoding uses LAME 3.100: 320 kbps CBR by default, 256 or 192 kbps CBR, or V0 VBR.
* Gap-less: the encoder delay and padding of every track are recorded, so playback and WAV export are sample-exact on the disc timeline.
* Convert a FISO image to MISO ("Convert to MISO", `fiso convert`). The reverse is refused: MP3 audio cannot become lossless again, and FISO images never accept MP3 files.
* Extract MP3 tracks from a MISO image without re-encoding, with ID3v2.4 tags (titles, album, track and disc numbers, ISRC, MusicBrainz identifiers) and the front cover.
* Verification of MISO images: every MP3 frame is decoded to the declared length and the stored data is checked against its SHA-256. AccurateRip is not offered for MISO images.

### FISO & MISO Explorer
* The application is renamed **FISO & MISO Explorer**. Settings of FISO Explorer 1.x are kept.
* New design: neutral graphite and porcelain colours, amber for FISO and teal for MISO, Instrument Sans typeface, a home screen with the two formats side by side, and a cover grid of the open images.
* Creation page: choice of format, MP3 settings, "FISO image" source for MISO, titles and album filled in from the tags of FLAC and MP3 files.
* Batch creation: FISO or MISO images; MP3 albums are skipped in FISO mode.
* Explorer: format badge, MP3 encoding shown, "Convert to MISO" button and menu item (Ctrl/Cmd+Shift+M).
* `.miso` files open from the Finder, Explorer and file managers, and show their cover as the icon in the Finder.
* Installers are named `FISO-MISO-Explorer-<version>-…`.

### Engine and tool
* `fiso create OUT.miso`, `--mp3 320|256|224|192|160|128|v0…v9`, `fiso convert`, `fiso rip OUT.miso`, `fiso extract --format mp3`.
* Plans take `"format": "fiso"|"miso"` and `"mp3"`; reports add `format`, `image_bytes` and `copied_tracks`. New exit code 10 (MP3 error).
* LAME is built as a separate shared library and loaded at run time, only to encode MP3 (LGPL). MP3 decoding uses minimp3 (CC0), included in libfiso.
* The tool, the tests and the LAME library are written to `build/bin/`.

## 1.2.0

* Tabs: each tab is an independent session (home, image, creation, batch). A creation keeps running in its tab while you work in others; the tab shows its progress and a mark when it is done.
* At most 4 images are created (or CDs ripped) at the same time, across all tabs; the others wait for a free slot and can be cancelled while waiting.
* Batch creation: add one or more folders of albums and FISO Explorer finds every album inside, at any depth. Tags and artwork of the files (embedded picture or cover.jpg, folder.jpg…) come first; MusicBrainz completes what they do not say, matching artist, album and number of tracks. When the match is not certain, the image is created from the tags and marked "to check". Images are named "Artist - Album.fiso" in the chosen folder and existing images are never replaced.
* New menu items: New Tab (Ctrl/Cmd+T), Batch Creation (Ctrl/Cmd+Shift+N), Close Tab (Ctrl/Cmd+Shift+W).

* FISO Explorer uses the full window: the left column is gone. A top bar holds the logo (back to the home screen) on the left and Settings and Help on the right.
* Open images are listed on the home screen.
* Settings and Help close with a cross (or Escape) and return to the home screen.
* Settings show the installed version of FISO Explorer and of its engine.

## 1.1.1

* macOS: the front cover now fills the whole file icon in the Finder on Retina displays (it was drawn at half size in a corner).

## 1.1.0

* Creation: optional re-encoding of FLAC sources ("Re-encode FLAC files" in FISO Explorer, `--reencode` in the `fiso` tool, `"flac_passthrough": false` in the API). Every track is then encoded with the same encoder and settings, whatever the origin of the files.
* Images record how their audio frames were produced in `provenance.encoding` (encoder, compression level, tracks copied from FLAC sources).

## 1.0.0

First public release.

### Format

* FISO v1.0 specification (English and French, CC0): container with signature, header CRC and chunk table; `LAYT` disc layout (tracks, indexes, pre-gaps, hidden track one audio, ISRC, MCN, flags, TOC); FLAC audio segments cut at INDEX 01; `META` metadata (`fiso.meta/1`, JSON schema); `PICT` artwork; `CDTX` raw CD-Text; `RLOG` rip log; SHA-256 per chunk.
* Three integrity levels: valid file, intact audio, verified rip.
* Multi-disc albums through a shared album identifier.

### Library and command-line tool

* `libfiso`, a C++20 library with a stable C API (`fiso.h`): create (FLAC/WAV files, CUE sheets, raw CD layout), read, random-access PCM, verify, edit metadata without touching the audio, extract, group discs, MusicBrainz disc ID.
* FLAC files are stored without re-encoding when their frames can be kept as they are.
* `fiso` command-line tool built on the public API, with machine-readable progress.
* Audio CD export (`bin-cue`): a BIN/CUE that any burning software can write. Track starts that do not fall on CD sectors move to the nearest sector without adding gaps; audio that is not 44.1 kHz / 16-bit / stereo is converted only on request; the image itself is never modified.
* CD ripping on macOS, Windows and Linux: secure and fast modes, C2 error pointers, read-offset correction, pre-gap detection through sub-channel Q, hidden track one audio, ISRC, MCN, CD-Text. Linux drives are read with MMC commands through SG_IO, Windows drives through the CD-ROM class driver (no administrator rights needed).
* AccurateRip v1/v2 checksums, database lookup and drive offsets; "verified rip" is recorded only when every track matches.

### FISO Explorer

* Desktop application for macOS (Apple Silicon and Intel), Windows and Linux.
* Create, open, play (gap-less), verify, edit metadata, export tracks, artwork and metadata, convert to a burnable audio CD image.
* MusicBrainz lookup with release covers and track counts; artwork from the Cover Art Archive.
* Front cover shown as the icon of `.fiso` files in the macOS Finder (Quick Look extension); optional freedesktop thumbnailer on Linux.
* Interface in English, French, Spanish, German, Portuguese, Italian, Dutch and Japanese; light and dark themes.

### Quality

* Conformance test suite (237 checks, including simulated CD drives at the reader and MMC command levels) run on macOS, Windows and Linux.
* Freely redistributable sample images in `test-files/`.
