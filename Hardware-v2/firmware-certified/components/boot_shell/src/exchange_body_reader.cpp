// uses-cert: stamp-file GOLD E051-1F66-3586-1B0B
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

// uses-cert: stamp GOLD 273E-40B2-AB81-AEB0
ExchangeBodyReader::ExchangeBodyReader(IEspHttpExchange& exchange,
                                       std::span<std::uint8_t> storage) noexcept
    : exchange_(exchange), storage_(storage)
{
}

// uses-cert: stamp GOLD 7811-8B31-ADD7-51F5
core::Size<core::bytes> ExchangeBodyReader::contentLength() const
{
    return boot::byteSize(exchange_.contentLength());
}

// uses-cert: stamp GOLD A2BB-73CB-23C4-2786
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

// uses-cert: stamp GOLD 4E6A-039C-EB8C-73A7
std::span<const std::uint8_t> ExchangeBodyReader::chunk() const
{
    return storage_.first(chunkBytes_);
}

// uses-cert: stamp GOLD B78F-AD4B-75A4-8BD6
bool ExchangeBodyReader::atEnd() const
{
    return remaining() == 0;
}

// uses-cert: stamp GOLD D6A3-9E82-0115-7478
std::size_t ExchangeBodyReader::remaining() const noexcept
{
    return exchange_.contentLength() - received_;
}

// uses-cert: stamp GOLD 5369-9BF1-1BA3-F46A
std::size_t ExchangeBodyReader::blockLimit() const noexcept
{
    return std::min(storage_.size(), remaining());
}

}  // namespace boot_shell
