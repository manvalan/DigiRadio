// uses-cert: stamp-file GOLD 0B85-6EB5-9760-1FFA
/// @file
/// Where releases are published and the limits of what is published there.
#pragma once

#include <cstddef>
#include <string_view>

#include "core/quantity.hpp"

namespace api {

/// The only host a release is read from.
constexpr std::string_view kSiteHost = "digiradio.michelebigi.it";

/// Start of every URL of the site: HTTPS, the host, no user and no port.
constexpr std::string_view kSiteOrigin = "https://digiradio.michelebigi.it/";

/// Folder of the site that holds the releases of this board.
constexpr std::string_view kReleaseFolder = "/firmware/v2/";

/// Path of the release manifest on the site.
constexpr std::string_view kManifestPath = "/firmware/v2/manifest.json";

/// Longest manifest accepted.
constexpr core::Size<core::bytes> kManifestMaxBytes{4096};

/// Most approved images one manifest lists.
constexpr std::size_t kMaxApprovedImages = 16;

/// The only version of the manifest layout this firmware reads.
constexpr std::int64_t kReleaseSchema = 1;

/// Largest image: one application slot of the partition table.
constexpr core::Size<core::bytes> kMaxImageBytes{0x400000};

/// Longest version, as the app descriptor of ESP-IDF holds it.
constexpr std::size_t kImageVersionMaxChars = 31;

/// Longest project name, as the app descriptor of ESP-IDF holds it.
constexpr std::size_t kProjectNameMaxChars = 31;

/// First and last printable ASCII characters.
constexpr char kFirstPrintable = ' ';
constexpr char kLastPrintable = '~';

/// Hexadecimal digits of one byte.
constexpr std::size_t kDigitsPerByte = 2;

/// Name of this board in the manifest and in the version answer.
constexpr std::string_view kBoardDigiRadioV2 = "digiradio-v2";

/// Characters a path of the site may hold besides letters and digits.
constexpr std::string_view kSitePathMarks = "/-._+~";

/// Path segment that would climb out of a folder.
constexpr std::string_view kParentSegment = "..";

}  // namespace api
