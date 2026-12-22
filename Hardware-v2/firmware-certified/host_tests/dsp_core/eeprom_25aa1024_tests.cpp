// uses-cert: stamp-file GOLD AF5B-BE17-1E9B-62C0
/// @file
/// Host tests of the read instructions of the 25AA1024.

#include <gtest/gtest.h>

#include <array>

#include "dsp/eeprom_25aa1024.hpp"
#include "u14_fakes.hpp"
#include "u14_test_constants.hpp"

namespace {

using dsp::test::Buffer;

/// A chip and its driver.
// uses-cert: stamp GOLD 5B59-6BF4-D22A-40FD
struct Chip {
    dsp::test::FakeU14Link link;
    dsp::Eeprom25aa1024 eeprom{link};
};

}  // namespace

/// RDID is 0xAB with three dummy bytes; the status instruction is one byte.
// uses-cert: stamp GOLD 0DC7-35D7-D2C9-8986
TEST(Eeprom25aa1024, AsksForSignatureAndStatus)
{
    Chip chip;
    const auto signature = chip.eeprom.signature();
    ASSERT_TRUE(signature);
    EXPECT_TRUE(signature->recognised());
    ASSERT_TRUE(chip.eeprom.status());
    EXPECT_EQ(chip.link.commands,
        (std::vector<Buffer>{dsp::test::kRdidCommand,
            dsp::test::kStatusCommand}));
}

/// A silent line gives a signature that is not recognised.
// uses-cert: stamp GOLD EF24-6F7E-DFBE-D510
TEST(Eeprom25aa1024, ASilentChipIsNotRecognised)
{
    Chip chip;
    for (const std::uint8_t silent : {dsp::test::kSilentLineLow,
             dsp::test::kSilentLineHigh}) {
        chip.link.signature = silent;
        const auto signature = chip.eeprom.signature();
        ASSERT_TRUE(signature);
        EXPECT_FALSE(signature->recognised());
    }
    chip.link.status = dsp::test::kSilentLineHigh;
    EXPECT_EQ(chip.eeprom.status().error(), dsp::U14Error::BadStatus);
}

/// A read sends 0x03 and the 24-bit address, high byte first.
// uses-cert: stamp GOLD 8242-5CF3-DA31-68E7
TEST(Eeprom25aa1024, ReadsFromAnAddress)
{
    Chip chip;
    const auto at = dsp::U14Address::at(
        core::Size<core::bytes>{dsp::test::kU14LastAddress});
    std::array<std::uint8_t, 1> out{};
    ASSERT_TRUE(chip.eeprom.read(*at, out));
    EXPECT_EQ(chip.link.commands.back(), dsp::test::kReadLastCommand);
    EXPECT_EQ(out[0], dsp::kU14ErasedByte);
}

/// A failed transaction is an error, never a value.
// uses-cert: stamp GOLD 38F1-5FBB-FA8E-1BDA
TEST(Eeprom25aa1024, ABusErrorIsReported)
{
    Chip chip;
    chip.link.failAt = 1;
    EXPECT_EQ(chip.eeprom.signature().error(), dsp::U14Error::Bus);
}
