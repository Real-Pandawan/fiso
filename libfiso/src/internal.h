// libfiso internal C++ API — SPDX-License-Identifier: Apache-2.0
#pragma once

#include "fiso/fiso.h"
#include "../third_party/nlohmann/json.hpp"

#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace fiso {

using json = nlohmann::json;
using Hash = std::array<uint8_t, 32>;

// ---------------------------------------------------------------- errors
struct Error : std::runtime_error {
    int code;
    Error(int c, const std::string &m) : std::runtime_error(m), code(c) {}
};
[[noreturn]] void fail(int code, const std::string &msg);

// ---------------------------------------------------------------- constants
// FISO and MISO share the container; the signature says which audio codec the image holds.
enum class Codec : uint8_t { Flac, Mp3 };
constexpr uint8_t kMagicFiso[8] = {0x89, 'F', 'I', 'S', 'O', 0x0D, 0x0A, 0x0A};
constexpr uint8_t kMagicMiso[8] = {0x89, 'M', 'I', 'S', 'O', 0x0D, 0x0A, 0x0A};
inline const uint8_t *magicFor(Codec c) {
    return c == Codec::Mp3 ? kMagicMiso : kMagicFiso;
}
// Chunk type of the audio segments: "FLAC" in FISO images, "MPEG" in MISO images.
inline const char *segmentChunkType(Codec c) {
    return c == Codec::Mp3 ? "MPEG" : "FLAC";
}
inline const char *formatName(Codec c) {
    return c == Codec::Mp3 ? "MISO" : "FISO";
}
// MP3 decoders output 529 samples of latency before the first encoded sample (LAME convention).
constexpr uint32_t kMp3DecoderDelay = 529;
constexpr uint32_t kHeaderSize = 96;
constexpr uint32_t kEntrySize = 64;
constexpr uint32_t kMaxChunks = 65536;
constexpr uint64_t kMaxMeta = 16ull << 20;
constexpr uint64_t kMaxPict = 64ull << 20;
constexpr uint32_t kSectorSamples = 588;
constexpr uint32_t kChunkCritical = 1;

enum LaytFlags : uint16_t { LF_CDDA = 1, LF_HTOA = 2, LF_PHYSICAL = 4, LF_HAS_TOC = 8, LF_SYNTH_SILENCE = 16 };

// ---------------------------------------------------------------- hashing
class Sha256 {
  public:
    Sha256();
    void update(const void *data, size_t len);
    Hash finish();

  private:
    void block(const uint8_t *p);
    uint32_t h_[8];
    uint8_t buf_[64];
    size_t buflen_ = 0;
    uint64_t total_ = 0;
};
std::string sha1_raw(const std::string &data);  // 20 raw bytes
uint32_t crc32(const void *data, size_t len, uint32_t crc = 0);
std::string hex(const uint8_t *p, size_t n);
inline std::string hex(const Hash &h) {
    return hex(h.data(), h.size());
}

// ---------------------------------------------------------------- binary io
inline void put16(std::vector<uint8_t> &v, uint16_t x) {
    v.push_back(x & 0xff);
    v.push_back(x >> 8);
}
inline void put32(std::vector<uint8_t> &v, uint32_t x) {
    for (int i = 0; i < 4; i++) v.push_back((x >> (8 * i)) & 0xff);
}
inline void put64(std::vector<uint8_t> &v, uint64_t x) {
    for (int i = 0; i < 8; i++) v.push_back((x >> (8 * i)) & 0xff);
}
inline void putz(std::vector<uint8_t> &v, size_t n) {
    v.insert(v.end(), n, 0);
}
inline void putstr(std::vector<uint8_t> &v, const std::string &s, size_t field) {
    for (size_t i = 0; i < field; i++) v.push_back(i < s.size() ? (uint8_t)s[i] : 0);
}
inline uint16_t get16(const uint8_t *p) {
    return (uint16_t)(p[0] | (p[1] << 8));
}
inline uint32_t get32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
inline uint64_t get64(const uint8_t *p) {
    return (uint64_t)get32(p) | ((uint64_t)get32(p + 4) << 32);
}
std::string getstr(const uint8_t *p, size_t field);  // stops at NUL

// ---------------------------------------------------------------- files
class File {
  public:
    File() = default;
    ~File();
    File(const File &) = delete;
    File &operator=(const File &) = delete;
    File(File &&o) noexcept : f_(o.f_), path_(std::move(o.path_)) { o.f_ = nullptr; }
    File &operator=(File &&o) noexcept;
    static File open(const std::string &path, const char *mode);  // throws
    bool isOpen() const { return f_ != nullptr; }
    void seek(uint64_t pos);
    uint64_t tell();
    uint64_t size();
    void read(void *buf, size_t n);         // exact, throws
    size_t readSome(void *buf, size_t n);   // may return less at EOF
    void write(const void *buf, size_t n);  // exact, throws
    void sync();
    void close();
    const std::string &path() const { return path_; }

  private:
    FILE *f_ = nullptr;
    std::string path_;
};
bool pathExists(const std::string &p);
void removeFile(const std::string &p) noexcept;
void renameReplace(const std::string &from, const std::string &to, bool overwrite);  // atomic
std::string tempPathFor(const std::string &target);
std::string joinPath(const std::string &dir, const std::string &name);
std::string dirName(const std::string &p);
std::string baseName(const std::string &p);
std::vector<uint8_t> readWholeFile(const std::string &p, uint64_t max);
void makeDirs(const std::string &p);

// ---------------------------------------------------------------- misc
std::string uuid4();
std::string nowIso8601();
std::string sanitizeFilename(const std::string &s);
std::string msf(uint64_t sectors);  // mm:ss:ff

// ---------------------------------------------------------------- layout model
struct TrackRec {
    uint8_t number = 0, flags = 0;
    uint16_t first_index = 0, index_count = 0;
    uint64_t start = 0, length = 0;
    std::string isrc;
};
struct IndexRec {
    uint8_t track = 0, index = 0;
    uint64_t pos = 0;
};
struct SegmentRec {
    uint32_t chunk_index = 0;
    uint8_t kind = 1, track = 0;
    uint64_t start = 0, length = 0;
    Hash sha{};
    uint32_t skip = 0;  // MISO: decoded samples to drop at the start of the stream (encoder + decoder delay)
};
struct TocRec {
    uint8_t track = 0, control = 0, adr = 1, session = 1;
    int32_t lba = 0;
    uint8_t stored = 1;
};

struct Layout {
    Codec codec = Codec::Flac;
    uint16_t flags = 0;
    uint32_t rate = 44100;
    uint8_t channels = 2, bps = 16;
    uint8_t first_track = 1, last_track = 1;
    int32_t start_lba = 0;
    uint64_t total = 0;
    Hash timeline_sha{};
    std::string mcn;
    std::vector<TrackRec> tracks;
    std::vector<IndexRec> indexes;
    std::vector<SegmentRec> segments;
    std::vector<TocRec> toc;

    uint32_t bytesPerSample() const { return (bps + 7) / 8; }
    uint64_t pcmBytes() const { return total * channels * bytesPerSample(); }
    bool cdda() const { return flags & LF_CDDA; }
    const IndexRec *findIndex(uint8_t track, uint8_t idx) const;
};
std::vector<uint8_t> serializeLayout(const Layout &l);
Layout parseLayout(const uint8_t *p, size_t n, Codec codec = Codec::Flac);  // structural validation
bool computeCddaFlag(const Layout &l);
std::string musicbrainzDiscId(const Layout &l, std::string *toc_string);

struct Picture {
    uint32_t type = 3;
    std::string mime, desc;
    uint32_t width = 0, height = 0, depth = 0, colors = 0;
    std::vector<uint8_t> data;
};
std::vector<uint8_t> serializePicture(const Picture &p);
Picture parsePicture(const uint8_t *p, size_t n);
Picture pictureFromFile(const std::string &path, uint32_t type);  // sniffs & validates
const char *pictureTypeName(uint32_t t);

json normalizeMeta(const json &in, const Layout &l, bool fill_provenance);
void validateMeta(const json &m, const Layout &l);  // throws FISO_E_FORMAT

// ---------------------------------------------------------------- canonical pcm
// Appends canonical little-endian bytes of `frames` interleaved samples.
void canonicalBytes(const int32_t *s, size_t samples, uint32_t bps, std::vector<uint8_t> &out);

// ---------------------------------------------------------------- progress
struct Progress {
    fiso_progress_fn cb = nullptr;
    void *user = nullptr;
    void operator()(const char *phase, uint64_t done, uint64_t total) const {
        if (cb && cb(user, phase, done, total)) fail(FISO_E_CANCELLED, "operation cancelled");
    }
};

// ---------------------------------------------------------------- reading
struct ChunkEntry {
    std::string type;
    uint32_t flags = 0;
    uint64_t offset = 0, length = 0;
    Hash sha{};
    uint32_t version = 1;
};

// Decodes one audio stream to interleaved int32 samples.
class AudioDecoder {
  public:
    virtual ~AudioDecoder() = default;
    virtual void seek(uint64_t sample) = 0;
    virtual size_t read(int32_t *out, size_t frames) = 0;  // returns < frames only at the end
    uint32_t rate() const { return rate_; }
    uint32_t channels() const { return ch_; }
    uint32_t bps() const { return bps_; }
    uint64_t totalSamples() const { return total_; }
    uint32_t rate_ = 0, ch_ = 0, bps_ = 0;
    uint64_t total_ = 0;
    uint64_t next_ = 0;  // next sample read() will return
};

class Image {
  public:
    static std::unique_ptr<Image> open(const std::string &path);
    ~Image();

    std::string path;
    uint16_t vmajor = 0, vminor = 0;
    uint64_t file_size = 0;
    std::vector<ChunkEntry> chunks;
    Layout layout;
    json meta;
    std::string meta_raw;
    std::vector<size_t> pict_chunks;
    std::vector<std::string> warnings;

    std::vector<uint8_t> readChunk(size_t idx, uint64_t max);
    Picture readPicture(size_t chunk_idx);
    const SegmentRec *segmentForTrack(uint8_t number) const;

    // Random-access PCM (interleaved int32)
    size_t readPcm(uint64_t start, size_t frames, int32_t *out);
    // A new decoder for one segment, checked against the layout.
    std::unique_ptr<AudioDecoder> openSegment(const SegmentRec &s);
    File &file() { return file_; }
    Codec codec() const { return layout.codec; }

  private:
    Image() = default;
    File file_;
    std::vector<std::unique_ptr<AudioDecoder>> decoders_;
};

// Decodes a FLAC stream that lives in [base, base+len) of an open file.
class FlacDecoder : public AudioDecoder {
  public:
    FlacDecoder(File &f, uint64_t base, uint64_t len);
    ~FlacDecoder() override;
    void seek(uint64_t sample) override;
    size_t read(int32_t *out, size_t frames) override;
    const uint8_t *md5() const { return md5_; }
    bool md5Ok();  // only meaningful after decoding the whole stream from 0
    // internal state used by callbacks
    File &f_;
    uint64_t base_, len_, pos_ = 0;
    std::vector<int32_t> buf_;
    size_t bufpos_ = 0;
    uint8_t md5_[16]{};
    bool error_ = false;
    std::string errmsg_;

  private:
    void *dec_ = nullptr;
    bool fill();
};

// ---------------------------------------------------------------- MP3 (MISO images)
// An MPEG audio stream (Layer III) inside [base, base+len) of a file: its frames, and the
// gapless information of a LAME/Xing header when there is one.
struct Mp3Stream {
    uint32_t rate = 0, channels = 0, samples_per_frame = 0;
    std::vector<std::pair<uint64_t, uint32_t>> frames;  // audio frames: offset from base, size
    uint64_t audio_begin = 0;                           // first byte kept when copying (header frame included)
    uint64_t audio_end = 0;                             // end of the last audio frame
    bool has_header_frame = false;                      // Xing / Info / VBRI frame before the audio
    int32_t enc_delay = -1, enc_padding = -1;           // LAME tag, -1 when absent
    uint32_t avg_kbps = 0;
    uint64_t decodedSamples() const { return (uint64_t)frames.size() * samples_per_frame; }
    // Samples to drop at the start and the gapless length, as players that honour the LAME tag do.
    uint32_t skip() const { return enc_delay >= 0 ? (uint32_t)enc_delay + kMp3DecoderDelay : 0; }
    uint64_t gaplessLength() const;
};
// strict: the region must be one clean stream (a MISO segment); otherwise tags and junk are skipped.
Mp3Stream scanMp3(File &f, uint64_t base, uint64_t len, bool strict);

class Mp3Decoder : public AudioDecoder {
  public:
    Mp3Decoder(File &f, uint64_t base, uint64_t len, uint32_t skip, uint64_t length, bool strict);
    ~Mp3Decoder() override;
    void seek(uint64_t sample) override;
    size_t read(int32_t *out, size_t frames) override;
    const Mp3Stream &stream() const { return st_; }

  private:
    File &f_;
    uint64_t base_;
    uint32_t skip_;
    Mp3Stream st_;
    void *dec_ = nullptr;
    size_t frame_ = 0;   // next frame to decode
    uint64_t dpos_ = 0;  // decoded-sample index of buf_[bufpos_]
    std::vector<int32_t> buf_;
    size_t bufpos_ = 0;
    std::vector<uint8_t> fbuf_;
    bool decodeNext();
};

struct Mp3Settings {
    std::string mode = "cbr";  // "cbr" or "vbr"
    int bitrate = 320;         // kbps, CBR
    int quality = 0;           // VBR quality, 0 (best) … 9
    static Mp3Settings fromJson(const json &j);
    json toJson() const;
};
std::string lameVersion();
std::vector<uint8_t> mp3WithTags(Image &img, const SegmentRec &seg, bool with_picture);

// ---------------------------------------------------------------- writing
class ContainerWriter {
  public:
    ContainerWriter(const std::string &target, bool overwrite, Codec codec = Codec::Flac);
    ~ContainerWriter();
    size_t begin(const char *type, uint32_t flags);  // returns chunk index
    void end();                                      // closes current chunk, hashes it
    size_t addChunk(const char *type, uint32_t flags, const std::vector<uint8_t> &data);
    size_t copyChunk(Image &src, size_t idx, const Progress &prog);
    File &file() { return file_; }
    uint64_t chunkBase() const { return cur_base_; }
    void finish();  // table, header, fsync, atomic rename
    const std::vector<ChunkEntry> &entries() const { return entries_; }
    uint64_t finalSize() const { return final_size_; }

  private:
    std::string target_, tmp_;
    bool overwrite_;
    Codec codec_;
    File file_;
    std::vector<ChunkEntry> entries_;
    bool open_chunk_ = false, finished_ = false;
    uint64_t cur_base_ = 0, final_size_ = 0;
    void align();
};

// ---------------------------------------------------------------- sources
class PcmSource {
  public:
    virtual ~PcmSource() = default;
    uint32_t rate = 0, channels = 0, bps = 0;
    uint64_t total = 0;  // frames
    virtual void seek(uint64_t frame) = 0;
    virtual size_t read(int32_t *out, size_t frames) = 0;
};
std::unique_ptr<PcmSource> openWav(const std::string &path);
std::unique_ptr<PcmSource> openRawCdda(const std::string &path, bool big_endian);
std::unique_ptr<PcmSource> openFlacFile(const std::string &path);
std::unique_ptr<PcmSource> openMp3File(const std::string &path);
bool isMp3File(const std::string &path);
std::unique_ptr<PcmSource> openAnyAudio(const std::string &path);  // by content sniffing

// ---------------------------------------------------------------- operations
json createImage(const json &plan, const Progress &prog);
json verifyImage(const std::string &path, bool deep, const Progress &prog);
void editImage(const std::string &path, const json &edit, const std::string &out, const Progress &prog);
json extractImage(const std::string &path, const json &opts, const Progress &prog);
json groupImages(const std::vector<std::string> &paths);
json infoJson(Image &img);
std::string buildCue(Image &img, const std::string &bin_name);
std::vector<uint8_t> flacWithTags(Image &img, const SegmentRec &seg, bool with_picture);

}  // namespace fiso
