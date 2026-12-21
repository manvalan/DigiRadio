// uses-cert: stamp-file GOLD C28D-7958-05ED-B094
/// @file
/// Chip bus that transfers only with the analog supply on.

#include "dsp/gated_adau_bus.hpp"

namespace dsp {

// uses-cert: stamp GOLD EC5C-82FC-6535-AECF
std::expected<void, DspError> GatedAdauBus::write(
    std::uint16_t address, std::span<const std::uint8_t> data)
{
    if (!power_.analogOn()) {
        return std::unexpected(DspError::NotPowered);
    }
    return inner_.write(address, data);
}

// uses-cert: stamp GOLD D3C9-DD52-ECCB-F22F
std::expected<void, DspError> GatedAdauBus::read(
    std::uint16_t address, std::span<std::uint8_t> out)
{
    if (!power_.analogOn()) {
        return std::unexpected(DspError::NotPowered);
    }
    return inner_.read(address, out);
}

}  // namespace dsp
