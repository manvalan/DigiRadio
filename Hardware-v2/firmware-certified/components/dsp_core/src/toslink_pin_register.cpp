// uses-cert: stamp-file GOLD 69C2-03FB-F2FC-5CF7
/// @file
/// The power of the optical transmitter over the ADAU registers.

#include "dsp/toslink_pin_register.hpp"

#include <cstdint>

#include "dsp/datasheet_register_constants.hpp"

namespace dsp::mixer {

namespace {

using Word = std::expected<std::uint16_t, DspError>;

/// The word, if it can be what POWER_ENABLE1 holds.
// uses-cert: stamp GOLD F3F7-02CE-0B9A-9DA0
Word realWord(std::uint16_t word)
{
    if ((word & ~kPowerEnable1Bits) != 0) {
        return std::unexpected(DspError::Unhealthy);
    }
    return word;
}

/// The word with TX_PWR set as asked and the other bits as they were.
// uses-cert: stamp GOLD C2E3-CA95-78A8-44B1
std::uint16_t withPower(std::uint16_t word, OutputPower power)
{
    const auto others = static_cast<std::uint16_t>(word & ~kSpdifTxPowerBit);
    return power == OutputPower::On
        ? static_cast<std::uint16_t>(others | kSpdifTxPowerBit)
        : others;
}

}  // namespace

// uses-cert: stamp GOLD FAD3-CDA5-5449-36B4
std::expected<OutputPower, DspError> ToslinkPinRegister::read()
{
    return registers_.read16(kRegSpdifTxPower)
        .and_then(realWord)
        .transform([](std::uint16_t word) {
            return (word & kSpdifTxPowerBit) != 0 ? OutputPower::On
                                                  : OutputPower::Off;
        });
}

// uses-cert: stamp GOLD D1CA-E8AB-7B0F-FD5E
std::expected<void, DspError> ToslinkPinRegister::write(OutputPower power)
{
    return registers_.read16(kRegSpdifTxPower)
        .and_then(realWord)
        .and_then([this, power](std::uint16_t word) {
            return registers_.write16(kRegSpdifTxPower,
                                      withPower(word, power));
        });
}

}  // namespace dsp::mixer
