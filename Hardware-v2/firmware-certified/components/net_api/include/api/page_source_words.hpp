// uses-cert: stamp-file GOLD E9F2-698E-0108-2885
/// @file
/// The members and words of the version that tell where the page comes
/// from; with the other names of the answers in json_keys.hpp.
#pragma once

#include <string_view>

namespace api::keys {

constexpr std::string_view kPageSource = "page_source";
constexpr std::string_view kPageSourceReason = "page_source_reason";
constexpr std::string_view kPageTag = "page_tag";

}  // namespace api::keys

namespace api::tokens {

/// Values of "page_source" of the version.
constexpr std::string_view kPageFromU3 = "u3";
constexpr std::string_view kPageInternal = "internal";

/// Values of "page_source_reason": why the built-in copy is served.
constexpr std::string_view kPageLoading = "loading";
constexpr std::string_view kPageNoVolume = "no_volume";
constexpr std::string_view kPageNotFound = "not_found";
constexpr std::string_view kPageReadError = "read_error";
constexpr std::string_view kPageBadEnvelope = "envelope";
constexpr std::string_view kPageTooLarge = "too_large";

}  // namespace api::tokens
