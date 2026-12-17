# MISO — MP3 ISO — Open Audio Disc Image Format — Specification v1.0

Status: **Draft for v1.0 freeze** · French translation: [MISO_FORMAT_v1.0_FR.md](MISO_FORMAT_v1.0_FR.md) (the English text is authoritative) · License of this document: **CC0 1.0** (public domain dedication)

The key words MUST, MUST NOT, SHOULD, SHOULD NOT and MAY are to be interpreted as described in RFC 2119.

MISO is the MP3 sibling of FISO. It reuses the FISO container, layout, metadata and picture formats unchanged; this document only states what differs. Read it together with the [FISO specification](FISO_FORMAT_v1.0.md), referred to below as **[FISO]**.

---

## 1. Purpose and scope

A MISO image (`.miso`, MIME type `application/x-miso-image`) stores **one audio disc** (or an equivalent audio timeline built from files) in a single file, like a FISO image, with the audio compressed with **MP3** (MPEG-1, MPEG-2 or MPEG-2.5 Audio Layer III):

* the complete audio programme as gap-less MP3 streams, one per track;
* the disc structure (tracks, indexes, pre-gaps, hidden track one audio, ISRC, MCN, flags and, for discs, the original TOC);
* descriptive metadata, including multi-disc album membership;
* embedded pictures;
* integrity data (SHA-256 of every chunk, of every MP3 stream and of the whole timeline).

MP3 is a lossy format. A MISO image is meant for listening and for portable libraries; the lossless archive of a disc is a FISO image. Converting a FISO image to MISO is a normal operation (§8); the reverse is not (§8.2).

**Naming.** “MISO” stands for *MP3 ISO*: one file holding a whole disc, like an ISO image, with the audio in MP3. A MISO image is not an ISO 9660 file system.

## 2. Conventions

As in [FISO] §2. In this document, *decoded samples* are the samples a decoder outputs for a stream, counted from the first sample of the first audio frame, and the **decoder delay** is the 529 samples of latency of the ISO/IEC 11172-3 synthesis filterbank, which every conforming decoder outputs before the first encoded sample.

## 3. File layout

Identical to [FISO] §3, with these differences:

| Item | FISO | MISO |
|---|---|---|
| `magic` (header offset 0) | `89 46 49 53 4F 0D 0A 0A` (`\x89FISO\r\n\n`) | `89 4D 49 53 4F 0D 0A 0A` (`\x89MISO\r\n\n`) |
| `version_major` / `version_minor` | 1 / 0 | 1 / 0 (MISO versions are independent of FISO versions) |
| Audio chunk type | `FLAC` | `MPEG` (critical, ≥ 1) |

A MISO image MUST NOT contain `FLAC` chunks and a FISO image MUST NOT contain `MPEG` chunks; each is an unknown critical chunk for the other format. All other chunk types (`LAYT`, `META`, `PICT`, `CDTX`, `RLOG`) are those of [FISO] §3.4, with the same rules.

## 4. Audio: segments and the timeline

### 4.1 Timeline and segmentation

As in [FISO] §4.1–4.2: one continuous timeline of `total_samples` samples, cut into segments at every track's INDEX 01 (plus a HTOA segment when present). The pre-gap of track N+1 is stored at the end of track N's segment. Each segment is one `MPEG` chunk.

### 4.2 `MPEG` chunk content

* An MPEG audio Layer III elementary stream: an optional **header frame** followed by audio frames, contiguous, with nothing between them.
* The header frame, if present, is the first frame and is a Xing, Info or VBRI frame. It carries no audio and readers MUST NOT decode it. Writers SHOULD write a LAME `Info` (constant bitrate) or `Xing` (variable bitrate) header frame with the encoder delay and padding, so that a segment saved as an `.mp3` file plays gap-lessly in ordinary players.
* Writers MUST NOT put tags in a segment: no ID3v1, ID3v2, APE or Lyrics tags. Metadata lives in `META`/`PICT`, so editing it never touches audio.
* Free-format bitrates are not allowed. All frames of a segment, and all segments of an image, MUST have the same sample rate, the same number of channels (1 or 2) and the same number of samples per frame.
* Bitrate and stereo mode MAY vary between frames (variable bitrate, joint stereo).

### 4.3 Decoding a segment

A segment record (§5) gives `start_sample`, `length_samples` and `decoder_skip`. To obtain the `length_samples` samples of a segment, a reader decodes the audio frames of the stream (the header frame excluded) and keeps decoded samples `decoder_skip` … `decoder_skip + length_samples − 1`. Decoded samples before and after this range are discarded.

`decoder_skip` counts the encoder delay and the decoder delay. For a stream encoded by LAME with an encoder delay *D* (as written in its LAME header), `decoder_skip = D + 529`; the samples after the range are the encoder padding minus 529. When a stream has no gap-less information (an MP3 file stored as it was received), writers set `decoder_skip = 0` and `length_samples` to the number of decoded samples.

The decoded stream MUST contain at least `decoder_skip + length_samples` samples.

### 4.4 Sample format

MP3 decoders output 16-bit samples here: in the `LAYT` of a MISO image, `bits_per_sample` MUST be 16 and `channels` 1 or 2. The sample rate is the MP3 sample rate (8 kHz … 48 kHz). Writers that encode audio with a higher sample rate MUST resample it (to 48 kHz for multiples of 48 kHz, otherwise 44.1 kHz) and scale every position of the layout accordingly.

## 5. `LAYT` chunk

Identical to [FISO] §5, with these differences:

* `bits_per_sample` = 16, `channels` ∈ {1, 2} (§4.4).
* The `CDDA` flag MUST NOT be set: a MISO image is never written to a CD as it is (§8.3).
* `HAS_TOC` is set only for a TOC read from a physical disc (`PHYSICAL_SOURCE`), which keeps the MusicBrainz Disc ID of the original CD. Writers MUST NOT synthesise a TOC.
* Segment record, bytes 56–59 (reserved in FISO, where they MUST be 0): `decoder_skip` (u32), §4.3. Bytes 60–63 stay reserved (0).
* Segment record `pcm_sha256` (bytes 24–55): see §7.
* `timeline_pcm_sha256` (header bytes 40–71): see §7.

## 6. `META` and `PICT` chunks

`META` follows [FISO] §6 and the same JSON schema (`"schema": "fiso.meta/1"`, `spec/schemas/fiso-meta-1.schema.json`). `PICT`, `CDTX` and `RLOG` follow [FISO] §7.

`provenance.encoding` records how the MP3 streams were produced:

```json
"encoding": { "encoder": "LAME 3.100", "mode": "cbr", "bitrate": 320, "copied_tracks": [4, 5] }
"encoding": { "encoder": "LAME 3.100", "mode": "vbr", "quality": 0 }
```

* `mode`: `cbr` (constant bitrate, `bitrate` in kbit/s) or `vbr` (variable bitrate, `quality` 0 = best … 9);
* `copied_tracks`: tracks whose MP3 frames were copied unchanged from MP3 files (encoded elsewhere, with unknown settings). When absent, every track was encoded by the named encoder with these settings.

An image converted from a FISO image carries `provenance.derived_from` (the FISO file name) and keeps the rest of its provenance, including `rip`.

## 7. Integrity

MP3 decoders are not required to produce bit-identical output: two conforming decoders may differ in the last bits of a sample. MISO therefore hashes the stored MP3 data, not the decoded samples:

* a segment's `pcm_sha256` field holds the SHA-256 of its `MPEG` chunk data (the same value as the chunk table entry);
* `timeline_pcm_sha256` holds the SHA-256 of the concatenation of the segments' 32-byte hashes, in timeline order.

A conformant verifier reports the three independent states of [FISO] §8, with **Intact audio** meaning: every segment hash and the timeline hash match the stored data, and every audio frame decodes without error to at least `decoder_skip + length_samples` samples. **Verified rip** keeps its meaning: it says that the disc was checked against an external reference when it was read, before the audio was encoded.

## 8. Conversions

### 8.1 FISO to MISO

A writer MAY create a MISO image from a FISO image: it decodes the FISO timeline, encodes every segment, and keeps the layout (scaled when resampled, §4.4), the metadata, the pictures, `CDTX` and the provenance, adding `derived_from`. The FISO image is not modified.

### 8.2 MISO to FISO

Writers MUST NOT create a FISO image from a MISO image or from MP3 files. FISO is a lossless archive: a FLAC copy of decoded MP3 would look lossless while holding only what the MP3 kept. The only exception is a temporary CD version (§8.3), which is never kept as a FISO image.

### 8.3 Writing a CD

A MISO image is never CD-DA as it is. To write a CD, a writer decodes the timeline and builds a CD version as described in [FISO] §9 and in the `cd_mastering` rules of [FISO] §6 (track starts moved to CD sectors, end padding, and a format conversion only with the user's consent), then exports it, typically as BIN/CUE. The resulting disc holds the decoded MP3, not the audio of the original disc.

## 9. Writer and reader requirements

As in [FISO] §10–11. Metadata edits MUST copy `MPEG` chunks byte for byte. Readers MUST validate frame headers before decoding and MUST treat a stream that changes sample rate, channel count or frame size as invalid.

## 10. Media type and extension

Extension `.miso`. Suggested MIME type `application/x-miso-image`. Uniform Type Identifier (macOS) `fr.retrospare.miso-image`, conforming to `public.data`. freedesktop.org magic: string `\x89MISO\r\n\n` at offset 0. File managers and thumbnailers SHOULD display the front cover as the icon of a `.miso` file, as for FISO.

## 11. Change history

* 1.0 (draft) — initial version.
