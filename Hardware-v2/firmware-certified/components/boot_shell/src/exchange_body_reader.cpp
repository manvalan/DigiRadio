// uses-cert: stamp-file GOLD 61B0-8861-11B4-78E5
/// @file
/// Block reader of a request body, on top of the exchange seam.

#include "boot_shell/exchange_body_reader.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "boot/boot_error.hpp"
#include "boot_shell/esp_http_exchange.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD AD2E-FBBA-F547-BB3F
ExchangeBodyReader::ExchangeBodyReader(IEspHttpExchange& exchange,
                                       std::span<std::uint8_t> storage) noexcept
    : exchange_(exchange), storage_(storage)
{
}

// uses-cert: stamp GOLD 29DA-38D4-86EB-9B61
std::size_t ExchangeBodyReader::contentLength() const
{
    return exchange_.contentLength();
}

// uses-cert: stamp GOLD 5582-C56B-17D0-24D7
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

// uses-cert: stamp GOLD 75D8-A47D-88D6-7E64
std::span<const std::uint8_t> ExchangeBodyReader::chunk() const
{
    return storage_.first(chunkBytes_);
}

// uses-cert: stamp GOLD AC90-EA02-5491-2E5B
bool ExchangeBodyReader::atEnd() const
{
    return remaining() == 0;
}

// uses-cert: stamp GOLD FCA4-315B-409F-293B
std::size_t ExchangeBodyReader::remaining() const noexcept
{
    return contentLength() - received_;
}

// uses-cert: stamp GOLD E403-F2D6-747B-31BB
std::size_t ExchangeBodyReader::blockLimit() const noexcept
{
    return std::min(storage_.size(), remaining());
}

}  // namespace boot_shell
