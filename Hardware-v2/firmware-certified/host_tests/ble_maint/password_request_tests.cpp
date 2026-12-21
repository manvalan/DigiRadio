// uses-cert: stamp-file GOLD 7A02-B3E9-C2F1-8A47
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
// uses-cert: stamp GOLD 0F19-D558-8B5A-5A22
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
// uses-cert: stamp GOLD D365-E346-9C5A-E85D
TEST(PasswordRequest, NewPasswordAlone)
{
    const auto parsed = ble_maint::parsePasswordRequest(newOnlyBody(kNewText));
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->password.reveal(), kNewText);
    EXPECT_FALSE(parsed->current.has_value());
}

/// A body with both passwords carries both.
// uses-cert: stamp GOLD 3705-7951-084A-406F
TEST(PasswordRequest, NewAndCurrentPassword)
{
    const auto parsed =
        ble_maint::parsePasswordRequest(bothBody(kNewText, kCurrentText));
    ASSERT_TRUE(parsed);
    ASSERT_TRUE(parsed->current.has_value());
    EXPECT_EQ(parsed->current->reveal(), kCurrentText);
}

/// A body that is not a flat object, or has another key, is malformed.
// uses-cert: stamp GOLD 454D-3BA1-308A-DAE1
TEST(PasswordRequest, MalformedBodies)
{
    EXPECT_EQ(refusalOf("not json"), PasswordRequestError::Malformed);
    EXPECT_EQ(refusalOf("{\"password\":\"x\",\"other\":\"y\"}"),
              PasswordRequestError::Malformed);
}

/// Without the new password the request is refused.
// uses-cert: stamp GOLD 34B5-A9E8-86D6-2F4C
TEST(PasswordRequest, MissingPassword)
{
    EXPECT_EQ(refusalOf("{\"current\":\"fake-current-pass-2\"}"),
              PasswordRequestError::MissingPassword);
}

/// A new password that the rules refuse, and a current one that cannot be a
/// password, give two distinct errors.
// uses-cert: stamp GOLD 5ACD-D2E4-B910-7DDA
TEST(PasswordRequest, InvalidPasswords)
{
    EXPECT_EQ(refusalOf(newOnlyBody("short")),
              PasswordRequestError::InvalidPassword);
    EXPECT_EQ(refusalOf(bothBody(kNewText, "short")),
              PasswordRequestError::InvalidCurrent);
}
