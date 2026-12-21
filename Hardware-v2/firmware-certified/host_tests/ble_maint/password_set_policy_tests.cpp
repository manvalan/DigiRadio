// uses-cert: stamp-file GOLD 2CA5-9DE1-528B-689E
/// @file
/// Host tests of the password set policy: who may set or change the password.

#include <array>
#include <cstdint>
#include <stdexcept>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/maintenance_password.hpp"
#include "ble_maint/password_check.hpp"
#include "ble_maint/password_set_policy.hpp"
#include "ble_maint/srp_verifier_record.hpp"
#include "srp_record_test_constants.hpp"

namespace {

using ble_maint::IPasswordCheck;
using ble_maint::MaintenancePassword;
using ble_maint::PasswordMatch;
using ble_maint::PasswordSetPolicy;
using ble_maint::SetDecision;
using ble_maint::SetRequest;
using ble_maint::SrpVerifierRecord;

/// A password with a distinctive text, sent by the client as current.
constexpr std::string_view kCurrentText = "correct horse battery";

/// Message of the failure raised when the policy asks a forbidden question.
constexpr char kNeverAskedMessage[] = "the policy must not ask the check";

/// A check that must never be asked: asking it fails the test.
// uses-cert: stamp GOLD E90F-CC20-1039-08DD
class NeverAskedCheck : public IPasswordCheck {
public:
    /// Fails: the policy is not allowed to compare in this case.
    // uses-cert: stamp GOLD C896-3A42-219C-72EB
    PasswordMatch matches(const MaintenancePassword&,
                          const SrpVerifierRecord&) const override
    {
        throw std::logic_error(kNeverAskedMessage);
    }
};

/// A check that answers one fixed outcome to every comparison.
// uses-cert: stamp GOLD FBD5-A643-F31D-7A25
class AnsweringCheck : public IPasswordCheck {
public:
    /// Creates a check that answers the given outcome.
    // uses-cert: stamp GOLD 0743-A54F-0C4D-ED5C
    explicit AnsweringCheck(PasswordMatch answer) : answer_(answer) {}

    /// Answers the fixed outcome, whatever the password.
    // uses-cert: stamp GOLD 7A2E-E7AC-FB28-428A
    PasswordMatch matches(const MaintenancePassword&,
                          const SrpVerifierRecord&) const override
    {
        return answer_;
    }

private:
    PasswordMatch answer_;
};

/// A stored record of the maximal verifier length.
// uses-cert: stamp GOLD E641-8A4D-10A8-D189
SrpVerifierRecord storedRecord()
{
    const std::array<std::uint8_t, ble_maint::kSrpSaltBytes> salt{};
    const std::vector<std::uint8_t> verifier(
        ble_maint::kSrpVerifierMaxBytes, ble_maint_test::kVerifierFill);
    return SrpVerifierRecord::make(salt, verifier).value();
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

// uses-cert: stamp GOLD 2FD7-D196-865A-7415
TEST(PasswordSetPolicy, FirstSetIsAllowedWithoutAnyCheck)
{
    EXPECT_EQ(decideWith(NeverAskedCheck(), SetRequest{nullptr, nullptr}),
              SetDecision::Allowed);
}

// uses-cert: stamp GOLD 0893-A476-63A1-80B0
TEST(PasswordSetPolicy, FirstSetIgnoresAnyCurrentPasswordWithoutCheck)
{
    const MaintenancePassword current = currentPassword();
    EXPECT_EQ(decideWith(NeverAskedCheck(), SetRequest{nullptr, &current}),
              SetDecision::Allowed);
}

// uses-cert: stamp GOLD F068-8773-5638-DC25
TEST(PasswordSetPolicy, StoredRecordWithoutCurrentIsAlreadySet)
{
    const SrpVerifierRecord record = storedRecord();
    EXPECT_EQ(decideWith(NeverAskedCheck(), SetRequest{&record, nullptr}),
              SetDecision::RefusedAlreadySet);
}

// uses-cert: stamp GOLD 5D57-1495-6A8F-3FA9
TEST(PasswordSetPolicy, MatchingCurrentPasswordIsAllowed)
{
    const SrpVerifierRecord record = storedRecord();
    const MaintenancePassword current = currentPassword();
    EXPECT_EQ(decideWith(AnsweringCheck(PasswordMatch::Match),
                         SetRequest{&record, &current}),
              SetDecision::Allowed);
}

// uses-cert: stamp GOLD 19AB-EC46-93BB-6278
TEST(PasswordSetPolicy, WrongCurrentPasswordIsRefused)
{
    const SrpVerifierRecord record = storedRecord();
    const MaintenancePassword current = currentPassword();
    EXPECT_EQ(decideWith(AnsweringCheck(PasswordMatch::Mismatch),
                         SetRequest{&record, &current}),
              SetDecision::RefusedWrongCurrent);
}
