// uses-cert: stamp-file GOLD D4AB-74B1-EB5F-177D
/// @file
/// Tests of the health member about the copy of the network.
#include <gtest/gtest.h>

#include <string>

#include "../section_text.hpp"
#include "boot/safe_copy_section.hpp"

namespace {

/// The value of the section once the state is published.
// uses-cert: stamp GOLD 70A3-F999-24ED-5B68
std::optional<std::string> valueFor(boot::MirrorOutcome outcome)
{
    boot::MirrorStatusCell status;
    status.set(outcome);
    return boot_test::textOf(boot::SafeCopySection(status).renderValue());
}

}  // namespace

// uses-cert: stamp GOLD 7390-587A-1E4C-037E
TEST(SafeCopySection, IsNamedSafeCopy)
{
    const boot::MirrorStatusCell status;

    EXPECT_EQ(boot::SafeCopySection(status).name().text(), "safe_copy");
}

// uses-cert: stamp GOLD AFD5-1650-82F7-CC26
TEST(SafeCopySection, StartsNotCopiedAndNotSettled)
{
    const boot::MirrorStatusCell status;

    EXPECT_EQ(boot_test::textOf(boot::SafeCopySection(status).renderValue()),
              R"({"copied":false,"reason":"not_settled"})");
}

// uses-cert: stamp GOLD 1C48-8F0A-18F7-6F2B
TEST(SafeCopySection, IsCopiedWhenWrittenOrAlreadyThere)
{
    EXPECT_EQ(valueFor(boot::MirrorOutcome::Copied),
              R"({"copied":true,"reason":"copied"})");
    EXPECT_EQ(valueFor(boot::MirrorOutcome::SameAlready),
              R"({"copied":true,"reason":"same_already"})");
}

// uses-cert: stamp GOLD FD23-7A84-7941-2929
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
}
