// uses-cert: stamp-file GOLD 9425-8EF2-8F16-414B
/// @file
/// Instants of the tests of the periodic reload of the station list.
#pragma once

#include "core/point.hpp"
#include "core/quantity.hpp"

namespace services_shell_test {

inline constexpr core::Instant<core::ms> kStartMs{
    core::Delay<core::ms>{0}};
inline constexpr core::Instant<core::ms> kBeforeRetryMs{
    core::Delay<core::ms>{4999}};
inline constexpr core::Instant<core::ms> kRetryMs{
    core::Delay<core::ms>{5000}};
inline constexpr core::Instant<core::ms> kLaterMs{
    core::Delay<core::ms>{20000}};
inline constexpr core::Instant<core::ms> kNearWrapMs{
    core::Delay<core::ms>{0xFFFFF000}};
inline constexpr core::Instant<core::ms> kWrappedEarlyMs{
    core::Delay<core::ms>{0x100000387}};
inline constexpr core::Instant<core::ms> kWrappedDueMs{
    core::Delay<core::ms>{0x100000388}};

}  // namespace services_shell_test
