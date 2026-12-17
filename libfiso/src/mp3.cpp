// MP3 audio for MISO images: MPEG frame scanning, the LAME/Xing gapless header, decoding
// (minimp3, CC0) and the ID3v2 tags written on exported tracks.
// SPDX-License-Identifier: Apache-2.0
#define MINIMP3_IMPLEMENTATION
#include "minimp3.h"

#include <algorithm>
#include <cstring>

#include "internal.h"
#include "lame_api.h"

namespace fiso {

// ------------------------------------------------------------------ frame headers
namespace {

struct FrameHeader {
    uint32_t rate = 0, channels = 0, samples = 0, size = 0, kbps = 0;
    bool mpeg1 = false;
};

// Parses a 4-byte MPEG audio frame header. Only Layer III with a known bitrate (no free format).
bool parseHeader(const uint8_t *h, FrameHeader &out) {
    if (h[0] != 0xFF || (h[1] & 0xE0) != 0xE0) return false;
    int version = (h[1] >> 3) & 3;  // 0 = MPEG 2.5, 2 = MPEG 2, 3 = MPEG 1
    int layer = (h[1] >> 1) & 3;    // 1 = Layer III
    int bri = h[2] >> 4, sri = (h[2] >> 2) & 3, pad = (h[2] >> 1) & 1;
    if (version == 1 || layer != 1 || bri == 0 || bri == 15 || sri == 3) return false;
    static const uint16_t br1[16] = {0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 0};
    static const uint16_t br2[16] = {0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0};
    static const uint32_t sr[3] = {44100, 48000, 32000};
    out.mpeg1 = version == 3;
    out.rate = sr[sri] >> (version == 3 ? 0 : version == 2 ? 1 : 2);
    out.kbps = out.mpeg1 ? br1[bri] : br2[bri];
    out.samples = out.mpeg1 ? 1152 : 576;
    out.channels = ((h[3] >> 6) & 3) == 3 ? 1 : 2;
    out.size = (out.mpeg1 ? 144000 : 72000) * out.kbps / out.rate + pad;
    return true;
}

uint32_t be32at(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

// Reads a Xing/Info or VBRI header frame. Returns true when the frame carries no audio.
bool readHeaderFrame(const uint8_t *f, size_t n, const FrameHeader &h, int32_t &delay, int32_t &padding) {
    size_t side = h.mpeg1 ? (h.channels == 1 ? 17 : 32) : (h.channels == 1 ? 9 : 17);
    size_t x = 4 + side;
    if (n >= 36 + 4 && memcmp(f + 36, "VBRI", 4) == 0) return true;
    if (n < x + 8 || (memcmp(f + x, "Xing", 4) != 0 && memcmp(f + x, "Info", 4) != 0)) return false;
    uint32_t flags = be32at(f + x + 4);
    size_t p = x + 8;
    if (flags & 1) p += 4;    // frame count
    if (flags & 2) p += 4;    // byte count
    if (flags & 4) p += 100;  // seek table
    if (flags & 8) p += 4;    // quality
    // LAME extension: 9-byte encoder string … delay and padding as two 12-bit values at +21
    if (n >= p + 24 && (memcmp(f + p, "LAME", 4) == 0 || memcmp(f + p, "Lavc", 4) == 0 || memcmp(f + p, "Lavf", 4) == 0)) {
        const uint8_t *d = f + p + 21;
        delay = (d[0] << 4) | (d[1] >> 4);
        padding = ((d[1] & 0x0F) << 8) | d[2];
    }
    return true;
}

// Size of an ID3v2 tag at the start of a buffer, or 0.
uint64_t id3v2Size(const uint8_t *h, size_t n) {
    if (n < 10 || memcmp(h, "ID3", 3) != 0) return 0;
    uint64_t sz = ((uint64_t)(h[6] & 0x7F) << 21) | ((h[7] & 0x7F) << 14) | ((h[8] & 0x7F) << 7) | (h[9] & 0x7F);
    return 10 + sz + ((h[5] & 0x10) ? 10 : 0);  // footer
}

}  // namespace

uint64_t Mp3Stream::gaplessLength() const {
    uint64_t total = decodedSamples(), s = skip();
    uint64_t tail = enc_padding > (int32_t)kMp3DecoderDelay ? (uint64_t)(enc_padding - (int32_t)kMp3DecoderDelay) : 0;
    if (enc_delay < 0) tail = 0;
    return total > s + tail ? total - s - tail : 0;
}

Mp3Stream scanMp3(File &f, uint64_t base, uint64_t len, bool strict) {
    Mp3Stream st;
    // read the region in blocks; frames are at most 2881 bytes
    const size_t block = 1 << 20;
    std::vector<uint8_t> buf;
    uint64_t buf_at = 0;  // region offset of buf[0]
    auto ensure = [&](uint64_t off, size_t need) -> const uint8_t * {
        if (off + need > len) return nullptr;
        if (off < buf_at || off + need > buf_at + buf.size()) {
            buf_at = off;
            buf.resize((size_t)std::min<uint64_t>(block, len - off));
            f.seek(base + off);
            f.read(buf.data(), buf.size());
            if (buf.size() < need) return nullptr;
        }
        return buf.data() + (off - buf_at);
    };
    uint64_t pos = 0, end = len;
    if (!strict) {
        // ID3v2 at the start, ID3v1 / APE / Lyrics at the end
        if (auto *h = ensure(0, 10)) pos = id3v2Size(h, 10);
        if (len >= 128) {
            if (auto *t = ensure(len - 128, 3); t && memcmp(t, "TAG", 3) == 0) end = len - 128;
        }
        if (end >= 32) {
            if (auto *a = ensure(end - 32, 8); a && memcmp(a, "APETAGEX", 8) == 0) {
                const uint8_t *a2 = ensure(end - 32, 32);
                uint64_t sz = get32(a2 + 12) + ((get32(a2 + 20) & 0x80000000u) ? 32 : 0);
                if (sz <= end) end -= sz;
            }
        }
    }
    bool first = true;
    uint64_t bytes = 0;
    while (pos + 4 <= end) {
        const uint8_t *h = ensure(pos, 4);
        FrameHeader fh;
        if (!h || !parseHeader(h, fh) || pos + fh.size > end) {
            if (strict || (!st.frames.empty() && pos + 4 > end)) {
                if (strict) fail(FISO_E_INTEGRITY, "invalid MPEG frame in an MP3 stream");
                break;
            }
            if (!st.frames.empty() && h && h[0] == 0 && h[1] == 0) break;  // zero padding after the audio
            pos++;                                                         // resynchronise on junk between tags and frames
            continue;
        }
        if (st.rate == 0) {
            st.rate = fh.rate;
            st.channels = fh.channels;
            st.samples_per_frame = fh.samples;
        } else if (fh.rate != st.rate || fh.channels != st.channels || fh.samples != st.samples_per_frame) {
            if (strict) fail(FISO_E_INTEGRITY, "the MP3 stream changes format in the middle");
            pos++;
            continue;
        }
        const uint8_t *fr = ensure(pos, fh.size);
        if (!fr) break;
        if (first) {
            first = false;
            st.audio_begin = pos;
            if (readHeaderFrame(fr, fh.size, fh, st.enc_delay, st.enc_padding)) {
                st.has_header_frame = true;
                pos += fh.size;
                continue;
            }
        }
        st.frames.push_back({pos, fh.size});
        bytes += fh.size;
        pos += fh.size;
    }
    if (st.frames.empty()) fail(FISO_E_FORMAT, "no MP3 (MPEG Layer III) audio found");
    st.audio_end = st.frames.back().first + st.frames.back().second;
    double secs = (double)st.decodedSamples() / st.rate;
    st.avg_kbps = secs > 0 ? (uint32_t)(bytes * 8 / secs / 1000 + 0.5) : 0;
    return st;
}

// ------------------------------------------------------------------ decoding
Mp3Decoder::Mp3Decoder(File &f, uint64_t base, uint64_t len, uint32_t skip, uint64_t length, bool strict)
    : f_(f), base_(base), skip_(skip) {
    st_ = scanMp3(f, base, len, strict);
    rate_ = st_.rate;
    ch_ = st_.channels;
    bps_ = 16;
    total_ = length;
    if ((uint64_t)skip_ + total_ > st_.decodedSamples()) fail(FISO_E_INTEGRITY, "MP3 stream shorter than declared");
    dec_ = new mp3dec_t;
    mp3dec_init((mp3dec_t *)dec_);
    dpos_ = 0;
    // the first output sample of the stream is decoded sample `skip`
    seek(0);
}

Mp3Decoder::~Mp3Decoder() {
    delete (mp3dec_t *)dec_;
}

bool Mp3Decoder::decodeNext() {
    if (frame_ >= st_.frames.size()) return false;
    auto [off, size] = st_.frames[frame_++];
    fbuf_.resize(size);
    f_.seek(base_ + off);
    f_.read(fbuf_.data(), size);
    mp3d_sample_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
    mp3dec_frame_info_t info;
    int n = mp3dec_decode_frame((mp3dec_t *)dec_, fbuf_.data(), (int)size, pcm, &info);
    // A frame whose bit reservoir points before the first decoded frame yields no samples:
    // it still stands for one frame of (silent) output, which keeps positions exact.
    if (info.frame_bytes == 0) fail(FISO_E_INTEGRITY, "MP3 frame could not be decoded");
    bool silent = n == 0;
    if (silent) n = (int)st_.samples_per_frame;
    if (n != (int)st_.samples_per_frame) fail(FISO_E_INTEGRITY, "MP3 frame decoded to an unexpected length");
    size_t old = buf_.size() - bufpos_;
    if (bufpos_) {
        buf_.erase(buf_.begin(), buf_.begin() + (long)bufpos_);
        bufpos_ = 0;
    }
    buf_.resize(old + (size_t)n * ch_);
    int32_t *o = buf_.data() + old;
    if (silent)
        std::fill(o, o + (size_t)n * ch_, 0);
    else
        for (size_t i = 0; i < (size_t)n * ch_; i++) o[i] = pcm[i];
    return true;
}

void Mp3Decoder::seek(uint64_t sample) {
    if (sample > total_) fail(FISO_E_ARG, "seek beyond end of segment");
    uint64_t d = (uint64_t)skip_ + sample;  // decoded-sample index
    uint64_t target = d / st_.samples_per_frame;
    // start a few frames earlier: a frame may use up to 511 bytes of the previous ones
    uint64_t start = target > 10 ? target - 10 : 0;
    mp3dec_init((mp3dec_t *)dec_);
    buf_.clear();
    bufpos_ = 0;
    frame_ = (size_t)start;
    dpos_ = start * st_.samples_per_frame;
    while (dpos_ + st_.samples_per_frame <= d) {
        if (!decodeNext()) fail(FISO_E_INTEGRITY, "MP3 seek beyond end of stream");
        buf_.clear();
        bufpos_ = 0;
        dpos_ += st_.samples_per_frame;
    }
    // drop the part of the frame before `d`
    if (d > dpos_) {
        if (!decodeNext()) fail(FISO_E_INTEGRITY, "MP3 seek beyond end of stream");
        bufpos_ = (size_t)(d - dpos_) * ch_;
        dpos_ = d;
    }
    next_ = sample;
}

size_t Mp3Decoder::read(int32_t *out, size_t frames) {
    frames = (size_t)std::min<uint64_t>(frames, total_ - next_);
    size_t done = 0;
    while (done < frames) {
        if (bufpos_ >= buf_.size()) {
            buf_.clear();
            bufpos_ = 0;
            if (!decodeNext()) break;
        }
        size_t avail = (buf_.size() - bufpos_) / ch_;
        size_t n = std::min(avail, frames - done);
        memcpy(out + done * ch_, buf_.data() + bufpos_, n * ch_ * sizeof(int32_t));
        bufpos_ += n * ch_;
        done += n;
        dpos_ += n;
    }
    next_ += done;
    return done;
}

// ------------------------------------------------------------------ MP3 files as sources
namespace {
class Mp3FileSource : public PcmSource {
  public:
    File f;
    std::unique_ptr<Mp3Decoder> d;
    void seek(uint64_t frame) override {
        if (frame != d->next_) d->seek(frame);
    }
    size_t read(int32_t *out, size_t frames) override { return d->read(out, frames); }
};
}  // namespace

bool isMp3File(const std::string &path) {
    File f = File::open(path, "rb");
    uint8_t h[10] = {0};
    size_t n = f.readSome(h, 10);
    uint64_t pos = id3v2Size(h, n);
    if (pos == 0 && n >= 2 && h[0] == 0xFF && (h[1] & 0xE6) == 0xE2) return true;  // Layer III sync
    if (pos == 0) return false;
    if (pos + 4 > f.size()) return false;
    f.seek(pos);
    uint8_t s[4];
    f.read(s, 4);
    FrameHeader fh;
    return memcmp(s, "fLaC", 4) != 0 && parseHeader(s, fh);
}

std::unique_ptr<PcmSource> openMp3File(const std::string &path) {
    auto s = std::make_unique<Mp3FileSource>();
    s->f = File::open(path, "rb");
    uint64_t size = s->f.size();
    Mp3Stream st = scanMp3(s->f, 0, size, false);
    s->d = std::make_unique<Mp3Decoder>(s->f, 0, size, st.skip(), st.gaplessLength(), false);
    s->rate = st.rate;
    s->channels = st.channels;
    s->bps = 16;
    s->total = st.gaplessLength();
    if (s->total == 0) fail(FISO_E_FORMAT, "'" + path + "': MP3 file without audio");
    return s;
}

// ------------------------------------------------------------------ settings
Mp3Settings Mp3Settings::fromJson(const json &j) {
    Mp3Settings m;
    if (!j.is_object()) return m;
    m.mode = j.value("mode", std::string("cbr"));
    m.bitrate = j.value("bitrate", 320);
    m.quality = j.value("quality", 0);
    static const int allowed[] = {128, 160, 192, 224, 256, 320};
    if (m.mode == "cbr") {
        if (std::find(std::begin(allowed), std::end(allowed), m.bitrate) == std::end(allowed))
            fail(FISO_E_ARG, "MP3 bitrate must be 128, 160, 192, 224, 256 or 320 kbps");
    } else if (m.mode == "vbr") {
        if (m.quality < 0 || m.quality > 9) fail(FISO_E_ARG, "MP3 VBR quality must be 0 (best) to 9");
    } else
        fail(FISO_E_ARG, "MP3 mode must be 'cbr' or 'vbr'");
    return m;
}

json Mp3Settings::toJson() const {
    if (mode == "vbr") return {{"mode", "vbr"}, {"quality", quality}};
    return {{"mode", "cbr"}, {"bitrate", bitrate}};
}

std::string lameVersion() {
    return std::string("LAME ") + lameApi().get_version();
}

// ------------------------------------------------------------------ ID3v2.4 tags for exported tracks
namespace {
void syncsafe(std::vector<uint8_t> &v, uint32_t x) {
    v.push_back((x >> 21) & 0x7F);
    v.push_back((x >> 14) & 0x7F);
    v.push_back((x >> 7) & 0x7F);
    v.push_back(x & 0x7F);
}
void frame(std::vector<uint8_t> &tag, const char *id, const std::vector<uint8_t> &body) {
    tag.insert(tag.end(), id, id + 4);
    syncsafe(tag, (uint32_t)body.size());
    tag.push_back(0);
    tag.push_back(0);
    tag.insert(tag.end(), body.begin(), body.end());
}
void text(std::vector<uint8_t> &tag, const char *id, const std::string &s) {
    if (s.empty()) return;
    std::vector<uint8_t> b = {3};  // UTF-8
    b.insert(b.end(), s.begin(), s.end());
    frame(tag, id, b);
}
void txxx(std::vector<uint8_t> &tag, const std::string &desc, const std::string &s) {
    if (s.empty()) return;
    std::vector<uint8_t> b = {3};
    b.insert(b.end(), desc.begin(), desc.end());
    b.push_back(0);
    b.insert(b.end(), s.begin(), s.end());
    frame(tag, "TXXX", b);
}
std::string str(const json &o, const char *k) {
    return o.is_object() && o.contains(k) && o[k].is_string() ? o[k].get<std::string>() : std::string();
}
}  // namespace

std::vector<uint8_t> mp3WithTags(Image &img, const SegmentRec &seg, bool with_picture) {
    const json &m = img.meta;
    json tm = json::object();
    if (seg.kind == 1 && m.contains("tracks"))
        for (auto &t : m["tracks"])
            if (t.value("number", -1) == seg.track) tm = t;
    const json &al = m.contains("album") ? m["album"] : json::object();
    const json &mb = al.contains("musicbrainz") ? al["musicbrainz"] : json::object();
    const json &d = m["disc"];
    std::vector<uint8_t> fr;
    std::string title = str(tm, "title");
    if (seg.kind == 0 && title.empty()) title = "Hidden track one audio";
    text(fr, "TIT2", title);
    text(fr, "TPE1", str(tm, "artist").empty() ? str(al, "artist") : str(tm, "artist"));
    text(fr, "TALB", str(al, "title"));
    text(fr, "TPE2", str(al, "artist"));
    if (seg.kind == 1) text(fr, "TRCK", std::to_string(seg.track) + "/" + std::to_string(img.layout.tracks.size()));
    text(fr, "TPOS", std::to_string(d.value("number", 1)) + "/" + std::to_string(d.value("total", 1)));
    text(fr, "TSST", str(d, "subtitle"));
    text(fr, "TDRC", str(al, "date"));
    text(fr, "TCON", str(al, "genre"));
    text(fr, "TPUB", str(al, "label"));
    if (seg.kind == 1)
        for (auto &t : img.layout.tracks)
            if (t.number == seg.track) text(fr, "TSRC", t.isrc);
    txxx(fr, "CATALOGNUMBER", str(al, "catalog_number"));
    txxx(fr, "BARCODE", str(al, "barcode"));
    txxx(fr, "MusicBrainz Album Id", str(mb, "release_id"));
    txxx(fr, "MusicBrainz Release Group Id", str(mb, "release_group_id"));
    txxx(fr, "MusicBrainz Album Artist Id", str(mb, "album_artist_id"));
    txxx(fr, "MusicBrainz Disc Id", str(mb, "disc_id"));
    if (tm.contains("musicbrainz")) {
        // the recording id goes in a UFID frame, as MusicBrainz Picard writes it
        std::string rec = str(tm["musicbrainz"], "recording_id");
        if (!rec.empty()) {
            std::string owner = "http://musicbrainz.org";
            std::vector<uint8_t> b(owner.begin(), owner.end());
            b.push_back(0);
            b.insert(b.end(), rec.begin(), rec.end());
            frame(fr, "UFID", b);
        }
        txxx(fr, "MusicBrainz Release Track Id", str(tm["musicbrainz"], "track_id"));
    }
    if (with_picture)
        for (size_t ci : img.pict_chunks) {
            Picture p = img.readPicture(ci);
            if (p.type != 3) continue;
            std::vector<uint8_t> b = {3};
            b.insert(b.end(), p.mime.begin(), p.mime.end());
            b.push_back(0);
            b.push_back((uint8_t)p.type);
            b.push_back(0);  // empty description
            b.insert(b.end(), p.data.begin(), p.data.end());
            frame(fr, "APIC", b);
            break;
        }
    std::vector<uint8_t> out = {'I', 'D', '3', 4, 0, 0};
    const size_t padding = 2048;  // room for later tag edits
    syncsafe(out, (uint32_t)(fr.size() + padding));
    out.insert(out.end(), fr.begin(), fr.end());
    out.insert(out.end(), padding, 0);
    // the stored stream (header frame included, so players stay gap-less) follows as it is
    auto &c = img.chunks[seg.chunk_index];
    size_t head = out.size();
    out.resize(head + (size_t)c.length);
    img.file().seek(c.offset);
    img.file().read(out.data() + head, (size_t)c.length);
    return out;
}

}  // namespace fiso
