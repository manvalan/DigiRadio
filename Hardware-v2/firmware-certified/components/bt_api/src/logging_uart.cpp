// uses-cert: stamp-file GOLD B938-7526-2D31-9171
/// @file
/// A UART that shows the lines of the module in the log.

#include "bt_api/logging_uart.hpp"

#include <cstddef>

namespace bt_api {

// uses-cert: stamp GOLD C55A-0CD4-CF0C-DFF0
LoggingUart::LoggingUart(platform::IUart& inner, IBtLineLog& log) noexcept
    : inner_(inner), log_(log)
{
}

// uses-cert: stamp GOLD 20E5-DF74-0739-3B62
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

// uses-cert: stamp GOLD FE7F-13D2-CB24-4C77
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

// uses-cert: stamp GOLD 8B08-E23E-D376-C39E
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
