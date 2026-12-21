// uses-cert: stamp-file GOLD 9D03-34CB-E91C-4CEB
/// @file
/// Streams the body of an HTTP request in blocks, as the boot core expects.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "boot/body_reader.hpp"
#include "boot/boot_error.hpp"
#include "boot_shell/esp_http_exchange.hpp"

namespace boot_shell {

/// Reads the body of one request through the exchange, a block at a time,
/// into the storage the caller gives it. It never reads past the declared
/// length of the body.
// uses-cert: stamp GOLD 7969-DED8-84AF-5A8D
class ExchangeBodyReader final : public boot::IBodyReader {
public:
    /// Reads through the exchange into the storage, both of which must
    /// outlive the reader.
    ExchangeBodyReader(IEspHttpExchange& exchange,
                       std::span<std::uint8_t> storage) noexcept;

    /// Declared length of the body in bytes.
    [[nodiscard]] std::size_t contentLength() const override;

    /// Reads the next block; a failed read or an early end is an error.
    [[nodiscard]] std::expected<void, boot::BootError> readChunk() override;

    /// Block read by the last readChunk(), empty before the first read.
    [[nodiscard]] std::span<const std::uint8_t> chunk() const override;

    /// True once every declared byte has been read.
    [[nodiscard]] bool atEnd() const override;

private:
    [[nodiscard]] std::size_t remaining() const noexcept;
    [[nodiscard]] std::size_t blockLimit() const noexcept;

    IEspHttpExchange& exchange_;
    std::span<std::uint8_t> storage_;
    std::size_t received_ = 0;
    std::size_t chunkBytes_ = 0;
};

}  // namespace boot_shell
