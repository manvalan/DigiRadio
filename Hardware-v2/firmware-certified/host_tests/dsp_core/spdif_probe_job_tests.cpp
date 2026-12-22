// uses-cert: stamp-file GOLD AF97-F684-9678-79D6
/// @file
/// The S/PDIF transmitter registers, read by the DSP task and only read.

#include <gtest/gtest.h>

#include <climits>
#include <map>

#include "dsp/spdif_probe_job.hpp"
#include "meter_test_constants.hpp"

namespace {

using namespace dsp::meter_test;

/// Registers of 16 bits, high byte first; a write is an error.
// uses-cert: stamp GOLD 0282-B902-3AEC-24CB
class RegisterBus final : public dsp::IAdauBus {
public:
    std::map<std::uint16_t, std::uint16_t> held{
        {kPowerEnable1, kTxPowered},
        {kSpdifTxInput, kTxFromDsp},
        {kSpdifTxEnable, kTxOn}};
    bool broken = false;

    // uses-cert: stamp GOLD EAC1-EC90-9A56-DBE1
    std::expected<void, dsp::DspError> write(
        std::uint16_t, std::span<const std::uint8_t>) override
    {
        ADD_FAILURE() << "the check must not write";
        return {};
    }

    // uses-cert: stamp GOLD A500-E26F-7CA8-0C67
    std::expected<void, dsp::DspError> read(
        std::uint16_t address, std::span<std::uint8_t> out) override
    {
        if (broken) {
            return std::unexpected(dsp::DspError::Spi);
        }
        const std::uint16_t value = held.at(address);
        out.front() = static_cast<std::uint8_t>(value >> CHAR_BIT);
        out.back() = static_cast<std::uint8_t>(value);
        return {};
    }
};

// uses-cert: stamp GOLD 1D9B-D30F-F5A8-50ED
class SpdifProbeJobTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 3F80-FF9D-BF8C-94AB
    dsp::SpdifAnswer asked()
    {
        const auto ticket = slot_.post({});
        job_.step(dsp::BootInstant{});
        return slot_.await(*ticket, {}).value();
    }

    RegisterBus bus_;
    dsp::AdauRegisters registers_{bus_};
    dsp::SpdifSlot slot_;
    dsp::SpdifProbeJob job_{slot_, registers_};
};

// uses-cert: stamp GOLD D46E-1444-0FED-0362
TEST_F(SpdifProbeJobTest, TheValuesOfTheExportAreAsProgrammed)
{
    EXPECT_EQ(asked(), dsp::SpdifState::AsProgrammed);
}

// uses-cert: stamp GOLD 0FD6-F666-8915-55D2
TEST_F(SpdifProbeJobTest, AnyOtherValueOfAnyRegisterIsDifferent)
{
    for (const auto address :
        {kPowerEnable1, kSpdifTxInput, kSpdifTxEnable}) {
        const std::uint16_t kept = bus_.held[address];
        bus_.held[address] = 0;
        EXPECT_EQ(asked(), dsp::SpdifState::Different);
        bus_.held[address] = kept;
    }
}

// uses-cert: stamp GOLD 8F0A-55B9-65EA-154C
TEST_F(SpdifProbeJobTest, ABusErrorIsAnswered)
{
    bus_.broken = true;
    EXPECT_EQ(asked().error(), dsp::DspError::Spi);
}

// uses-cert: stamp GOLD 30E5-E6C5-8910-06E8
TEST_F(SpdifProbeJobTest, DoesNothingUnasked)
{
    bus_.broken = true;
    job_.step(dsp::BootInstant{});
    EXPECT_FALSE(slot_.take());
}

}  // namespace
