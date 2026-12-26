// uses-cert: stamp-file GOLD F45D-165A-B2A5-39D7
/// @file
/// Tests of the health member about the copy of the network.
#include <gtest/gtest.h>

#include <string>

#include "../section_text.hpp"
#include "boot/safe_copy_section.hpp"

namespace {

/// The value of the section once the state is published.
// uses-cert: stamp GOLD EB48-C0F4-F339-5C17
std::optional<std::string> valueFor(boot::MirrorOutcome outcome)
{
    boot::MirrorStatusCell status;
    status.set(outcome);
    return boot_test::textOf(boot::SafeCopySection(status).renderValue());
}

}  // namespace

// uses-cert: stamp GOLD 623B-AB7F-4618-BA05
TEST(SafeCopySection, IsNamedSafeCopy)
{
    const boot::MirrorStatusCell status;

    EXPECT_EQ(boot::SafeCopySection(status).name().text(), "safe_copy");
}

// uses-cert: stamp GOLD E65A-6395-4EBB-AA02
TEST(SafeCopySection, StartsNotCopiedAndNotSettled)
{
    const boot::MirrorStatusCell status;

    EXPECT_EQ(boot_test::textOf(boot::SafeCopySection(status).renderValue()),
              R"({"copied":false,"reason":"not_settled"})");
}

// uses-cert: stamp GOLD 14A4-C0F8-EE7A-8781
TEST(SafeCopySection, IsCopiedWhenWrittenOrAlreadyThere)
{
    EXPECT_EQ(valueFor(boot::MirrorOutcome::Copied),
              R"({"copied":true,"reason":"copied"})");
    EXPECT_EQ(valueFor(boot::MirrorOutcome::SameAlready),
              R"({"copied":true,"reason":"same_already"})");
}

// uses-cert: stamp GOLD B1CA-3CE7-443F-C73C
TEST(SafeCopySection, IsNotCopiedForEveryOtherState)
{
    EXPECT_EQ(valueFor(boot::MirrorOutcome::SsidTooLong),
              R"({"copied":false,"reason":"too_long"})");
    EXPECT_EQ(valueFor(boot::MirrorOutcome::KeyIsHex64),
              R"({"copied":false,"reason":"too_long"})");
    EXPECT_EQ(valueFor(boot::MirrorOutcome::Unfit),
              R"({"copied":false,"reason":"too_long"})");
    EXPECT_EQ(valueFor(boot::MirrorOutcome::OtaInProgress),
              R"({"copied":false,"reason":"ota_in_progress"})");
    EXPECT_EQ(valueFor(boot::MirrorOutcome::StoreFailed),
              R"({"copied":false,"reason":"store_failed"})");
    EXPECT_EQ(valueFor(boot::MirrorOutcome::SafeKept),
              R"({"copied":false,"reason":"safe_kept"})");
}
