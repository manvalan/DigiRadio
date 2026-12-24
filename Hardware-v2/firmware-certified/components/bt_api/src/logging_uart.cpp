// uses-cert: stamp-file GOLD AE42-388B-C831-54DC
/// @file
/// A UART that shows the lines of the module in the log.

#include "bt_api/logging_uart.hpp"

#include <cstddef>

namespace bt_api {

// uses-cert: stamp GOLD 3212-35BB-9CDB-E5FC
LoggingUart::LoggingUart(platform::IUart& inner, IBtLineLog& log) noexcept
    : inner_(inner), log_(log)
{
}

// uses-cert: stamp GOLD 9232-358E-524B-D709
platform::PlatformResult<core::Size<core::bytes>> LoggingUart::write(
    std::span<const std::uint8_t> data)
{
    const auto sent = inner_.write(data);
    if (sent) {
        show(sent_, BtLineDirection::Sent,
             data.first(static_cast<std::size_t>(sent->value())));
    }
    return sent;
}

// uses-cert: stamp GOLD 8DC2-8EFD-7131-41E9
platform::PlatformResult<core::Size<core::bytes>> LoggingUart::read(
    std::span<std::uint8_t> buffer, platform::RxTimeout timeout)
{
    const auto got = inner_.read(buffer, timeout);
    if (got) {
        show(received_, BtLineDirection::Received,
             buffer.first(static_cast<std::size_t>(got->value())));
    }
    return got;
}

// uses-cert: stamp GOLD BAD0-2835-E87D-AD8A
void LoggingUart::show(bt1058::BtLineAssembler& lines,
                       BtLineDirection direction,
                       std::span<const std::uint8_t> bytes)
{
    lines.feed(bytes);
    while (lines.hasLine()) {
        lines.next();
        log_.record(direction, lines.current());
    }
}

}  // namespace bt_api
