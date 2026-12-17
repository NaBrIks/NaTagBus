# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Oleg Kozhevnikov

add_executable(natagbus_tests
    test_natagbus.cpp
)
target_link_libraries(natagbus_tests PRIVATE NaTagBus::NaTagBus)
target_compile_features(natagbus_tests PRIVATE cxx_std_17)

add_test(NAME natagbus_unit_tests COMMAND natagbus_tests)
