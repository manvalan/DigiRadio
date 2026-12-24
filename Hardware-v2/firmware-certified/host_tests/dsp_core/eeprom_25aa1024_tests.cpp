// uses-cert: stamp-file GOLD 4D5B-7A0C-64B5-19B3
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
// uses-cert: stamp GOLD AF42-D884-9987-D1C9
struct Chip {
    dsp::test::FakeU14Link link;
    dsp::Eeprom25aa1024 eeprom{link};
};

}  // namespace

/// RDID is 0xAB with three dummy bytes; the status instruction is one byte.
// uses-cert: stamp GOLD 5BF7-E824-A7EC-86A3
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
// uses-cert: stamp GOLD 27CF-F749-92EB-F0D5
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
// uses-cert: stamp GOLD 2676-0978-25ED-85C3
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
// uses-cert: stamp GOLD B3AA-FAAD-7C11-9F7C
TEST(Eeprom25aa1024, ABusErrorIsReported)
{
    Chip chip;
    chip.link.failAt = 1;
    EXPECT_EQ(chip.eeprom.signature().error(), dsp::U14Error::Bus);
}
