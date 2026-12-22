// uses-cert: stamp-file GOLD 8246-7EB3-2155-979E
/// @file
/// ESP-IDF forwarder of one SPI device.

#include "platform_shell/idf_spi_device.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>

#include "core/quantity.hpp"
#include "driver/spi_master.h"
#include "platform/byte_count.hpp"
#include "platform/platform_error.hpp"
#include "platform_shell/bus_constants.hpp"
#include "platform_shell/error_mapping.hpp"

namespace platform_shell {

// uses-cert: stamp GOLD B238-66D2-E7FF-2659
platform::PlatformResult<core::Size<core::bytes>> IdfSpiDevice::transfer(
    std::span<const std::uint8_t> out, std::span<std::uint8_t> in)
{
    const std::size_t received = std::min(out.size(), in.size());
    spi_transaction_t transaction{};
    transaction.length = out.size() * kBitsPerByte;
    transaction.rxlength = received * kBitsPerByte;
    transaction.tx_buffer = out.data();
    // A null buffer, not a zero rxlength, is what tells ESP-IDF to store
    // nothing: it reads a zero rxlength as "as long as length".
    transaction.rx_buffer = in.empty() ? nullptr : in.data();
    return statusOf(spi_device_polling_transmit(device_, &transaction))
        .transform(
            [received] { return platform::byteCount(received); });
}

}  // namespace platform_shell
