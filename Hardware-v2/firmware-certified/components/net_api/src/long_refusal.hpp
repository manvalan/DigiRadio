// uses-cert: stamp-file GOLD 6790-215E-01F0-CDDE
/// @file
/// The refusal of a long endpoint out of its parsed request.
#pragma once

#include <expected>
#include <optional>

#include "boot/http_types.hpp"

namespace api {

/// The answer that stopped the parsing; nothing when the request was read.
template <typename Request>
// uses-cert: stamp GOLD 2A2A-B9BA-8424-F151
std::optional<boot::HttpResponse> refusalIn(
    const std::expected<Request, boot::HttpResponse>& parsed)
{
    if (parsed) {
        return std::nullopt;
    }
    return parsed.error();
}

}  // namespace api
