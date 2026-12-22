// uses-cert: stamp-file GOLD 1670-2523-0260-5B46
/// @file
/// The refusal of a long endpoint out of its parsed request.
#pragma once

#include <expected>
#include <optional>

#include "boot/http_types.hpp"

namespace api {

/// The answer that stopped the parsing; nothing when the request was read.
template <typename Request>
// uses-cert: stamp GOLD 8BEA-37D3-9868-8D5D
std::optional<boot::HttpResponse> refusalIn(
    const std::expected<Request, boot::HttpResponse>& parsed)
{
    if (parsed) {
        return std::nullopt;
    }
    return parsed.error();
}

}  // namespace api
