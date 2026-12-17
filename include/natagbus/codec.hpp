// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Oleg Kozhevnikov

#pragma once

#include "alias_table.hpp"
#include "cbor_span.hpp"
#include "primitives.hpp"

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace natagbus {

struct frame_header {
    int version = kProtocolVersion;
    int64_t timestamp_ms = 0;
    size_t entry_count = 0;
};

struct entry_header {
    std::string_view tag{};
    uint16_t alias_id = 0;
    bool has_alias = false;
    bool resolved_from_alias = false;
    uint32_t seq = 0;
    tag_intent intent = tag_intent::state;
    signal_quality quality = signal_quality::good;
    size_t field_count = 0;
};

struct decoded_field {
    std::string_view name{};
    uint8_t standard_code = 0;
    tag_value_kind kind = tag_value_kind::trigger;
    signal_unit unit = signal_unit::none;
    double number_value = 0.0;
    bool bool_value = false;
    std::string_view text_value{};
    const uint8_t* bytes_ptr = nullptr;
    size_t bytes_len = 0;
    audio_channel_layout meter_layout = audio_channel_layout::unknown;
    size_t meter_channel_count = 0;
};

class frame_encoder {
public:
    frame_encoder(uint8_t* buffer, size_t capacity) noexcept
        : _w(buffer, capacity) {}

    bool ok() const noexcept { return _w.ok(); }
    size_t size() const noexcept { return _w.size(); }

    bool begin_frame(int64_t timestamp_ms, size_t entry_count) noexcept;

    bool begin_entry(
        std::string_view tag,
        uint32_t seq,
        tag_intent intent,
        signal_quality quality,
        size_t field_count,
        const i_alias_lookup* aliases = nullptr) noexcept;

    bool begin_entry_alias(
        uint16_t alias_id,
        uint32_t seq,
        tag_intent intent,
        signal_quality quality,
        size_t field_count) noexcept;

    bool write_field_trigger(std::string_view field_name) noexcept;
    bool write_field_bool(std::string_view field_name, bool val) noexcept;
    bool write_field_number(std::string_view field_name, double val, signal_unit unit = signal_unit::none) noexcept;
    bool write_field_text(std::string_view field_name, std::string_view val) noexcept;
    bool write_field_bytes(std::string_view field_name, const uint8_t* ptr, size_t len) noexcept;
    bool write_field_vector(std::string_view field_name, const float* vals, size_t count) noexcept;
    bool write_field_audio_meter(
        std::string_view field_name,
        audio_channel_layout layout,
        const audio_channel_meter* channels,
        size_t count) noexcept;

private:
    cbor_writer _w;

    bool write_entry_meta_prefix(uint32_t seq, tag_intent intent, signal_quality quality) noexcept;
    bool write_field_key(std::string_view field_name) noexcept;
};

class frame_decoder {
public:
    frame_decoder(const uint8_t* data, size_t size) noexcept
        : _r(data, size) {}

    bool error() const noexcept { return _r.error(); }
    bool read_frame_header(frame_header& out) noexcept;
    bool next_entry(entry_header& out, const i_alias_lookup* aliases = nullptr) noexcept;

    /// Reads the next field of the current entry.
    /// For audio_meter or vector fields, use read_meter_channel / read_vector_into or pass optional spans.
    bool next_field(
        decoded_field& out,
        audio_channel_meter* meter_out = nullptr,
        size_t meter_cap = 0,
        float* vec_out = nullptr,
        size_t vec_cap = 0,
        size_t* vec_len_out = nullptr) noexcept;

private:
    cbor_reader _r;
    size_t _remaining_entries = 0;
    size_t _remaining_map_pairs = 0;

    bool read_field_value(
        std::string_view field_name,
        decoded_field& out,
        audio_channel_meter* meter_out,
        size_t meter_cap,
        float* vec_out,
        size_t vec_cap,
        size_t* vec_len_out) noexcept;
};

} // namespace natagbus
