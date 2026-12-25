// uses-cert: stamp-file GOLD 36EF-4553-E102-DC48
/// @file
/// Tests of the one note of each rolled back image.
#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <optional>

#include "../sample_digest.hpp"
#include "boot/rollback_note.hpp"
#include "fake_safe_switch_note.hpp"

namespace {

using test_digest::image;
using boot::SafeSwitchReason;

// uses-cert: stamp GOLD 7AA4-6FB0-C8B1-C74F
class OtherFake final : public boot::IRolledBackImage {
public:
    std::optional<core::Sha256Digest> held;

    // uses-cert: stamp GOLD 83CD-0C13-C09C-36AF
    [[nodiscard]] std::optional<core::Sha256Digest> rolledBack()
        const override
    {
        return held;
    }
};

// uses-cert: stamp GOLD 3E7E-B8D6-72CC-06B4
class SeenFake final : public boot::IRollbackSeen {
public:
    std::optional<core::Sha256Digest> held;
    bool unreadable = false;

    // uses-cert: stamp GOLD A395-5BD9-7741-2E3A
    [[nodiscard]] std::expected<boot::RollbackNoted, boot::HistoryError> read(
        const core::Sha256Digest& asked) const noexcept override
    {
        if (unreadable) {
            return std::unexpected(boot::HistoryError::ReadFailed);
        }
        return held == asked ? boot::RollbackNoted::Yes
                             : boot::RollbackNoted::No;
    }

    // uses-cert: stamp GOLD 4FDA-283C-0E1F-E6D4
    [[nodiscard]] std::expected<void, boot::HistoryError> record(
        const core::Sha256Digest& dealt) noexcept override
    {
        held = dealt;
        return {};
    }
};

// uses-cert: stamp GOLD 60A1-9C90-3E8C-4143
class RollbackNoteTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 4CFE-C059-62B2-C276
    RollbackNoteTest() { other_.held = image(1); }

    // uses-cert: stamp GOLD 455B-D84E-784E-ECCE
    void start() { boot::noteRollback({other_, seen_, note_}); }

    OtherFake other_;
    SeenFake seen_;
    fakes::OwnSwitchNote note_;
};

}  // namespace

// uses-cert: stamp GOLD 9563-8325-74D4-E08F
TEST_F(RollbackNoteTest, ARolledBackImageIsNotedOnce)
{
    start();
    EXPECT_EQ(note_.held, SafeSwitchReason::Rollback);

    note_.held = SafeSwitchReason::BootButton;
    start();

    EXPECT_EQ(note_.held, SafeSwitchReason::BootButton);
}

// uses-cert: stamp GOLD A894-002B-50F5-1B10
TEST_F(RollbackNoteTest, AnotherRolledBackImageIsNotedAgain)
{
    start();
    note_.held = SafeSwitchReason::BootButton;
    other_.held = image(2);

    start();

    EXPECT_EQ(note_.held, SafeSwitchReason::Rollback);
}

// uses-cert: stamp GOLD 8FF8-A200-B5A3-B30A
TEST_F(RollbackNoteTest, WithNoRolledBackImageNothingIsWritten)
{
    other_.held.reset();

    start();

    EXPECT_FALSE(note_.held.has_value());
    EXPECT_FALSE(seen_.held.has_value());
}

// uses-cert: stamp GOLD 7251-13C9-2CB4-3F6F
TEST_F(RollbackNoteTest, ARejectionAlreadyNotedStays)
{
    note_.held = SafeSwitchReason::Rejected;

    start();

    EXPECT_EQ(note_.held, SafeSwitchReason::Rejected);
    EXPECT_EQ(seen_.held, image(1));
}

// uses-cert: stamp GOLD 0217-5261-3CC5-5B82
TEST_F(RollbackNoteTest, AnUnwrittenNoteIsTriedAtTheNextStart)
{
    note_.broken = true;
    start();
    EXPECT_FALSE(seen_.held.has_value());

    note_.broken = false;
    start();

    EXPECT_EQ(note_.held, SafeSwitchReason::Rollback);
}

// uses-cert: stamp GOLD 9833-465F-F128-15B1
TEST_F(RollbackNoteTest, AnUnreadableMemoryWritesNothing)
{
    seen_.unreadable = true;

    start();

    EXPECT_FALSE(note_.held.has_value());
}
