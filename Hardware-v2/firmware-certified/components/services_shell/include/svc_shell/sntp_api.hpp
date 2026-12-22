// uses-cert: stamp-file GOLD EF44-155D-1B58-6657
/// @file
/// Seam of the SNTP client of the board.
#pragma once

#include <array>
#include <cstdint>
#include <expected>

#include "svc/utc_time.hpp"
#include "svc_shell/ntp_server_name.hpp"
#include "svc_shell/sntp_constants.hpp"

namespace svc_shell {

/// Why the client did not start.
enum class SntpError : std::uint8_t { StartFailed };

/// What the client does with the server the home network offers (DHCP
/// option 42): it asks it first, and the fixed ones after it.
enum class NtpDhcpMode : std::uint8_t { PreferDhcp };

/// What the client is started with.
// uses-cert: stamp GOLD 7C39-8464-C066-B781
struct SntpSettings {
    /// The fixed servers, in the order they are asked.
    std::array<NtpServerName, kNtpFixedServers> fixed;
    /// What to do with the server of the home network.
    NtpDhcpMode dhcp;

    /// Equal servers and mode.
    bool operator==(const SntpSettings&) const = default;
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
