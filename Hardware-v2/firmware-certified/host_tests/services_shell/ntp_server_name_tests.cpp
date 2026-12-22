// uses-cert: stamp-file GOLD B7DA-1E94-7B1E-8ACC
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

// uses-cert: stamp GOLD 4F4C-BA9B-FE23-CC24
TEST(NtpServerName, KeepsTheNameOfADnsHost)
{
    const auto name = NtpServerName::make("ntp-1.Example.it");
    ASSERT_TRUE(name.has_value());
    EXPECT_EQ(name->text(), "ntp-1.Example.it");
}

// uses-cert: stamp GOLD ACC1-A542-6971-7636
TEST(NtpServerName, RefusesAnEmptyName)
{
    EXPECT_EQ(NtpServerName::make("").error(), NtpServerNameError::Empty);
}

// uses-cert: stamp GOLD BCA5-5B97-D269-1712
TEST(NtpServerName, TakesAtMostTheLengthOfADnsName)
{
    const std::string longest(kLongestDnsName, 'a');
    const std::string tooLong(kTooLongDnsName, 'a');
    EXPECT_TRUE(NtpServerName::make(longest).has_value());
    EXPECT_EQ(NtpServerName::make(tooLong).error(),
              NtpServerNameError::TooLong);
}

// uses-cert: stamp GOLD 348D-8CEC-115F-3676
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
