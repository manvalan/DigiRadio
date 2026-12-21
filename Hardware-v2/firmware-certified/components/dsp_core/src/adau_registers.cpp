// uses-cert: stamp-file GOLD 434E-E88A-CA1B-E19A
/// @file
/// 16-bit register access on the ADAU1452.

#include "dsp/adau_registers.hpp"

#include <array>

#include "dsp/dsp_constants.hpp"

namespace dsp {

namespace {

/// The bytes of one register, in wire order.
using RegisterBytes = std::array<std::uint8_t, kRegisterBytes>;

}  // namespace

// uses-cert: stamp GOLD 7B55-1243-C17F-FE4F
std::expected<void, DspError> AdauRegisters::write16(
    std::uint16_t address, std::uint16_t value)
{
    const RegisterBytes bytes{
        static_cast<std::uint8_t>(value >> kByteBits),
        static_cast<std::uint8_t>(value & kByteMask),
    };
    return bus_.write(address, bytes);
}

// uses-cert: stamp GOLD B0B2-724D-683D-C416
RegisterRead AdauRegisters::read16(std::uint16_t address) const
{
    RegisterBytes bytes{};
    return bus_.read(address, bytes).transform([&bytes] {
        return static_cast<std::uint16_t>(
            (bytes[0] << kByteBits) | bytes[1]);
    });
}

}  // namespace dsp
