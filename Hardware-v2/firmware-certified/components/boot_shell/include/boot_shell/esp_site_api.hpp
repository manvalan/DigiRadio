// uses-cert: stamp-file GOLD 34D9-89E1-0CF8-8CC4
/// @file
/// Seam over the ESP-IDF HTTPS client, one GET at a time.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

#include "boot_shell/esp_values.hpp"
#include "core/quantity.hpp"

namespace boot_shell {

/// A GET over HTTPS that verifies the server against the certificate bundle
/// of ESP-IDF and follows no redirect. Each call that touches the network is
/// given the longest it may wait.
// uses-cert: stamp GOLD C363-C6EC-42B6-A74A
class IEspSiteApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspSiteApi() = default;

    /// Connects, sends the GET and reads the headers; answers the status.
    [[nodiscard]] virtual EspResult<std::uint16_t> open(
        const std::string& url, core::Delay<core::ms> wait) = 0;

    /// Bytes of the body put into the span; 0 when no more come.
    [[nodiscard]] virtual EspResult<std::size_t> read(
        std::span<std::byte> into, core::Delay<core::ms> wait) = 0;

    /// True when the whole body the server announced has been read.
    [[nodiscard]] virtual bool isComplete() const = 0;

    /// Ends the request, also one that failed to open.
    virtual void close() = 0;
};

}  // namespace boot_shell
