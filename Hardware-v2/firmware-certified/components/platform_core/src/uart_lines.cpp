// uses-cert: stamp-file GOLD 1DCC-328D-95A6-9455
/// @file
/// Validation of a UART link.

#include "platform/uart_lines.hpp"

#include <expected>

namespace platform {

// uses-cert: stamp GOLD 0802-7AAB-D063-0DED
UartLinkConfig::UartLinkConfig(const UartLinkFields& fields) noexcept
    : fields_(fields)
{
}

// uses-cert: stamp GOLD BAF0-EDB3-5D18-A0A9
PlatformResult<UartLinkConfig> UartLinkConfig::make(
    const UartLinkFields& fields) noexcept
{
    if (fields.tx == fields.rx) {
        return std::unexpected(PlatformError::BadArgument);
    }
    return UartLinkConfig{fields};
}

// uses-cert: stamp GOLD DB0B-3301-B002-AB53
const UartLinkFields& UartLinkConfig::fields() const noexcept
{
    return fields_;
}

}  // namespace platform
