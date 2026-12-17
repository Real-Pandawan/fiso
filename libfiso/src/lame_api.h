// LAME (LGPL) is loaded at run time from the folder of the running program, so libfiso and
// everything built on it work without it; only MP3 encoding needs the library.
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <lame.h>

namespace fiso {

struct LameApi {
    decltype(&lame_init) init;
    decltype(&lame_close) close;
    decltype(&lame_set_in_samplerate) set_in_samplerate;
    decltype(&lame_set_out_samplerate) set_out_samplerate;
    decltype(&lame_set_num_channels) set_num_channels;
    decltype(&lame_set_mode) set_mode;
    decltype(&lame_set_quality) set_quality;
    decltype(&lame_set_bWriteVbrTag) set_bWriteVbrTag;
    decltype(&lame_set_VBR) set_VBR;
    decltype(&lame_set_VBR_quality) set_VBR_quality;
    decltype(&lame_set_brate) set_brate;
    decltype(&lame_init_params) init_params;
    decltype(&lame_encode_buffer_int) encode_buffer_int;
    decltype(&lame_encode_flush) encode_flush;
    decltype(&lame_get_lametag_frame) get_lametag_frame;
    decltype(&get_lame_version) get_version;
};

// The loaded library; fails with FISO_E_MP3 when it cannot be found.
const LameApi &lameApi();

}  // namespace fiso
