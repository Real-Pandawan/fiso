// MISO (MP3 disc image) tests: gap-less timing of encoded tracks, MP3 files stored without
// re-encoding, FISO to MISO conversion, refusals, extraction, editing and corruption.
// Synthetic audio only. SPDX-License-Identifier: Apache-2.0
#include <cmath>
#include <cstring>
#include <filesystem>
#include <iostream>

#include "internal.h"

using namespace fiso;
namespace fs = std::filesystem;

extern int g_fail, g_pass;
extern std::string g_work;
#define CHECK(c)                                                              \
    do {                                                                      \
        if (c)                                                                \
            g_pass++;                                                         \
        else {                                                                \
            g_fail++;                                                         \
            std::cerr << "  FAIL test_miso.cpp:" << __LINE__ << "  " #c "\n"; \
        }                                                                     \
    } while (0)
#define CHECK_EQ(a, b)                                                                                                  \
    do {                                                                                                                \
        auto _a = (a);                                                                                                  \
        auto _b = (b);                                                                                                  \
        if (_a == _b)                                                                                                   \
            g_pass++;                                                                                                   \
        else {                                                                                                          \
            g_fail++;                                                                                                   \
            std::cerr << "  FAIL test_miso.cpp:" << __LINE__ << "  " #a " == " #b "  (" << _a << " vs " << _b << ")\n"; \
        }                                                                                                               \
    } while (0)

namespace {

std::string W(const std::string &n) {
    return (fs::path(g_work) / n).string();
}

void writeWav(const std::string &path, uint32_t rate, uint32_t ch, uint32_t bps, const std::vector<int32_t> &s) {
    uint32_t bytes = (bps + 7) / 8;
    std::vector<uint8_t> h;
    auto str = [&](const char *t) { h.insert(h.end(), t, t + 4); };
    uint32_t data = (uint32_t)(s.size() * bytes);
    str("RIFF");
    put32(h, 36 + data);
    str("WAVE");
    str("fmt ");
    put32(h, 16);
    put16(h, 1);
    put16(h, (uint16_t)ch);
    put32(h, rate);
    put32(h, rate * ch * bytes);
    put16(h, (uint16_t)(ch * bytes));
    put16(h, (uint16_t)bps);
    str("data");
    put32(h, data);
    canonicalBytes(s.data(), s.size(), bps, h);
    File f = File::open(path, "wb");
    f.write(h.data(), h.size());
}

json call(int st, char *r) {
    json j = st == FISO_OK && r ? json::parse(r) : json();
    fiso_free(r);
    return j;
}
json create(const json &plan, int *status = nullptr) {
    char *r = nullptr;
    int st = fiso_create(plan.dump().c_str(), nullptr, nullptr, &r);
    if (status) *status = st;
    if (st && !status) std::cerr << "  create failed: " << fiso_last_error() << "\n";
    return call(st, r);
}
json verify(const std::string &p) {
    char *r = nullptr;
    int st = fiso_verify(p.c_str(), 1, nullptr, nullptr, &r);
    return call(st, r);
}
json info(const std::string &p) {
    fiso_image *img = nullptr;
    if (fiso_open(p.c_str(), &img) != FISO_OK) return json();
    char *s = fiso_info_json(img);
    fiso_close(img);
    return call(FISO_OK, s);
}
json extract(const std::string &p, const json &o, int *status = nullptr) {
    char *r = nullptr;
    int st = fiso_extract(p.c_str(), o.dump().c_str(), nullptr, nullptr, &r);
    if (status) *status = st;
    return call(st, r);
}
bool isMisoFile(const std::string &p) {
    uint8_t h[8] = {0};
    File f = File::open(p, "rb");
    f.readSome(h, 8);
    return memcmp(h, "\x89MISO\r\n\n", 8) == 0;
}
std::vector<int32_t> readAll(const std::string &p) {
    fiso_image *img = nullptr;
    if (fiso_open(p.c_str(), &img) != FISO_OK) return {};
    fiso_format f;
    fiso_get_format(img, &f);
    std::vector<int32_t> v(f.total_samples * f.channels);
    int64_t n = fiso_read_pcm_s32(img, 0, f.total_samples, v.data());
    fiso_close(img);
    if (n != (int64_t)f.total_samples) v.clear();
    return v;
}

// A quiet tone with loud one-sample clicks: the clicks must come back at the same place.
std::vector<int32_t> clicks(size_t frames, uint32_t ch, double rate, const std::vector<size_t> &at, double &phase) {
    std::vector<int32_t> v(frames * ch);
    for (size_t i = 0; i < frames; i++) {
        double s = std::sin(phase) * 1500;
        phase += 2 * 3.14159265358979 * 330 / rate;
        for (uint32_t c = 0; c < ch; c++) v[i * ch + c] = (int32_t)std::lround(s);
    }
    for (size_t p : at)
        for (uint32_t c = 0; c < ch; c++) v[p * ch + c] = 26000;
    return v;
}

// Position of the largest sample of channel 0 in [from, to).
size_t peak(const std::vector<int32_t> &v, uint32_t ch, size_t from, size_t to) {
    size_t best = from;
    for (size_t i = from; i < to && i * ch < v.size(); i++)
        if (std::abs(v[i * ch]) > std::abs(v[best * ch])) best = i;
    return best;
}

}  // namespace

void testMiso() {
    std::cerr << "[MISO: gap-less MP3 tracks with exact positions]\n";
    const uint32_t R = 44100;
    // track lengths that are not multiples of the 1152-sample MP3 frame
    const size_t len[3] = {R * 2 + 123, 50000, 33333};
    const std::vector<size_t> at[3] = {{300, 40000, len[0] - 400}, {700, 25000}, {1200, len[2] - 900}};
    double phase = 0;
    std::vector<int32_t> all;
    json files = json::array();
    for (int t = 0; t < 3; t++) {
        auto v = clicks(len[t], 2, R, at[t], phase);
        all.insert(all.end(), v.begin(), v.end());
        std::string p = W("miso-src-" + std::to_string(t + 1) + ".wav");
        writeWav(p, R, 2, 16, v);
        files.push_back(p);
    }
    json meta = {
        {"album", {{"title", "MISO test"}, {"artist", "Synth"}}},
        {"tracks", {{{"number", 1}, {"title", "Un"}}, {{"number", 2}, {"title", "Deux"}}, {{"number", 3}, {"title", "Trois"}}}}};
    json r =
        create({{"output", W("a.miso")}, {"format", "miso"}, {"meta", meta}, {"source", {{"kind", "files"}, {"files", files}}}});
    CHECK(r.is_object());
    if (!r.is_object()) return;
    CHECK_EQ(r["format"].get<std::string>(), std::string("MISO"));
    CHECK(r["verify"]["valid_file"]["ok"] == true && r["verify"]["intact_audio"]["ok"] == true);
    CHECK_EQ(r["encoding"]["bitrate"].get<int>(), 320);
    CHECK(isMisoFile(W("a.miso")));
    json in = info(W("a.miso"));
    CHECK_EQ(in["format"].get<std::string>(), std::string("MISO"));
    CHECK_EQ(in["audio"]["codec"].get<std::string>(), std::string("MP3"));
    CHECK_EQ(in["audio"]["total_samples"].get<uint64_t>(), (uint64_t)(len[0] + len[1] + len[2]));
    for (int t = 0; t < 3; t++) CHECK_EQ(in["tracks"][t]["length"].get<uint64_t>(), (uint64_t)len[t]);
    CHECK(in["audio"]["bitrate_kbps"].get<int>() >= 300 && in["audio"]["bitrate_kbps"].get<int>() <= 340);
    CHECK(in["cdda"] == false);

    auto dec = readAll(W("a.miso"));
    CHECK_EQ(dec.size(), all.size());
    // every click is back within one sample of its place
    size_t base = 0;
    int clicks_ok = 0, clicks_n = 0;
    for (int t = 0; t < 3; t++) {
        for (size_t p : at[t]) {
            size_t q = peak(dec, 2, base + p - 60, base + p + 60);
            clicks_n++;
            if (q + 1 >= base + p && q <= base + p + 1)
                clicks_ok++;
            else
                std::cerr << "  click at " << base + p << " decoded at " << q << "\n";
        }
        base += len[t];
    }
    CHECK_EQ(clicks_ok, clicks_n);
    // the tone itself is close to the source (320 kbps: well above 30 dB signal to noise)
    // (measured on the first second of track 2, away from the clicks)
    double sig = 0, err = 0;
    for (size_t i = (len[0] + 2000) * 2; i < (len[0] + 22000) * 2; i++) {
        sig += (double)all[i] * all[i];
        err += (double)(dec[i] - all[i]) * (dec[i] - all[i]);
    }
    double snr = 10 * std::log10(sig / std::max(err, 1.0));
    if (snr <= 30) std::cerr << "  SNR " << snr << " dB\n";
    CHECK(snr > 30);

    std::cerr << "[MISO: random access returns the same samples as a full decode]\n";
    {
        fiso_image *img = nullptr;
        CHECK(fiso_open(W("a.miso").c_str(), &img) == FISO_OK);
        bool same = true;
        for (uint64_t start : {0ull, 1ull, 1151ull, 30000ull, 88323ull, 100001ull, 133000ull}) {
            std::vector<int32_t> part(2000 * 2);
            int64_t n = fiso_read_pcm_s32(img, start, 2000, part.data());
            for (int64_t i = 0; i < n * 2; i++)
                if (part[(size_t)i] != dec[start * 2 + (size_t)i]) same = false;
        }
        CHECK(same);
        fiso_close(img);
    }

    std::cerr << "[MISO: MP3 files are stored without re-encoding]\n";
    json x = extract(W("a.miso"), {{"format", "mp3"}, {"out_dir", W("miso-mp3")}});
    CHECK_EQ(x["files"].size(), (size_t)3);
    if (x["files"].size() == 3) {
        auto f1 = readWholeFile(x["files"][0], 64 << 20);
        CHECK(f1.size() > 10 && memcmp(f1.data(), "ID3", 3) == 0);
        CHECK(isMp3File(x["files"][0]));
        json r2 = create({{"output", W("b.miso")}, {"format", "miso"}, {"source", {{"kind", "files"}, {"files", x["files"]}}}});
        CHECK(r2.is_object());
        if (r2.is_object()) {
            CHECK_EQ(r2["copied_tracks"].size(), (size_t)3);
            json i2 = info(W("b.miso"));
            for (int t = 0; t < 3; t++) CHECK_EQ(i2["tracks"][t]["length"].get<uint64_t>(), (uint64_t)len[t]);
            CHECK(readAll(W("b.miso")) == dec);  // the same frames decode to the same samples
        }
        // MP3 files are refused in a FISO image
        int st = 0;
        create({{"output", W("refused.fiso")}, {"source", {{"kind", "files"}, {"files", x["files"]}}}}, &st);
        CHECK_EQ(st, (int)FISO_E_UNSUPPORTED);
        CHECK(std::string(fiso_last_error()).find("[lossy_source]") != std::string::npos);
    }

    std::cerr << "[MISO: conversion from FISO, never the reverse]\n";
    json rf = create({{"output", W("c.fiso")}, {"meta", meta}, {"source", {{"kind", "files"}, {"files", files}}}});
    CHECK(rf.is_object());
    json rc = create({{"output", W("c.miso")},
                      {"format", "miso"},
                      {"mp3", {{"mode", "vbr"}, {"quality", 0}}},
                      {"source", {{"kind", "fiso"}, {"path", W("c.fiso")}}}});
    CHECK(rc.is_object());
    if (rc.is_object()) {
        json ic = info(W("c.miso"));
        CHECK_EQ(ic["meta"]["album"]["title"].get<std::string>(), std::string("MISO test"));
        CHECK_EQ(ic["meta"]["provenance"]["derived_from"].get<std::string>(), std::string("c.fiso"));
        CHECK_EQ(ic["audio"]["encoding"]["mode"].get<std::string>(), std::string("vbr"));
        CHECK_EQ(ic["audio"]["total_samples"].get<uint64_t>(), (uint64_t)(len[0] + len[1] + len[2]));
        CHECK(verify(W("c.miso"))["intact_audio"]["ok"] == true);
    }
    int st = 0;
    create({{"output", W("back.fiso")}, {"source", {{"kind", "fiso"}, {"path", W("a.miso")}}}}, &st);
    CHECK_EQ(st, (int)FISO_E_UNSUPPORTED);
    create({{"output", W("again.miso")}, {"format", "miso"}, {"source", {{"kind", "fiso"}, {"path", W("a.miso")}}}}, &st);
    CHECK_EQ(st, (int)FISO_E_UNSUPPORTED);

    std::cerr << "[MISO: extraction]\n";
    extract(W("a.miso"), {{"format", "flac"}, {"out_dir", W("miso-flac")}}, &st);
    CHECK_EQ(st, (int)FISO_E_UNSUPPORTED);
    extract(W("c.fiso"), {{"format", "mp3"}, {"out_dir", W("fiso-mp3")}}, &st);
    CHECK_EQ(st, (int)FISO_E_UNSUPPORTED);
    json xw = extract(W("a.miso"), {{"format", "wav"}, {"out_dir", W("miso-wav")}, {"tracks", {2}}});
    CHECK_EQ(xw["files"].size(), (size_t)1);
    if (xw["files"].size() == 1) CHECK_EQ(fs::file_size(xw["files"][0].get<std::string>()), (uintmax_t)(44 + len[1] * 4));
    json xb = extract(W("a.miso"), {{"format", "bin-cue"}, {"out_dir", W("miso-cd")}});
    CHECK_EQ(xb["files"].size(), (size_t)2);
    CHECK(xb["cd_conversion"] == true);

    std::cerr << "[MISO: metadata editing keeps the MP3 data]\n";
    {
        json e = {{"meta", {{"album", {{"title", "Renamed"}}}, {"disc", {{"number", 1}, {"total", 1}}}}}};
        CHECK(fiso_edit(W("a.miso").c_str(), e.dump().c_str(), W("a2.miso").c_str(), nullptr, nullptr) == FISO_OK);
        CHECK(isMisoFile(W("a2.miso")));
        CHECK_EQ(info(W("a2.miso"))["meta"]["album"]["title"].get<std::string>(), std::string("Renamed"));
        CHECK(readAll(W("a2.miso")) == dec);
    }

    std::cerr << "[MISO: mono, 48 kHz, hi-res resampled]\n";
    {
        double ph = 0;
        auto mono = clicks(48000 + 77, 1, 48000, {5000}, ph);
        writeWav(W("mono48.wav"), 48000, 1, 16, mono);
        json rm = create({{"output", W("mono.miso")},
                          {"format", "miso"},
                          {"mp3", {{"mode", "cbr"}, {"bitrate", 192}}},
                          {"source", {{"kind", "files"}, {"files", {W("mono48.wav")}}}}});
        CHECK(rm.is_object() && rm["verify"]["intact_audio"]["ok"] == true);
        json im = info(W("mono.miso"));
        CHECK_EQ(im["audio"]["channels"].get<int>(), 1);
        CHECK_EQ(im["audio"]["sample_rate"].get<int>(), 48000);
        CHECK_EQ(im["audio"]["total_samples"].get<uint64_t>(), (uint64_t)(48000 + 77));
        auto dm = readAll(W("mono.miso"));
        size_t q = peak(dm, 1, 4900, 5100);
        CHECK(q + 1 >= 5000 && q <= 5001);

        ph = 0;
        auto hi = clicks(96000 * 2, 2, 96000, {}, ph);
        std::vector<int32_t> hi24(hi.size());
        for (size_t i = 0; i < hi.size(); i++) hi24[i] = hi[i] * 256;
        writeWav(W("hi.wav"), 96000, 2, 24, hi24);
        json rh =
            create({{"output", W("hi.miso")}, {"format", "miso"}, {"source", {{"kind", "files"}, {"files", {W("hi.wav")}}}}});
        CHECK(rh.is_object() && rh["verify"]["intact_audio"]["ok"] == true);
        json ih = info(W("hi.miso"));
        CHECK_EQ(ih["audio"]["sample_rate"].get<int>(), 48000);
        uint64_t n = ih["audio"]["total_samples"].get<uint64_t>();
        CHECK(n + 2 >= 96000 && n <= 96000 + 2);
        bool warned = false;
        for (auto &w : rh["warnings"])
            if (w.get<std::string>().find("[resampled]") != std::string::npos) warned = true;
        CHECK(warned);
    }

    std::cerr << "[MISO: corrupted MP3 data is detected]\n";
    {
        auto b = readWholeFile(W("a.miso"), 64 << 20);
        fiso_image *img = nullptr;
        fiso_open(W("a.miso").c_str(), &img);
        char *s = fiso_info_json(img);
        json ij = json::parse(s);
        fiso_free(s);
        fiso_close(img);
        uint64_t off = 0;
        for (auto &c : ij["chunks"])
            if (c["type"] == "MPEG") {
                off = c["offset"].get<uint64_t>() + c["length"].get<uint64_t>() / 2;
                break;
            }
        b[(size_t)off] ^= 0x5A;
        File f = File::open(W("bad.miso"), "wb");
        f.write(b.data(), b.size());
        f.close();
        json v = verify(W("bad.miso"));
        CHECK(v["valid_file"]["ok"] == false);
        CHECK(v["intact_audio"]["ok"] != true);
    }

    std::cerr << "[MISO: settings are checked]\n";
    create({{"output", W("x.miso")},
            {"format", "miso"},
            {"mp3", {{"mode", "cbr"}, {"bitrate", 300}}},
            {"source", {{"kind", "files"}, {"files", files}}}},
           &st);
    CHECK_EQ(st, (int)FISO_E_ARG);
}
