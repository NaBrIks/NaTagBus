// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Oleg Kozhevnikov

#pragma once

#include <cmath>
#include <cstdint>
#include <string_view>

namespace natagbus {

inline constexpr int kProtocolVersion = 1;
inline constexpr uint8_t kHeaderKeyTag = 1;
inline constexpr uint8_t kHeaderKeySeq = 2;
inline constexpr uint8_t kHeaderKeyFlags = 3;

enum class tag_intent : uint8_t {
    state = 0,
    command = 1,
};

enum class signal_quality : uint8_t {
    good = 0,
    silent = 1,
    stale = 2,
    unavailable = 3,
};

enum class tag_value_kind : uint8_t {
    trigger = 0,
    number = 1,
    boolean = 2,
    text = 3,
    vector = 4,
    audio_meter = 5,
    bytes = 6,
};

enum class signal_unit : uint8_t {
    none = 0,
    percent = 1,
    db = 2,
    dbfs = 3,
    linear = 4,
    normalized = 5,
    midi7 = 6,
    midi14 = 7,
    hz = 8,
    ms = 9,
    seconds = 10,
    deg = 11,
    steps = 12,
    dmx8 = 13,
    celsius = 14,
};

enum class audio_channel_layout : uint8_t {
    unknown = 0,
    mono = 1,
    stereo = 2,
    lcr = 3,
    quad = 4,
    surround51 = 6,
    surround71 = 8,
};

enum class field_code : uint8_t {
    val = 10,
    vol = 11,
    mute = 12,
    meter = 13,
    pan = 14,
    tilt = 15,
    dimmer = 16,
    rgbw = 17,
    vec = 18,
    dmx = 19,
    active = 20,
    state = 21,
    duration = 22,
    solo = 23,
    arm = 24,
    touch = 25,
    delta = 26,
};

struct audio_channel_meter {
    float rms_db = -100.0f;
    float peak_db = -100.0f;
    float input_peak_db = -100.0f;
};

inline int32_t to_centi_db(float db) noexcept {
    float scaled = std::roundf(db * 100.0f);
    if (scaled < -10000.0f) return -10000;
    if (scaled > 3000.0f) return 3000;
    return static_cast<int32_t>(scaled);
}

inline float from_centi_db(int32_t centi_db) noexcept {
    return static_cast<float>(centi_db) / 100.0f;
}

bool try_get_field_code(std::string_view name, uint8_t& out_code) noexcept;
bool try_get_field_name(uint8_t code, std::string_view& out_name) noexcept;

} // namespace natagbus
