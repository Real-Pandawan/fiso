// Run-time loading of the LAME MP3 encoder. SPDX-License-Identifier: Apache-2.0
#include "lame_api.h"

#include <cstring>
#include <mutex>
#include <type_traits>
#include <string>
#include <vector>

#include "internal.h"

#if defined(_WIN32)
#include <windows.h>
#elif defined(__APPLE__)
#include <dlfcn.h>
#include <mach-o/dyld.h>
#else
#include <dlfcn.h>
#include <unistd.h>
#endif

namespace fiso {

namespace {

#if !defined(_WIN32)
// Folder of the running program: the LAME library ships next to the fiso tool.
std::string programDir() {
#if defined(__APPLE__)
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::string p(size, '\0');
    if (_NSGetExecutablePath(p.data(), &size) != 0) return "";
    p.resize(strlen(p.c_str()));
    return dirName(p);
#else
    std::vector<char> b(4096);
    ssize_t n = readlink("/proc/self/exe", b.data(), b.size() - 1);
    if (n <= 0) return "";
    return dirName(std::string(b.data(), (size_t)n));
#endif
}
#endif

void *openLibrary() {
#if defined(_WIN32)
    // LoadLibrary searches the program's folder first
    return (void *)LoadLibraryW(L"mp3lame.dll");
#else
#if defined(__APPLE__)
    const char *names[] = {"libmp3lame.dylib", "libmp3lame.0.dylib"};
#else
    const char *names[] = {"libmp3lame.so", "libmp3lame.so.0"};
#endif
    std::string dir = programDir();
    for (const char *n : names)
        if (!dir.empty())
            if (void *h = dlopen(joinPath(dir, n).c_str(), RTLD_NOW | RTLD_LOCAL)) return h;
    for (const char *n : names)  // a LAME installed on the system
        if (void *h = dlopen(n, RTLD_NOW | RTLD_LOCAL)) return h;
    return nullptr;
#endif
}

void *symbol(void *lib, const char *name) {
#if defined(_WIN32)
    return (void *)GetProcAddress((HMODULE)lib, name);
#else
    return dlsym(lib, name);
#endif
}

}  // namespace

const LameApi &lameApi() {
    static LameApi api{};
    static bool loaded = false;
    static std::mutex m;
    std::lock_guard<std::mutex> lock(m);
    if (loaded) return api;
    void *lib = openLibrary();
    if (!lib) fail(FISO_E_MP3, "the LAME MP3 encoder (libmp3lame) was not found next to the program");
    bool ok = true;
    auto get = [&](auto &fn, const char *name) {
        fn = reinterpret_cast<std::remove_reference_t<decltype(fn)>>(symbol(lib, name));
        if (!fn) ok = false;
    };
    get(api.init, "lame_init");
    get(api.close, "lame_close");
    get(api.set_in_samplerate, "lame_set_in_samplerate");
    get(api.set_out_samplerate, "lame_set_out_samplerate");
    get(api.set_num_channels, "lame_set_num_channels");
    get(api.set_mode, "lame_set_mode");
    get(api.set_quality, "lame_set_quality");
    get(api.set_bWriteVbrTag, "lame_set_bWriteVbrTag");
    get(api.set_VBR, "lame_set_VBR");
    get(api.set_VBR_quality, "lame_set_VBR_quality");
    get(api.set_brate, "lame_set_brate");
    get(api.init_params, "lame_init_params");
    get(api.encode_buffer_int, "lame_encode_buffer_int");
    get(api.encode_flush, "lame_encode_flush");
    get(api.get_lametag_frame, "lame_get_lametag_frame");
    get(api.get_version, "get_lame_version");
    if (!ok) fail(FISO_E_MP3, "the LAME library found next to the program is incomplete");
    loaded = true;
    return api;
}

}  // namespace fiso
