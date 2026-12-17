// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Oleg Kozhevnikov

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace natagbus {

struct i_alias_lookup {
    virtual ~i_alias_lookup() = default;
    virtual bool try_get_id(std::string_view tag, uint16_t& out_id) const noexcept = 0;
    virtual bool try_get_tag(uint16_t id, std::string_view& out_tag) const noexcept = 0;
};

template <size_t MaxEntries = 64, size_t MaxTagLen = 48>
class static_alias_table final : public i_alias_lookup {
public:
    bool bind(uint16_t id, std::string_view tag) noexcept {
        if (tag.empty() || tag.size() > MaxTagLen) return false;

        for (size_t i = 0; i < _count; ++i) {
            if (_entries[i].id == id || view(_entries[i]) == tag) {
                _entries[i].id = id;
                copy_tag(_entries[i], tag);
                return true;
            }
        }

        if (_count >= MaxEntries) return false;
        auto& slot = _entries[_count++];
        slot.id = id;
        copy_tag(slot, tag);
        return true;
    }

    void clear() noexcept { _count = 0; }
    size_t size() const noexcept { return _count; }

    bool try_get_id(std::string_view tag, uint16_t& out_id) const noexcept override {
        for (size_t i = 0; i < _count; ++i) {
            if (view(_entries[i]) == tag) {
                out_id = _entries[i].id;
                return true;
            }
        }
        return false;
    }

    bool try_get_tag(uint16_t id, std::string_view& out_tag) const noexcept override {
        for (size_t i = 0; i < _count; ++i) {
            if (_entries[i].id == id) {
                out_tag = view(_entries[i]);
                return true;
            }
        }
        return false;
    }

private:
    struct slot_t {
        uint16_t id = 0;
        uint8_t len = 0;
        char text[MaxTagLen] = {};
    };

    std::array<slot_t, MaxEntries> _entries{};
    size_t _count = 0;

    static std::string_view view(const slot_t& s) noexcept {
        return std::string_view(s.text, s.len);
    }

    static void copy_tag(slot_t& s, std::string_view tag) noexcept {
        s.len = static_cast<uint8_t>(tag.size());
        std::memcpy(s.text, tag.data(), s.len);
    }
};

} // namespace natagbus
