// uses-cert: stamp-file GOLD 636A-495A-658D-384B
/// @file
/// Status lines of the boot path, one per status code it uses. The table is
/// data only: the lookup lives in http_status_line.cpp.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

#include "boot/http_constants.hpp"

namespace boot_shell {

/// A status code with the line the server sends for it.
// uses-cert: stamp GOLD 1B91-FED2-F429-F036
struct StatusLineEntry {
    /// Numeric status code.
    std::uint16_t code;

    /// Status line, such as "409 Conflict".
    std::string_view line;
};

/// Lines of the status codes the boot path answers with.
constexpr auto kStatusLines = std::to_array<StatusLineEntry>({
    {boot::kHttpStatusOk, "200 OK"},
    {boot::kHttpStatusAccepted, "202 Accepted"},
    {boot::kHttpStatusNotModified, "304 Not Modified"},
    {boot::kHttpStatusBadRequest, "400 Bad Request"},
    {boot::kHttpStatusForbidden, "403 Forbidden"},
    {boot::kHttpStatusNotFound, "404 Not Found"},
    {boot::kHttpStatusConflict, "409 Conflict"},
    {boot::kHttpStatusPayloadTooLarge, "413 Payload Too Large"},
    {boot::kHttpStatusUnprocessableContent, "422 Unprocessable Content"},
    {boot::kHttpStatusTooManyRequests, "429 Too Many Requests"},
    {boot::kHttpStatusInternalError, "500 Internal Server Error"},
    {boot::kHttpStatusBadGateway, "502 Bad Gateway"},
    {boot::kHttpStatusServiceUnavailable, "503 Service Unavailable"},
});

/// Line sent for any status code the table does not hold.
constexpr std::string_view kUnknownStatusLine = "500 Internal Server Error";

}  // namespace boot_shell
