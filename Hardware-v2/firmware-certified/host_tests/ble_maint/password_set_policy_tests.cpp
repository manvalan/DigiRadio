// uses-cert: stamp-file GOLD 5655-A306-434C-354A
/// @file
/// Host tests of the password set policy: who may set or change the password.

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/maintenance_password.hpp"
#include "ble_maint/password_check.hpp"
#include "ble_maint/password_set_policy.hpp"
#include "ble_maint/password_record.hpp"
#include "srp_record_test_constants.hpp"

namespace {

using ble_maint::IPasswordCheck;
using ble_maint::MaintenancePassword;
using ble_maint::PasswordMatch;
using ble_maint::PasswordSetPolicy;
using ble_maint::SetDecision;
using ble_maint::SetRequest;
using ble_maint::PasswordRecord;

/// A password with a distinctive text, sent by the client as current.
constexpr std::string_view kCurrentText = "correct horse battery";

/// Comparisons the policy must make when it asks the check nothing.
constexpr std::size_t kNoComparison = 0;

/// Comparisons the policy must make when it asks the check once.
constexpr std::size_t kOneComparison = 1;

/// A check that counts the comparisons it is asked for, in an outside
/// counter, and answers one fixed outcome to every comparison.
// uses-cert: stamp GOLD 437D-9C29-FD3B-A6AA
class CountingCheck : public IPasswordCheck {
public:
    /// Creates a check that counts into asked and answers the given outcome.
        // uses-cert: stamp GOLD 85BC-3528-BBF0-5D98
        CountingCheck(std::size_t& asked, PasswordMatch answer)
        : asked_(asked), answer_(answer)
    {
    }

    /// Counts the comparison and answers the fixed outcome.
        // uses-cert: stamp GOLD 67E8-8936-E96F-B16A
        PasswordMatch matches(const MaintenancePassword&,
                          const PasswordRecord&) const override
    {
        ++asked_;
        return answer_;
    }

private:
    std::size_t& asked_;
    PasswordMatch answer_;
};

/// A stored record of the maximal verifier length.
// uses-cert: stamp GOLD 455C-4CB1-F863-22FB
PasswordRecord storedRecord()
{
    const std::array<std::uint8_t, ble_maint::kSrpSaltBytes> salt{};
    const std::vector<std::uint8_t> verifier(
        ble_maint::kSrpVerifierMaxBytes, ble_maint_test::kVerifierFill);
    const ble_maint::PasswordHash hash{{}, {},
                                 ble_maint::kDefaultPbkdf2Iterations};
    return PasswordRecord::make(salt, verifier, hash).value();
}

/// The password the client sends as current.
// uses-cert: stamp GOLD D87A-F5A2-8BFF-3616
MaintenancePassword currentPassword()
{
    return MaintenancePassword::create(kCurrentText).value();
}

/// The policy decision for the request, against the given check.
// uses-cert: stamp GOLD EDCA-BE4B-7E4D-89FF
SetDecision decideWith(const IPasswordCheck& check,
                       const SetRequest& request)
{
    return PasswordSetPolicy(check).decide(request);
}

}  // namespace

// uses-cert: stamp GOLD A7E2-6C92-259E-281E
TEST(PasswordSetPolicy, FirstSetIsAllowedWithoutAnyComparison)
{
    std::size_t asked = 0;
    const CountingCheck check(asked, PasswordMatch::Mismatch);
    EXPECT_EQ(decideWith(check, SetRequest{nullptr, nullptr}),
              SetDecision::Allowed);
    EXPECT_EQ(asked, kNoComparison);
}

// uses-cert: stamp GOLD DE27-4768-6DA5-B1A4
TEST(PasswordSetPolicy, FirstSetIgnoresAnyCurrentPasswordWithoutComparison)
{
    std::size_t asked = 0;
    const CountingCheck check(asked, PasswordMatch::Mismatch);
    const MaintenancePassword current = currentPassword();
    EXPECT_EQ(decideWith(check, SetRequest{nullptr, &current}),
              SetDecision::Allowed);
    EXPECT_EQ(asked, kNoComparison);
}

// uses-cert: stamp GOLD 6940-40AD-BAAF-570E
TEST(PasswordSetPolicy, StoredRecordWithoutCurrentIsAlreadySet)
{
    std::size_t asked = 0;
    const CountingCheck check(asked, PasswordMatch::Mismatch);
    const PasswordRecord record = storedRecord();
    EXPECT_EQ(decideWith(check, SetRequest{&record, nullptr}),
              SetDecision::RefusedAlreadySet);
    EXPECT_EQ(asked, kNoComparison);
}

// uses-cert: stamp GOLD 8A31-7448-9A8A-CA2B
TEST(PasswordSetPolicy, MatchingCurrentPasswordIsAllowed)
{
    std::size_t asked = 0;
    const CountingCheck check(asked, PasswordMatch::Match);
    const PasswordRecord record = storedRecord();
    const MaintenancePassword current = currentPassword();
    EXPECT_EQ(decideWith(check, SetRequest{&record, &current}),
              SetDecision::Allowed);
    EXPECT_EQ(asked, kOneComparison);
}

// uses-cert: stamp GOLD 0393-5B67-AD04-0B70
TEST(PasswordSetPolicy, WrongCurrentPasswordIsRefused)
{
    std::size_t asked = 0;
    const CountingCheck check(asked, PasswordMatch::Mismatch);
    const PasswordRecord record = storedRecord();
    const MaintenancePassword current = currentPassword();
    EXPECT_EQ(decideWith(check, SetRequest{&record, &current}),
              SetDecision::RefusedWrongCurrent);
    EXPECT_EQ(asked, kOneComparison);
}
