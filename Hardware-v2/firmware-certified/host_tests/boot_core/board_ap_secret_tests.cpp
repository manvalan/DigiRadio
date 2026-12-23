// uses-cert: stamp-file GOLD EF0C-D544-E903-CE0B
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
// uses-cert: stamp GOLD 559E-FBC0-E66A-62FE
void expectInvalid(const std::string& text)
{
    const auto parsed = parseBoardApPassphrase(text);
    ASSERT_FALSE(parsed.has_value());
    EXPECT_EQ(parsed.error(), ApSecretError::Invalid);
}

/// Expects the text to be taken whole.
// uses-cert: stamp GOLD E1E3-26E5-FFDA-1C82
void expectTaken(const std::string& text)
{
    const auto parsed = parseBoardApPassphrase(text);
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->view(), text);
}

}  // namespace

// uses-cert: stamp GOLD A642-CAA2-838F-FF39
TEST(BoardApPassphrase, TakesFromTwelveToSixtyThreeBytes)
{
    expectTaken(std::string(boot_test::kExpectedApSecretMinBytes, 'a'));
    expectTaken(std::string(boot_test::kExpectedApSecretMaxBytes, 'a'));
}

// uses-cert: stamp GOLD 21D1-91D5-08AE-B8BC
TEST(BoardApPassphrase, RefusesElevenBytes)
{
    expectInvalid(std::string(boot_test::kExpectedApSecretMinBytes - 1, 'a'));
}

// uses-cert: stamp GOLD 5FE3-FCAF-3471-FCF5
TEST(BoardApPassphrase, RefusesSixtyFourBytes)
{
    expectInvalid(std::string(boot_test::kExpectedApSecretMaxBytes + 1, 'a'));
}

// uses-cert: stamp GOLD 3EB7-F70A-7F05-B9E5
TEST(BoardApPassphrase, TakesTheFirstAndTheLastPrintableByte)
{
    expectTaken(std::string(boot_test::kExpectedApSecretMinBytes, ' '));
    expectTaken(std::string(boot_test::kExpectedApSecretMinBytes, '~'));
}

// uses-cert: stamp GOLD D277-7A90-6B96-6CC8
TEST(BoardApPassphrase, RefusesBytesOutsidePrintableAscii)
{
    const std::string good(boot_test::kExpectedApSecretMinBytes, 'a');
    expectInvalid(good + "\x1F");
    expectInvalid(good + "\x7F");
    expectInvalid(good + "\xC3\xA8");
}
