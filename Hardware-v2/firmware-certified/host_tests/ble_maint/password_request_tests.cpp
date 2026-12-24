// uses-cert: stamp-file GOLD DEFE-659F-A53A-0642
/// @file
/// Host tests of the password request: a small JSON object with the new
/// password and, when one is set, the current one.

#include <optional>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "ble_maint/password_request.hpp"
#include "password_body.hpp"

namespace {

using ble_maint::PasswordRequestError;
using ble_maint_test::bothBody;
using ble_maint_test::newOnlyBody;

/// Two valid, plainly fake passwords.
constexpr char kNewText[] = "fake-new-password-1";
constexpr char kCurrentText[] = "fake-current-pass-2";

/// The reason a body is refused, or nothing when it is accepted.
// uses-cert: stamp GOLD 8433-599C-304A-074E
std::optional<PasswordRequestError> refusalOf(const std::string& json)
{
    const auto parsed = ble_maint::parsePasswordRequest(json);
    if (parsed) {
        return std::nullopt;
    }
    return parsed.error();
}

}  // namespace

/// A body with only the new password has no current one.
// uses-cert: stamp GOLD EE06-587B-14B3-DCB1
TEST(PasswordRequest, NewPasswordAlone)
{
    const auto parsed = ble_maint::parsePasswordRequest(newOnlyBody(kNewText));
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->password.reveal(), kNewText);
    EXPECT_FALSE(parsed->current.has_value());
}

/// A body with both passwords carries both.
// uses-cert: stamp GOLD F668-1F45-D5C3-7273
TEST(PasswordRequest, NewAndCurrentPassword)
{
    const auto parsed =
        ble_maint::parsePasswordRequest(bothBody(kNewText, kCurrentText));
    ASSERT_TRUE(parsed);
    ASSERT_TRUE(parsed->current.has_value());
    EXPECT_EQ(parsed->current->reveal(), kCurrentText);
}

/// A body that is not a flat object, or has another key, is malformed.
// uses-cert: stamp GOLD 8911-B261-9F53-87CB
TEST(PasswordRequest, MalformedBodies)
{
    EXPECT_EQ(refusalOf("not json"), PasswordRequestError::Malformed);
    EXPECT_EQ(refusalOf("{\"password\":\"x\",\"other\":\"y\"}"),
              PasswordRequestError::Malformed);
}

/// Without the new password the request is refused.
// uses-cert: stamp GOLD 49AC-DC70-5DA5-5576
TEST(PasswordRequest, MissingPassword)
{
    EXPECT_EQ(refusalOf("{\"current\":\"fake-current-pass-2\"}"),
              PasswordRequestError::MissingPassword);
}

/// A new password that the rules refuse, and a current one that cannot be a
/// password, give two distinct errors.
// uses-cert: stamp GOLD 1E83-93F0-32BA-D41A
TEST(PasswordRequest, InvalidPasswords)
{
    EXPECT_EQ(refusalOf(newOnlyBody("short")),
              PasswordRequestError::InvalidPassword);
    EXPECT_EQ(refusalOf(bothBody(kNewText, "short")),
              PasswordRequestError::InvalidCurrent);
}
