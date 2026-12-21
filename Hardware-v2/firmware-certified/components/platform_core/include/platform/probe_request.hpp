// uses-cert: stamp-file GOLD 4560-B87A-2D64-BCA4
/// @file
/// A validated request to drive one pin, parsed from its text fields.
#pragma once

#include <cstdint>
#include <string_view>

#include "platform/platform_error.hpp"

namespace platform {

/// The text fields of a probe request, as the caller received them.
// uses-cert: stamp GOLD AF1D-0F22-97DE-5582
struct ProbeFields {
    /// Number of the GPIO to drive.
    std::string_view gpio;
    /// Level to drive, "0" or "1".
    std::string_view level;
    /// Time to hold the level, in seconds.
    std::string_view seconds;
};

/// Whether a probe may drive the GPIO. The analog enable and BOOT pins are
/// refused even if the allowed list ever named them.
[[nodiscard]] bool isProbeGpio(std::uint32_t gpio) noexcept;

/// A probe request whose values are all in range. It can only be built by
/// parse, so holding one means the values were accepted.
// uses-cert: stamp GOLD 8570-622D-E1E0-7BB5
class ProbeRequest {
public:
    /// Parses the fields. Any value that is not a plain decimal number in
    /// range is refused with BadArgument, never corrected.
    [[nodiscard]] static PlatformResult<ProbeRequest> parse(
        const ProbeFields& fields);

    /// GPIO to drive.
    // uses-cert: stamp GOLD 2719-9079-80CF-616B
    [[nodiscard]] std::uint8_t gpio() const noexcept { return gpio_; }

    /// Level to drive, 0 or 1.
    // uses-cert: stamp GOLD F756-C4A3-FD73-B5A1
    [[nodiscard]] std::uint8_t level() const noexcept { return level_; }

    /// Time to hold the level, in milliseconds.
    // uses-cert: stamp GOLD 1C96-E0E6-EDD3-8B52
    [[nodiscard]] std::uint32_t durationMs() const noexcept
    {
        return durationMs_;
    }

private:
    /// Keeps values that parse has already checked.
    // uses-cert: stamp GOLD 118B-28B5-C81E-1F45
    ProbeRequest(std::uint8_t gpio, std::uint8_t level,
                 std::uint32_t durationMs) noexcept
        : gpio_(gpio), level_(level), durationMs_(durationMs)
    {
    }

    std::uint8_t gpio_;
    std::uint8_t level_;
    std::uint32_t durationMs_;
};

}  // namespace platform
