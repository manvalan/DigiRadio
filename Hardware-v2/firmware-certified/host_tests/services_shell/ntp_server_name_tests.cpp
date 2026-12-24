// uses-cert: stamp-file GOLD 652E-339E-5485-39C6
/// @file
/// Tests of the name of a time server.
#include <gtest/gtest.h>

#include <string>

#include "clock_shell_test_constants.hpp"
#include "svc_shell/ntp_server_name.hpp"

namespace {

using namespace svc_shell_test;
using svc_shell::NtpServerName;
using svc_shell::NtpServerNameError;

// uses-cert: stamp GOLD 5283-A095-F938-DB03
TEST(NtpServerName, KeepsTheNameOfADnsHost)
{
    const auto name = NtpServerName::make("ntp-1.Example.it");
    ASSERT_TRUE(name.has_value());
    EXPECT_EQ(name->text(), "ntp-1.Example.it");
}

// uses-cert: stamp GOLD 53E9-1DCD-D9EB-C702
TEST(NtpServerName, RefusesAnEmptyName)
{
    EXPECT_EQ(NtpServerName::make("").error(), NtpServerNameError::Empty);
}

// uses-cert: stamp GOLD AF28-DC4B-FF81-5AEE
TEST(NtpServerName, TakesAtMostTheLengthOfADnsName)
{
    const std::string longest(kLongestDnsName, 'a');
    const std::string tooLong(kTooLongDnsName, 'a');
    EXPECT_TRUE(NtpServerName::make(longest).has_value());
    EXPECT_EQ(NtpServerName::make(tooLong).error(),
              NtpServerNameError::TooLong);
}

// uses-cert: stamp GOLD 3C43-76B4-E22A-45DB
TEST(NtpServerName, RefusesWhatADnsNameCannotHold)
{
    for (const char* text : {"ntp 1.it", "ntp_1.it", "ntp.it/x", "ntp.it:x",
                             "ntp\n.it", "n\xC3\xA0.it"}) {
        EXPECT_EQ(NtpServerName::make(text).error(),
                  NtpServerNameError::BadCharacter)
            << text;
    }
}

}  // namespace
