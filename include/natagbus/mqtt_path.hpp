// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Oleg Kozhevnikov

#pragma once

#include <cstddef>
#include <string_view>

namespace natagbus {

size_t sanitize_segment(std::string_view raw, char* out_buf, size_t out_cap) noexcept;
bool matches_filter(std::string_view filter, std::string_view topic) noexcept;

} // namespace natagbus
