// uses-cert: stamp-file GOLD AEDF-64B3-7C9C-CA30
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

// uses-cert: stamp GOLD 76B6-D636-28C1-1B47
std::expected<void, DspError> AdauRegisters::write16(
    std::uint16_t address, std::uint16_t value)
{
    const RegisterBytes bytes{
        static_cast<std::uint8_t>(value >> kByteBits),
        static_cast<std::uint8_t>(value & kByteMask),
    };
    return bus_.write(address, bytes);
}

// uses-cert: stamp GOLD 0496-EFA9-6843-7B4F
RegisterRead AdauRegisters::read16(std::uint16_t address) const
{
    RegisterBytes bytes{};
    return bus_.read(address, bytes).transform([&bytes] {
        return static_cast<std::uint16_t>(
            (bytes[0] << kByteBits) | bytes[1]);
    });
}

}  // namespace dsp
