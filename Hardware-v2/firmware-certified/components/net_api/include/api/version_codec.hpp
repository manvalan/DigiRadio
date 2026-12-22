// uses-cert: stamp-file GOLD FB8A-AD99-CC53-A0F9
/// @file
/// JSON of GET /api/system/version.
#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "api/running_image.hpp"
#include "core/ids.hpp"

namespace api {

/// {"board","project","version","sha256","slot","trial","ip","features"};
/// ip is null while the station has no address.
[[nodiscard]] std::string serializeVersion(
    const RunningImageView& image,
    const std::optional<core::Ipv4Address>& address,
    std::span<const std::string_view> features);

}  // namespace api
