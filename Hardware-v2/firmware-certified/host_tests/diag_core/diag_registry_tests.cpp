// uses-cert: stamp-file GOLD B04F-B64D-45A2-2FA4
/// @file
/// Host tests of the registry of the peripheral checks.

#include <cstddef>

#include <gtest/gtest.h>

#include "diag/diag_registry.hpp"
#include "diag_fakes.hpp"

namespace {

using diag::Outcome;
using diag::PeripheralCheck;

}  // namespace

// uses-cert: stamp GOLD B047-44DC-71E2-80F3
TEST(DiagRegistry, EmptyRegistryHasNotRun)
{
    const diag::DiagRegistry registry;
    EXPECT_EQ(registry.summary(), Outcome::NotRun);
}

// uses-cert: stamp GOLD 0231-52E4-F83B-856A
TEST(DiagRegistry, UnregisteredCheckReadsAsNotRegistered)
{
    const diag::DiagRegistry registry;
    const auto reading = registry.reading(PeripheralCheck::Gauge);
    EXPECT_EQ(reading.outcome, Outcome::NotRun);
    EXPECT_STREQ(reading.detail.data(), "not_registered");
}

// uses-cert: stamp GOLD 88F8-3D86-5CE3-E6A8
TEST(DiagRegistry, AllPassedIsPassed)
{
    const diag_test::FilledRegistry filled;
    EXPECT_EQ(filled.registry.summary(), Outcome::Passed);
}

// uses-cert: stamp GOLD F816-384B-20DA-8A3D
TEST(DiagRegistry, AnyOneMissingCheckIsNotRun)
{
    for (std::size_t at = 0; at < diag::kPeripheralCheckCount; ++at) {
        const diag_test::FilledRegistry filled{at};
        EXPECT_EQ(filled.registry.summary(), Outcome::NotRun);
    }
}

// uses-cert: stamp GOLD BD3C-E35B-5347-AA88
TEST(DiagRegistry, AnyOneFailedCheckIsFailed)
{
    for (std::size_t at = 0; at < diag::kPeripheralCheckCount; ++at) {
        diag_test::FilledRegistry filled;
        filled.checks[at].outcome = Outcome::Failed;
        EXPECT_EQ(filled.registry.summary(), Outcome::Failed);
    }
}

// uses-cert: stamp GOLD B544-CECF-E4E8-34B6
TEST(DiagRegistry, FailedWinsOverNotRun)
{
    diag_test::FilledRegistry filled;
    filled.checks.front().outcome = Outcome::NotRun;
    filled.checks.back().outcome = Outcome::Failed;
    EXPECT_EQ(filled.registry.summary(), Outcome::Failed);
}

// uses-cert: stamp GOLD 7030-CF03-7CD4-A62B
TEST(DiagRegistry, SummaryReadsEachCheckOnce)
{
    const diag_test::FilledRegistry filled;
    static_cast<void>(filled.registry.summary());
    for (const auto& check : filled.checks) {
        EXPECT_EQ(check.count.reads, 1);
    }
}

// uses-cert: stamp GOLD 97A0-C611-A1B9-783E
TEST(DiagRegistry, DuplicateIsRefusedAndTheFirstIsKept)
{
    diag_test::FilledRegistry filled;
    diag_test::FakeCheck other;
    other.outcome = Outcome::Failed;
    const auto added = filled.registry.add(PeripheralCheck::Charger, other);
    ASSERT_FALSE(added.has_value());
    EXPECT_EQ(added.error(), platform::PlatformError::BadArgument);
    EXPECT_EQ(filled.registry.reading(PeripheralCheck::Charger).outcome,
              Outcome::Passed);
}

// uses-cert: stamp GOLD 7F9D-919D-1AA5-58B6
TEST(DiagRegistry, IdOutsideTheListIsRefused)
{
    diag::DiagRegistry registry;
    const diag_test::FakeCheck check;
    const auto outside =
        static_cast<PeripheralCheck>(diag::kPeripheralCheckCount);
    const auto added = registry.add(outside, check);
    ASSERT_FALSE(added.has_value());
    EXPECT_EQ(added.error(), platform::PlatformError::BadArgument);
    EXPECT_EQ(registry.reading(outside).outcome, Outcome::NotRun);
    EXPECT_EQ(check.count.reads, 0);
    EXPECT_EQ(registry.registrations(), diag::Registrations::Refused);
    EXPECT_EQ(registry.summary(), Outcome::Failed);
}

// uses-cert: stamp GOLD CD9A-E9B7-21B8-A2FC
TEST(DiagRegistry, DuplicateMakesTheSummaryFailedWithAllChecksPassing)
{
    diag_test::FilledRegistry filled;
    EXPECT_EQ(filled.registry.registrations(),
              diag::Registrations::AllAccepted);
    const diag_test::FakeCheck other;
    ASSERT_FALSE(filled.registry.add(PeripheralCheck::Charger, other));
    EXPECT_EQ(filled.registry.registrations(), diag::Registrations::Refused);
    EXPECT_EQ(filled.registry.summary(), Outcome::Failed);
}
