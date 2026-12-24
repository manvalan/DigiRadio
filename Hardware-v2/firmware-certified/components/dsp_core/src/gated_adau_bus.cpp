// uses-cert: stamp-file GOLD DFBE-CFD5-9AB0-2922
/// @file
/// Chip bus that transfers only with the analog supply on.

#include "dsp/gated_adau_bus.hpp"

namespace dsp {

// uses-cert: stamp GOLD 2F4A-8A60-29A2-99AA
std::expected<void, DspError> GatedAdauBus::write(
    std::uint16_t address, std::span<const std::uint8_t> data)
{
    if (!power_.analogOn()) {
        return std::unexpected(DspError::NotPowered);
    }
    return inner_.write(address, data);
}

// uses-cert: stamp GOLD B3D2-0DD0-E35C-18DE
std::expected<void, DspError> GatedAdauBus::read(
    std::uint16_t address, std::span<std::uint8_t> out)
{
    if (!power_.analogOn()) {
        return std::unexpected(DspError::NotPowered);
    }
    return inner_.read(address, out);
}

}  // namespace dsp
