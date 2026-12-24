// uses-cert: stamp-file GOLD 5DC4-A6D8-805E-C21B
/// @file
/// Tests of the rules of the access point passphrase of the board.
#include <gtest/gtest.h>

#include <string>

#include "boot/board_ap_secret.hpp"
#include "test_constants.hpp"

namespace {

using boot::ApSecretError;
using boot::parseBoardApPassphrase;

/// Expects the text to be refused as a passphrase of the board.
// uses-cert: stamp GOLD 3B0C-A1A1-170B-6467
void expectInvalid(const std::string& text)
{
    const auto parsed = parseBoardApPassphrase(text);
    ASSERT_FALSE(parsed.has_value());
    EXPECT_EQ(parsed.error(), ApSecretError::Invalid);
}

/// Expects the text to be taken whole.
// uses-cert: stamp GOLD 27B0-6D63-918A-9D3F
void expectTaken(const std::string& text)
{
    const auto parsed = parseBoardApPassphrase(text);
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->view(), text);
}

}  // namespace

// uses-cert: stamp GOLD CEC7-40D8-3162-6D0E
TEST(BoardApPassphrase, TakesFromTwelveToSixtyThreeBytes)
{
    expectTaken(std::string(boot_test::kExpectedApSecretMinBytes, 'a'));
    expectTaken(std::string(boot_test::kExpectedApSecretMaxBytes, 'a'));
}

// uses-cert: stamp GOLD AB6F-787E-2B3F-90DC
TEST(BoardApPassphrase, RefusesElevenBytes)
{
    expectInvalid(std::string(boot_test::kExpectedApSecretMinBytes - 1, 'a'));
}

// uses-cert: stamp GOLD 1ADE-EF37-5B82-2FE4
TEST(BoardApPassphrase, RefusesSixtyFourBytes)
{
    expectInvalid(std::string(boot_test::kExpectedApSecretMaxBytes + 1, 'a'));
}

// uses-cert: stamp GOLD F7C6-5C5C-7184-D184
TEST(BoardApPassphrase, TakesTheFirstAndTheLastPrintableByte)
{
    expectTaken(std::string(boot_test::kExpectedApSecretMinBytes, ' '));
    expectTaken(std::string(boot_test::kExpectedApSecretMinBytes, '~'));
}

// uses-cert: stamp GOLD 35E3-BB34-BB21-E670
TEST(BoardApPassphrase, RefusesBytesOutsidePrintableAscii)
{
    const std::string good(boot_test::kExpectedApSecretMinBytes, 'a');
    expectInvalid(good + "\x1F");
    expectInvalid(good + "\x7F");
    expectInvalid(good + "\xC3\xA8");
}
