// uses-cert: stamp-file GOLD FB76-DC2D-F92C-0001
/// @file
/// Validation of a UART link.

#include "platform/uart_lines.hpp"

#include <expected>

namespace platform {

// uses-cert: stamp GOLD 5EDE-A6A1-64B3-8680
UartLinkConfig::UartLinkConfig(const UartLinkFields& fields) noexcept
    : fields_(fields)
{
}

// uses-cert: stamp GOLD A1A2-25DE-ADA9-0D5E
PlatformResult<UartLinkConfig> UartLinkConfig::make(
    const UartLinkFields& fields) noexcept
{
    if (fields.tx == fields.rx) {
        return std::unexpected(PlatformError::BadArgument);
    }
    return UartLinkConfig{fields};
}

// uses-cert: stamp GOLD AF24-2D13-C999-35B5
const UartLinkFields& UartLinkConfig::fields() const noexcept
{
    return fields_;
}

}  // namespace platform
