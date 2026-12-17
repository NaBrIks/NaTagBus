// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Oleg Kozhevnikov

#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace natagbus {

enum class cbor_major : uint8_t {
    uint = 0,
    nint = 1,
    bytes = 2,
    text = 3,
    array = 4,
    map = 5,
    tag = 6,
    simple = 7,
};

class cbor_writer {
public:
    cbor_writer(uint8_t* buffer, size_t capacity) noexcept
        : _buf(buffer), _cap(capacity) {}

    bool ok() const noexcept { return !_overflow && _buf != nullptr; }
    size_t size() const noexcept { return _pos; }

    bool write_uint(uint64_t val) noexcept { return write_type_arg(cbor_major::uint, val); }

    bool write_int(int64_t val) noexcept {
        if (val >= 0) return write_uint(static_cast<uint64_t>(val));
        return write_type_arg(cbor_major::nint, static_cast<uint64_t>(-1 - val));
    }

    bool write_bool(bool v) noexcept { return push_byte(v ? 0xF5 : 0xF4); }
    bool write_null() noexcept { return push_byte(0xF6); }

    bool write_f32(float v) noexcept {
        uint32_t bits = 0;
        std::memcpy(&bits, &v, sizeof(bits));
        if (!push_byte(0xFA)) return false;
        return push_be32(bits);
    }

    bool write_f64(double v) noexcept {
        uint64_t bits = 0;
        std::memcpy(&bits, &v, sizeof(bits));
        if (!push_byte(0xFB)) return false;
        return push_be64(bits);
    }

    bool write_bytes(const uint8_t* data, size_t len) noexcept {
        if (!write_type_arg(cbor_major::bytes, len)) return false;
        return push_raw(data, len);
    }

    bool write_text(std::string_view sv) noexcept {
        if (!write_type_arg(cbor_major::text, sv.size())) return false;
        return push_raw(reinterpret_cast<const uint8_t*>(sv.data()), sv.size());
    }

    bool write_start_array(size_t len) noexcept { return write_type_arg(cbor_major::array, len); }
    bool write_start_map(size_t len) noexcept { return write_type_arg(cbor_major::map, len); }

private:
    uint8_t* _buf = nullptr;
    size_t _cap = 0;
    size_t _pos = 0;
    bool _overflow = false;

    bool push_byte(uint8_t b) noexcept {
        if (_overflow || !_buf || _pos >= _cap) {
            _overflow = true;
            return false;
        }
        _buf[_pos++] = b;
        return true;
    }

    bool push_be16(uint16_t v) noexcept {
        return push_byte(static_cast<uint8_t>(v >> 8)) && push_byte(static_cast<uint8_t>(v & 0xFF));
    }

    bool push_be32(uint32_t v) noexcept {
        return push_be16(static_cast<uint16_t>(v >> 16)) && push_be16(static_cast<uint16_t>(v & 0xFFFF));
    }

    bool push_be64(uint64_t v) noexcept {
        return push_be32(static_cast<uint32_t>(v >> 32)) && push_be32(static_cast<uint32_t>(v & 0xFFFFFFFFu));
    }

    bool push_raw(const uint8_t* data, size_t len) noexcept {
        if (len == 0) return ok();
        if (_overflow || !_buf || !data || _pos + len > _cap) {
            _overflow = true;
            return false;
        }
        std::memcpy(_buf + _pos, data, len);
        _pos += len;
        return true;
    }

    bool write_type_arg(cbor_major mt, uint64_t arg) noexcept {
        uint8_t hi = static_cast<uint8_t>(static_cast<uint8_t>(mt) << 5);
        if (arg < 24) return push_byte(static_cast<uint8_t>(hi | arg));
        if (arg <= 0xFFu) return push_byte(static_cast<uint8_t>(hi | 24)) && push_byte(static_cast<uint8_t>(arg));
        if (arg <= 0xFFFFu) return push_byte(static_cast<uint8_t>(hi | 25)) && push_be16(static_cast<uint16_t>(arg));
        if (arg <= 0xFFFFFFFFu) return push_byte(static_cast<uint8_t>(hi | 26)) && push_be32(static_cast<uint32_t>(arg));
        return push_byte(static_cast<uint8_t>(hi | 27)) && push_be64(arg);
    }
};

class cbor_reader {
public:
    cbor_reader(const uint8_t* data, size_t size) noexcept
        : _data(data), _size(size) {}

    bool eof() const noexcept { return _pos >= _size; }
    bool error() const noexcept { return _err; }
    size_t position() const noexcept { return _pos; }

    bool peek_header(cbor_major& major, uint8_t& ai) const noexcept {
        if (!_data || _pos >= _size) return false;
        uint8_t b = _data[_pos];
        major = static_cast<cbor_major>(b >> 5);
        ai = b & 0x1F;
        return true;
    }

    bool is_null() const noexcept {
        return _data && _pos < _size && _data[_pos] == 0xF6;
    }

    bool is_bool() const noexcept {
        return _data && _pos < _size && (_data[_pos] == 0xF4 || _data[_pos] == 0xF5);
    }

    bool is_text() const noexcept {
        cbor_major m{};
        uint8_t ai = 0;
        return peek_header(m, ai) && m == cbor_major::text && ai != 31;
    }

    bool is_number() const noexcept {
        cbor_major m{};
        uint8_t ai = 0;
        if (!peek_header(m, ai)) return false;
        if (m == cbor_major::uint || m == cbor_major::nint) return true;
        return m == cbor_major::simple && (ai == 25 || ai == 26 || ai == 27);
    }

    bool read_uint(uint64_t& out) noexcept {
        cbor_major m{};
        uint64_t arg = 0;
        if (!read_type_arg(m, arg) || m != cbor_major::uint) {
            _err = true;
            return false;
        }
        out = arg;
        return true;
    }

    bool read_int(int64_t& out) noexcept {
        cbor_major m{};
        uint64_t arg = 0;
        if (!read_type_arg(m, arg)) return false;
        if (m == cbor_major::uint) {
            if (arg > static_cast<uint64_t>(INT64_MAX)) {
                _err = true;
                return false;
            }
            out = static_cast<int64_t>(arg);
            return true;
        }
        if (m == cbor_major::nint) {
            if (arg > static_cast<uint64_t>(INT64_MAX)) {
                _err = true;
                return false;
            }
            out = -1 - static_cast<int64_t>(arg);
            return true;
        }
        _err = true;
        return false;
    }

    bool read_bool(bool& out) noexcept {
        if (_err || !_data || _pos >= _size) {
            _err = true;
            return false;
        }
        uint8_t b = _data[_pos++];
        if (b == 0xF5) { out = true; return true; }
        if (b == 0xF4) { out = false; return true; }
        _err = true;
        return false;
    }

    bool read_null() noexcept {
        if (_err || !_data || _pos >= _size || _data[_pos] != 0xF6) {
            _err = true;
            return false;
        }
        ++_pos;
        return true;
    }

    bool read_double(double& out) noexcept {
        cbor_major m{};
        uint8_t ai = 0;
        if (!peek_header(m, ai)) {
            _err = true;
            return false;
        }
        if (m == cbor_major::uint || m == cbor_major::nint) {
            int64_t iv = 0;
            if (!read_int(iv)) return false;
            out = static_cast<double>(iv);
            return true;
        }
        if (m == cbor_major::simple) {
            if (ai == 25) {
                ++_pos;
                uint16_t h = 0;
                if (!read_be16(h)) return false;
                out = decode_half(h);
                return true;
            }
            if (ai == 26) {
                ++_pos;
                uint32_t bits = 0;
                if (!read_be32(bits)) return false;
                float f = 0.0f;
                std::memcpy(&f, &bits, sizeof(f));
                out = static_cast<double>(f);
                return true;
            }
            if (ai == 27) {
                ++_pos;
                uint64_t bits = 0;
                if (!read_be64(bits)) return false;
                std::memcpy(&out, &bits, sizeof(out));
                return true;
            }
        }
        _err = true;
        return false;
    }

    bool read_text(std::string_view& out) noexcept {
        cbor_major m{};
        uint64_t len = 0;
        if (!read_type_arg(m, len) || m != cbor_major::text) {
            _err = true;
            return false;
        }
        if (len > _size - _pos) {
            _err = true;
            return false;
        }
        out = std::string_view(reinterpret_cast<const char*>(_data + _pos), static_cast<size_t>(len));
        _pos += static_cast<size_t>(len);
        return true;
    }

    bool read_bytes(const uint8_t*& out_ptr, size_t& out_len) noexcept {
        cbor_major m{};
        uint64_t len = 0;
        if (!read_type_arg(m, len) || m != cbor_major::bytes) {
            _err = true;
            return false;
        }
        if (len > _size - _pos) {
            _err = true;
            return false;
        }
        out_ptr = _data + _pos;
        out_len = static_cast<size_t>(len);
        _pos += out_len;
        return true;
    }

    bool read_array_header(size_t& out_len) noexcept {
        cbor_major m{};
        uint64_t len = 0;
        if (!read_type_arg(m, len) || m != cbor_major::array) {
            _err = true;
            return false;
        }
        out_len = static_cast<size_t>(len);
        return true;
    }

    bool read_map_header(size_t& out_len) noexcept {
        cbor_major m{};
        uint64_t len = 0;
        if (!read_type_arg(m, len) || m != cbor_major::map) {
            _err = true;
            return false;
        }
        out_len = static_cast<size_t>(len);
        return true;
    }

    bool skip_value(int depth = 0) noexcept {
        if (depth > 16) {
            _err = true;
            return false;
        }
        cbor_major m{};
        uint8_t ai = 0;
        if (!peek_header(m, ai)) {
            _err = true;
            return false;
        }
        if (ai == 31) {
            _err = true;
            return false;
        }
        uint64_t arg = 0;
        if (!read_type_arg(m, arg)) return false;

        switch (m) {
            case cbor_major::uint:
            case cbor_major::nint:
            case cbor_major::simple:
                return true;
            case cbor_major::bytes:
            case cbor_major::text:
                if (arg > _size - _pos) { _err = true; return false; }
                _pos += static_cast<size_t>(arg);
                return true;
            case cbor_major::array:
                for (uint64_t i = 0; i < arg; ++i) {
                    if (!skip_value(depth + 1)) return false;
                }
                return true;
            case cbor_major::map:
                for (uint64_t i = 0; i < arg; ++i) {
                    if (!skip_value(depth + 1) || !skip_value(depth + 1)) return false;
                }
                return true;
            case cbor_major::tag:
                return skip_value(depth + 1);
        }
        _err = true;
        return false;
    }

private:
    const uint8_t* _data = nullptr;
    size_t _size = 0;
    size_t _pos = 0;
    bool _err = false;

    bool read_u8(uint8_t& out) noexcept {
        if (_pos >= _size) { _err = true; return false; }
        out = _data[_pos++];
        return true;
    }

    bool read_be16(uint16_t& out) noexcept {
        if (_pos + 2 > _size) { _err = true; return false; }
        out = static_cast<uint16_t>((static_cast<uint16_t>(_data[_pos]) << 8) | _data[_pos + 1]);
        _pos += 2;
        return true;
    }

    bool read_be32(uint32_t& out) noexcept {
        if (_pos + 4 > _size) { _err = true; return false; }
        out = (static_cast<uint32_t>(_data[_pos]) << 24)
            | (static_cast<uint32_t>(_data[_pos + 1]) << 16)
            | (static_cast<uint32_t>(_data[_pos + 2]) << 8)
            | static_cast<uint32_t>(_data[_pos + 3]);
        _pos += 4;
        return true;
    }

    bool read_be64(uint64_t& out) noexcept {
        uint32_t hi = 0, lo = 0;
        if (!read_be32(hi) || !read_be32(lo)) return false;
        out = (static_cast<uint64_t>(hi) << 32) | lo;
        return true;
    }

    bool read_type_arg(cbor_major& major, uint64_t& arg) noexcept {
        uint8_t initial = 0;
        if (!read_u8(initial)) return false;
        major = static_cast<cbor_major>(initial >> 5);
        uint8_t ai = initial & 0x1F;
        if (ai < 24) { arg = ai; return true; }
        if (ai == 24) { uint8_t v = 0; if (!read_u8(v)) return false; arg = v; return true; }
        if (ai == 25) { uint16_t v = 0; if (!read_be16(v)) return false; arg = v; return true; }
        if (ai == 26) { uint32_t v = 0; if (!read_be32(v)) return false; arg = v; return true; }
        if (ai == 27) { uint64_t v = 0; if (!read_be64(v)) return false; arg = v; return true; }
        _err = true;
        return false;
    }

    static double decode_half(uint16_t h) noexcept {
        uint32_t sign = (h & 0x8000u) >> 15;
        uint32_t exp = (h & 0x7C00u) >> 10;
        uint32_t frac = h & 0x03FFu;
        double val = 0.0;
        if (exp == 0) {
            val = std::ldexp(static_cast<double>(frac), -24);
        } else if (exp == 31) {
            val = frac == 0 ? INFINITY : NAN;
        } else {
            val = std::ldexp(static_cast<double>(1024 + frac), static_cast<int>(exp) - 25);
        }
        return sign ? -val : val;
    }
};

} // namespace natagbus
