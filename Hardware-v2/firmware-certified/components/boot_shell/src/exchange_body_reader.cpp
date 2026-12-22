// uses-cert: stamp-file GOLD 1F54-28D4-8BE2-53F5
/// @file
/// Block reader of a request body, on top of the exchange seam.

#include "boot_shell/exchange_body_reader.hpp"

#include "boot/byte_size.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "boot/boot_error.hpp"
#include "boot_shell/esp_http_exchange.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD E339-40A5-8F34-F487
ExchangeBodyReader::ExchangeBodyReader(IEspHttpExchange& exchange,
                                       std::span<std::uint8_t> storage) noexcept
    : exchange_(exchange), storage_(storage)
{
}

// uses-cert: stamp GOLD FD66-94DE-258D-3200
core::Size<core::bytes> ExchangeBodyReader::contentLength() const
{
    return boot::byteSize(exchange_.contentLength());
}

// uses-cert: stamp GOLD 6F1E-1C8E-3395-C81D
std::expected<void, boot::BootError> ExchangeBodyReader::readChunk()
{
    if (atEnd()) {
        chunkBytes_ = 0;
        return {};
    }
    if (!exchange_.readBody(storage_.first(blockLimit())).has_value()) {
        return std::unexpected(boot::BootError::BodyReadFailed);
    }
    const std::size_t read = exchange_.bytesRead();
    constexpr std::size_t kNoBytes = 0;
    if (read == kNoBytes) {
        return std::unexpected(boot::BootError::BodyReadFailed);
    }
    received_ += read;
    chunkBytes_ = read;
    return {};
}

// uses-cert: stamp GOLD 243A-90A7-9B86-7DED
std::span<const std::uint8_t> ExchangeBodyReader::chunk() const
{
    return storage_.first(chunkBytes_);
}

// uses-cert: stamp GOLD 03CF-E488-4E47-6CD3
bool ExchangeBodyReader::atEnd() const
{
    return remaining() == 0;
}

// uses-cert: stamp GOLD 6E47-22D7-7806-642F
std::size_t ExchangeBodyReader::remaining() const noexcept
{
    return exchange_.contentLength() - received_;
}

// uses-cert: stamp GOLD 50B5-4743-AF35-F064
std::size_t ExchangeBodyReader::blockLimit() const noexcept
{
    return std::min(storage_.size(), remaining());
}

}  // namespace boot_shell
