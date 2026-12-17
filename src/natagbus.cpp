// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Oleg Kozhevnikov

#include "natagbus/codec.hpp"
#include "natagbus/mqtt_path.hpp"

#include <array>
#include <cctype>

namespace natagbus {

namespace {

struct field_entry_map {
    std::string_view name;
    uint8_t code;
};

constexpr std::array<field_entry_map, 17> kStandardFields = {{
    {"val",      static_cast<uint8_t>(field_code::val)},
    {"vol",      static_cast<uint8_t>(field_code::vol)},
    {"mute",     static_cast<uint8_t>(field_code::mute)},
    {"meter",    static_cast<uint8_t>(field_code::meter)},
    {"pan",      static_cast<uint8_t>(field_code::pan)},
    {"tilt",     static_cast<uint8_t>(field_code::tilt)},
    {"dimmer",   static_cast<uint8_t>(field_code::dimmer)},
    {"rgbw",     static_cast<uint8_t>(field_code::rgbw)},
    {"vec",      static_cast<uint8_t>(field_code::vec)},
    {"dmx",      static_cast<uint8_t>(field_code::dmx)},
    {"active",   static_cast<uint8_t>(field_code::active)},
    {"state",    static_cast<uint8_t>(field_code::state)},
    {"duration", static_cast<uint8_t>(field_code::duration)},
    {"solo",     static_cast<uint8_t>(field_code::solo)},
    {"arm",      static_cast<uint8_t>(field_code::arm)},
    {"touch",    static_cast<uint8_t>(field_code::touch)},
    {"delta",    static_cast<uint8_t>(field_code::delta)},
}};

inline bool ascii_iequals(std::string_view a, std::string_view b) noexcept {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
            return false;
    }
    return true;
}

inline bool ascii_icontains(std::string_view haystack, std::string_view needle) noexcept {
    if (needle.empty()) return true;
    if (needle.size() > haystack.size()) return false;
    for (size_t i = 0; i + needle.size() <= haystack.size(); ++i) {
        if (ascii_iequals(haystack.substr(i, needle.size()), needle))
            return true;
    }
    return false;
}

inline std::string_view trim_ascii(std::string_view s) noexcept {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
    return s;
}

} // namespace

bool try_get_field_code(std::string_view name, uint8_t& out_code) noexcept {
    for (const auto& item : kStandardFields) {
        if (item.name == name) {
            out_code = item.code;
            return true;
        }
    }
    return false;
}

bool try_get_field_name(uint8_t code, std::string_view& out_name) noexcept {
    for (const auto& item : kStandardFields) {
        if (item.code == code) {
            out_name = item.name;
            return true;
        }
    }
    return false;
}

size_t sanitize_segment(std::string_view raw, char* out_buf, size_t out_cap) noexcept {
    if (!out_buf || out_cap == 0) return 0;
    auto s = trim_ascii(raw);
    if (s.empty()) {
        if (out_cap >= 1) out_buf[0] = '_';
        if (out_cap >= 2) out_buf[1] = '\0';
        return 1;
    }
    size_t n = s.size() < out_cap ? s.size() : out_cap;
    for (size_t i = 0; i < n; ++i) {
        char ch = s[i];
        out_buf[i] = (ch == '/' || ch == '+' || ch == '#' || ch == '\0') ? '_' : ch;
    }
    if (n < out_cap) out_buf[n] = '\0';
    return n;
}

bool matches_filter(std::string_view filter, std::string_view topic) noexcept {
    auto f = trim_ascii(filter);
    if (f.empty()) return true;
    if (topic.empty()) return false;
    if (ascii_iequals(f, topic)) return true;

    const bool has_plus = f.find('+') != std::string_view::npos;
    const bool has_hash = f.find('#') != std::string_view::npos;

    if (!has_plus && !has_hash) {
        if (f.find('/') == std::string_view::npos) {
            size_t slash = topic.rfind('/');
            if (slash != std::string_view::npos) {
                auto leaf = topic.substr(slash + 1);
                if (ascii_icontains(leaf, f))
                    return true;
            }
        }
        return ascii_icontains(topic, f);
    }

    size_t fi = 0;
    size_t ti = 0;
    while (true) {
        size_t f_next = f.find('/', fi);
        std::string_view f_seg = (f_next == std::string_view::npos) ? f.substr(fi) : f.substr(fi, f_next - fi);

        if (f_seg == "#")
            return true;

        if (ti > topic.size())
            return false;

        size_t t_next = topic.find('/', ti);
        std::string_view t_seg = (t_next == std::string_view::npos) ? topic.substr(ti) : topic.substr(ti, t_next - ti);

        if (f_seg != "+" && !ascii_iequals(f_seg, t_seg))
            return false;

        const bool f_end = (f_next == std::string_view::npos);
        const bool t_end = (t_next == std::string_view::npos);
        if (f_end && t_end) return true;
        if (f_end || t_end) return false;

        fi = f_next + 1;
        ti = t_next + 1;
    }
}

bool frame_encoder::begin_frame(int64_t timestamp_ms, size_t entry_count) noexcept {
    return _w.write_start_array(3)
        && _w.write_int(kProtocolVersion)
        && _w.write_int(timestamp_ms)
        && _w.write_start_array(entry_count);
}

bool frame_encoder::write_entry_meta_prefix(uint32_t seq, tag_intent intent, signal_quality quality) noexcept {
    uint8_t flags = static_cast<uint8_t>(
        (static_cast<uint8_t>(intent) & 0x01u) | ((static_cast<uint8_t>(quality) & 0x03u) << 1));
    return _w.write_uint(kHeaderKeySeq)
        && _w.write_uint(seq)
        && _w.write_uint(kHeaderKeyFlags)
        && _w.write_uint(flags);
}

bool frame_encoder::begin_entry(
    std::string_view tag,
    uint32_t seq,
    tag_intent intent,
    signal_quality quality,
    size_t field_count,
    const i_alias_lookup* aliases) noexcept {
    if (!_w.write_start_map(3 + field_count)) return false;
    if (!_w.write_uint(kHeaderKeyTag)) return false;

    uint16_t alias_id = 0;
    if (aliases && aliases->try_get_id(tag, alias_id)) {
        if (!_w.write_uint(alias_id)) return false;
    } else {
        if (!_w.write_text(tag)) return false;
    }

    return write_entry_meta_prefix(seq, intent, quality);
}

bool frame_encoder::begin_entry_alias(
    uint16_t alias_id,
    uint32_t seq,
    tag_intent intent,
    signal_quality quality,
    size_t field_count) noexcept {
    if (!_w.write_start_map(3 + field_count)) return false;
    if (!_w.write_uint(kHeaderKeyTag) || !_w.write_uint(alias_id)) return false;
    return write_entry_meta_prefix(seq, intent, quality);
}

bool frame_encoder::write_field_key(std::string_view field_name) noexcept {
    uint8_t code = 0;
    if (try_get_field_code(field_name, code))
        return _w.write_uint(code);
    return _w.write_text(field_name);
}

bool frame_encoder::write_field_trigger(std::string_view field_name) noexcept {
    return write_field_key(field_name) && _w.write_null();
}

bool frame_encoder::write_field_bool(std::string_view field_name, bool val) noexcept {
    return write_field_key(field_name) && _w.write_bool(val);
}

bool frame_encoder::write_field_number(std::string_view field_name, double val, signal_unit unit) noexcept {
    if (!write_field_key(field_name)) return false;
    if (unit == signal_unit::none)
        return _w.write_f64(val);
    return _w.write_start_array(2)
        && _w.write_f64(val)
        && _w.write_uint(static_cast<uint64_t>(unit));
}

bool frame_encoder::write_field_text(std::string_view field_name, std::string_view val) noexcept {
    return write_field_key(field_name) && _w.write_text(val);
}

bool frame_encoder::write_field_bytes(std::string_view field_name, const uint8_t* ptr, size_t len) noexcept {
    return write_field_key(field_name) && _w.write_bytes(ptr, len);
}

bool frame_encoder::write_field_vector(std::string_view field_name, const float* vals, size_t count) noexcept {
    if (!write_field_key(field_name) || !_w.write_start_array(count)) return false;
    for (size_t i = 0; i < count; ++i) {
        if (!_w.write_f32(vals[i])) return false;
    }
    return true;
}

bool frame_encoder::write_field_audio_meter(
    std::string_view field_name,
    audio_channel_layout layout,
    const audio_channel_meter* channels,
    size_t count) noexcept {
    if (!write_field_key(field_name) || !_w.write_start_array(2 + count * 3)) return false;
    if (!_w.write_uint(static_cast<uint64_t>(layout)) || !_w.write_uint(count)) return false;
    for (size_t i = 0; i < count; ++i) {
        if (!_w.write_int(to_centi_db(channels[i].rms_db))) return false;
        if (!_w.write_int(to_centi_db(channels[i].peak_db))) return false;
        if (!_w.write_int(to_centi_db(channels[i].input_peak_db))) return false;
    }
    return true;
}

bool frame_decoder::read_frame_header(frame_header& out) noexcept {
    size_t root_len = 0;
    int64_t version = 0;
    if (!_r.read_array_header(root_len) || root_len != 3) return false;
    if (!_r.read_int(version) || version != kProtocolVersion) return false;
    out.version = static_cast<int>(version);
    if (!_r.read_int(out.timestamp_ms)) return false;
    if (!_r.read_array_header(out.entry_count)) return false;
    _remaining_entries = out.entry_count;
    _remaining_map_pairs = 0;
    return true;
}

bool frame_decoder::next_entry(entry_header& out, const i_alias_lookup* aliases) noexcept {
    // Skip any unread trailing fields from previous entry
    while (_remaining_map_pairs > 0) {
        if (!_r.skip_value() || !_r.skip_value()) return false;
        --_remaining_map_pairs;
    }

    if (_remaining_entries == 0) return false;
    --_remaining_entries;

    size_t map_len = 0;
    if (!_r.read_map_header(map_len)) return false;

    out = entry_header{};
    _remaining_map_pairs = map_len;

    // Consume standard wire-order metadata keys (1=tag, 2=seq, 3=flags)
    while (_remaining_map_pairs > 0) {
        cbor_major key_major{};
        uint8_t key_ai = 0;
        if (!_r.peek_header(key_major, key_ai)) return false;
        if (key_major != cbor_major::uint) break;

        // Peek small integer keys 1, 2, 3 without advancing if >= 10
        if (key_ai < kHeaderKeyTag || key_ai > kHeaderKeyFlags) break;

        uint64_t key_code = 0;
        if (!_r.read_uint(key_code)) return false;
        --_remaining_map_pairs;

        if (key_code == kHeaderKeyTag) {
            if (_r.is_text()) {
                if (!_r.read_text(out.tag)) return false;
            } else {
                uint64_t alias_val = 0;
                if (!_r.read_uint(alias_val)) return false;
                out.has_alias = true;
                out.alias_id = static_cast<uint16_t>(alias_val);
                if (aliases && aliases->try_get_tag(out.alias_id, out.tag))
                    out.resolved_from_alias = true;
            }
        } else if (key_code == kHeaderKeySeq) {
            uint64_t seq_val = 0;
            if (!_r.read_uint(seq_val)) return false;
            out.seq = static_cast<uint32_t>(seq_val);
        } else if (key_code == kHeaderKeyFlags) {
            uint64_t flags = 0;
            if (!_r.read_uint(flags)) return false;
            out.intent = static_cast<tag_intent>(flags & 0x01u);
            out.quality = static_cast<signal_quality>((flags >> 1) & 0x03u);
        }
    }

    out.field_count = _remaining_map_pairs;
    return true;
}

bool frame_decoder::next_field(
    decoded_field& out,
    audio_channel_meter* meter_out,
    size_t meter_cap,
    float* vec_out,
    size_t vec_cap,
    size_t* vec_len_out) noexcept {
    if (_remaining_map_pairs == 0) return false;
    --_remaining_map_pairs;

    out = decoded_field{};
    if (_r.is_text()) {
        if (!_r.read_text(out.name)) return false;
    } else {
        uint64_t key_num = 0;
        if (!_r.read_uint(key_num)) return false;
        out.standard_code = static_cast<uint8_t>(key_num);
        if (!try_get_field_name(out.standard_code, out.name))
            out.name = "val";
    }

    return read_field_value(out.name, out, meter_out, meter_cap, vec_out, vec_cap, vec_len_out);
}

bool frame_decoder::read_field_value(
    std::string_view field_name,
    decoded_field& out,
    audio_channel_meter* meter_out,
    size_t meter_cap,
    float* vec_out,
    size_t vec_cap,
    size_t* vec_len_out) noexcept {
    cbor_major major{};
    uint8_t ai = 0;
    if (!_r.peek_header(major, ai)) return false;

    if (major == cbor_major::simple) {
        if (ai == 22) {
            out.kind = tag_value_kind::trigger;
            return _r.read_null();
        }
        if (ai == 20 || ai == 21) {
            out.kind = tag_value_kind::boolean;
            return _r.read_bool(out.bool_value);
        }
        if (ai == 25 || ai == 26 || ai == 27) {
            out.kind = tag_value_kind::number;
            return _r.read_double(out.number_value);
        }
        return _r.skip_value();
    }

    if (major == cbor_major::uint || major == cbor_major::nint) {
        out.kind = tag_value_kind::number;
        return _r.read_double(out.number_value);
    }

    if (major == cbor_major::text) {
        out.kind = tag_value_kind::text;
        return _r.read_text(out.text_value);
    }

    if (major == cbor_major::bytes) {
        out.kind = tag_value_kind::bytes;
        return _r.read_bytes(out.bytes_ptr, out.bytes_len);
    }

    if (major == cbor_major::array) {
        size_t len = 0;
        if (!_r.read_array_header(len)) return false;

        if (field_name == "meter" && len >= 2) {
            uint64_t layout_raw = 0;
            uint64_t ch_count_raw = 0;
            if (!_r.read_uint(layout_raw) || !_r.read_uint(ch_count_raw)) return false;
            out.kind = tag_value_kind::audio_meter;
            out.unit = signal_unit::dbfs;
            out.meter_layout = static_cast<audio_channel_layout>(layout_raw);
            out.meter_channel_count = static_cast<size_t>(ch_count_raw);

            for (size_t c = 0; c < out.meter_channel_count; ++c) {
                int64_t rms_c = 0, peak_c = 0, in_peak_c = 0;
                if (!_r.read_int(rms_c) || !_r.read_int(peak_c) || !_r.read_int(in_peak_c))
                    return false;
                if (meter_out && c < meter_cap) {
                    meter_out[c] = audio_channel_meter{
                        from_centi_db(static_cast<int32_t>(rms_c)),
                        from_centi_db(static_cast<int32_t>(peak_c)),
                        from_centi_db(static_cast<int32_t>(in_peak_c)),
                    };
                }
            }
            return true;
        }

        if (len == 2 && _r.is_number()) {
            double first = 0.0;
            if (!_r.read_double(first)) return false;

            cbor_major second_m{};
            uint8_t second_ai = 0;
            if (!_r.peek_header(second_m, second_ai)) return false;

            if (field_name != "vec" && field_name != "rgbw" && second_m == cbor_major::uint) {
                uint64_t unit_code = 0;
                if (!_r.read_uint(unit_code)) return false;
                out.kind = tag_value_kind::number;
                out.number_value = first;
                out.unit = static_cast<signal_unit>(unit_code);
                return true;
            }

            double second = 0.0;
            if (!_r.read_double(second)) return false;
            out.kind = tag_value_kind::vector;
            if (vec_len_out) *vec_len_out = 2;
            if (vec_out && vec_cap >= 1) vec_out[0] = static_cast<float>(first);
            if (vec_out && vec_cap >= 2) vec_out[1] = static_cast<float>(second);
            return true;
        }

        out.kind = tag_value_kind::vector;
        if (vec_len_out) *vec_len_out = len;
        for (size_t i = 0; i < len; ++i) {
            double val = 0.0;
            if (!_r.read_double(val)) return false;
            if (vec_out && i < vec_cap)
                vec_out[i] = static_cast<float>(val);
        }
        return true;
    }

    return _r.skip_value();
}

} // namespace natagbus
