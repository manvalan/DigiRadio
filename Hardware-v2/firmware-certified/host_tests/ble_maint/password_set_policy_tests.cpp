// uses-cert: stamp-file GOLD 647A-3D50-CB71-EC15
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
// uses-cert: stamp GOLD EFEC-C2BB-4084-D617
class CountingCheck : public IPasswordCheck {
public:
    /// Creates a check that counts into asked and answers the given outcome.
        // uses-cert: stamp GOLD 775E-EEC6-4742-511C
        CountingCheck(std::size_t& asked, PasswordMatch answer)
        : asked_(asked), answer_(answer)
    {
    }

    /// Counts the comparison and answers the fixed outcome.
        // uses-cert: stamp GOLD CC85-1AD3-B448-312F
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
// uses-cert: stamp GOLD B0D6-87FE-B2B9-CF9B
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
// uses-cert: stamp GOLD 1E2D-7D58-C60E-D262
MaintenancePassword currentPassword()
{
    return MaintenancePassword::create(kCurrentText).value();
}

/// The policy decision for the request, against the given check.
// uses-cert: stamp GOLD 94E1-FF9D-6F91-EC68
SetDecision decideWith(const IPasswordCheck& check,
                       const SetRequest& request)
{
    return PasswordSetPolicy(check).decide(request);
}

}  // namespace

// uses-cert: stamp GOLD 6A1B-603F-924C-0F88
TEST(PasswordSetPolicy, FirstSetIsAllowedWithoutAnyComparison)
{
    std::size_t asked = 0;
    const CountingCheck check(asked, PasswordMatch::Mismatch);
    EXPECT_EQ(decideWith(check, SetRequest{nullptr, nullptr}),
              SetDecision::Allowed);
    EXPECT_EQ(asked, kNoComparison);
}

// uses-cert: stamp GOLD DE69-B016-7D41-F476
TEST(PasswordSetPolicy, FirstSetIgnoresAnyCurrentPasswordWithoutComparison)
{
    std::size_t asked = 0;
    const CountingCheck check(asked, PasswordMatch::Mismatch);
    const MaintenancePassword current = currentPassword();
    EXPECT_EQ(decideWith(check, SetRequest{nullptr, &current}),
              SetDecision::Allowed);
    EXPECT_EQ(asked, kNoComparison);
}

// uses-cert: stamp GOLD 3390-A611-7F4D-497D
TEST(PasswordSetPolicy, StoredRecordWithoutCurrentIsAlreadySet)
{
    std::size_t asked = 0;
    const CountingCheck check(asked, PasswordMatch::Mismatch);
    const PasswordRecord record = storedRecord();
    EXPECT_EQ(decideWith(check, SetRequest{&record, nullptr}),
              SetDecision::RefusedAlreadySet);
    EXPECT_EQ(asked, kNoComparison);
}

// uses-cert: stamp GOLD 8CF5-A51F-7895-346D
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

// uses-cert: stamp GOLD B261-456E-68CC-AF4E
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
