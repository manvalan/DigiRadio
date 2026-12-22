// uses-cert: stamp-file GOLD 43CF-CA88-47D5-8739
/// @file
/// Seam of the SNTP client of the board.
#pragma once

#include <cstdint>
#include <expected>
#include <string_view>

#include "svc/utc_time.hpp"

namespace svc_shell {

/// Why the client did not start.
enum class SntpError : std::uint8_t { StartFailed };

/// What the client is started with.
// uses-cert: stamp GOLD FB37-F4E0-66E5-0E4F
struct SntpSettings {
    /// Name of the time server.
    std::string_view server;
};

/// Receives what the server said, on the task of the client.
// uses-cert: stamp GOLD D716-2AAA-46A6-04F4
class ISntpListener {
public:
    /// Lets the concrete listener release its resources.
    virtual ~ISntpListener() = default;

    /// The UTC time given by the server, valid now.
    virtual void onTime(svc::UtcTime utc) = 0;

    /// The server gave a time that cannot be represented.
    virtual void onInvalidTime() = 0;
};

/// The SNTP client: after a start it keeps asking the server by itself.
// uses-cert: stamp GOLD B2D8-D85C-177B-083A
class ISntpApi {
public:
    /// Lets the concrete client release its resources.
    virtual ~ISntpApi() = default;

    /// Starts the client; the listener must outlive it. It does not wait
    /// for the server.
    [[nodiscard]] virtual std::expected<void, SntpError> start(
        const SntpSettings& settings, ISntpListener& listener) = 0;
};

}  // namespace svc_shell
