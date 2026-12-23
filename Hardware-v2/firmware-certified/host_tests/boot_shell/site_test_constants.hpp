// uses-cert: stamp-file GOLD 1DC0-0379-4B92-A800
/// @file
/// Values of the site fetch tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "api/site_fetch.hpp"
#include "core/quantity.hpp"

namespace boot_shell_test {

/// Bytes of the caller's buffer.
constexpr std::size_t kBufferBytes = 2048;

/// A body that takes several reads.
constexpr std::size_t kLongBodyBytes = 1500;

/// Half the deadline of a fetch, and more than the whole of it.
constexpr core::Delay<core::ms> kHalfDeadline{7500};
constexpr core::Delay<core::ms> kPastDeadline{16000};

/// The status of a served body.
constexpr std::uint16_t kServedStatus = 200;

/// A status that gives no body, and what the fetch says of it.
// uses-cert: stamp GOLD EBD6-61E5-1E74-CCF3
struct StatusRow {
    std::uint16_t status;
    api::SiteFetchError error;
};

/// Redirects and every other status.
constexpr std::array<StatusRow, 5> kRefusedStatuses{
    {{301, api::SiteFetchError::Redirected},
     {302, api::SiteFetchError::Redirected},
     {204, api::SiteFetchError::HttpStatus},
     {404, api::SiteFetchError::HttpStatus},
     {500, api::SiteFetchError::HttpStatus}}};

/// The address of an emulator test.
constexpr std::string_view kTestUrl =
    "https://test.example/firmware/v2/manifest.json";

}  // namespace boot_shell_test
