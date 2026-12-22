// uses-cert: stamp-file GOLD 1289-1FE2-38A4-DE13
/// @file
/// Values used by the tests of the source selection.
#pragma once

#include <cstdint>

#include "core/unit_ranges.hpp"

namespace svc_test {

/// A chosen volume above the start-up ceiling and one below it.
constexpr auto kLoudVolumeDb =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-100});
constexpr auto kSoftVolumeDb =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-500});

/// Changes each thread asks for in the concurrency tests.
constexpr int kConcurrentSelects = 1000;

}  // namespace svc_test
