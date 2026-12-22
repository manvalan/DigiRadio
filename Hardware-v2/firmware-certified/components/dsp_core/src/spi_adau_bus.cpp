// uses-cert: stamp-file GOLD D18E-574D-5757-B4FC
/// @file
/// Transfers of the ADAU1452 over the board SPI device.

#include "dsp/spi_adau_bus.hpp"

#include <algorithm>

#include "dsp/platform_errors.hpp"
#include "platform/byte_count.hpp"

namespace dsp {

// uses-cert: stamp GOLD 006B-2EEB-4EFF-58BE
SpiAdauBus::SpiAdauBus(platform::ISpiDevice& device) noexcept
    : device_(device)
{
}

// uses-cert: stamp GOLD C367-4205-0915-48C9
std::expected<void, DspError> SpiAdauBus::write(
    std::uint16_t address, std::span<const std::uint8_t> data)
{
    if (data.size() > kBlockMaxBytes) {
        return std::unexpected(DspError::BadArgument);
    }
    putHeader(SpiOp::Write, address);
    std::ranges::copy(data, outgoing_.begin() + kHeaderBytes);
    const auto frame = std::span(outgoing_).first(kHeaderBytes + data.size());
    const auto sent = device_.transfer(frame, {});
    if (!sent) {
        return std::unexpected(toDspError(sent.error()));
    }
    return {};
}

// uses-cert: stamp GOLD BB95-7D15-DAF7-F2CE
std::expected<void, DspError> SpiAdauBus::read(
    std::uint16_t address, std::span<std::uint8_t> out)
{
    if (out.size() > kBlockMaxBytes) {
        return std::unexpected(DspError::BadArgument);
    }
    const std::size_t length = kHeaderBytes + out.size();
    putHeader(SpiOp::Read, address);
    std::ranges::fill_n(outgoing_.begin() + kHeaderBytes, out.size(), 0);
    const auto received = device_.transfer(
        std::span(outgoing_).first(length), std::span(incoming_).first(length));
    if (!received) {
        return std::unexpected(toDspError(received.error()));
    }
    if (*received < platform::byteCount(length)) {
        return std::unexpected(DspError::Spi);
    }
    std::ranges::copy_n(
        incoming_.begin() + kHeaderBytes, out.size(), out.begin());
    return {};
}

// uses-cert: stamp GOLD 7D79-F6CC-DAE7-6346
void SpiAdauBus::putHeader(SpiOp op, std::uint16_t address)
{
    std::ranges::copy(spiHeader(op, address), outgoing_.begin());
}

}  // namespace dsp
