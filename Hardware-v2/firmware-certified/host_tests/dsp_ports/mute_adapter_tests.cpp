// uses-cert: stamp-file GOLD 64FF-C020-EC49-B7AF
/// @file
/// Host tests of the mute over the DSP task.

#include <gtest/gtest.h>

#include <variant>

#include "dsp_error_outcomes.hpp"
#include "dsp_ports/mute_adapter.hpp"
#include "scripted_dsp.hpp"

namespace {

using dsp_ports::test::ScriptedDsp;

}  // namespace

/// mute() and unmute() each send their command.
// uses-cert: stamp GOLD F291-5DEB-E11A-111C
TEST(MuteAdapter, SendsMuteAndUnmute)
{
    dsp::AudioMailbox mailbox;
    ScriptedDsp chip{mailbox};
    dsp_ports::MuteAdapter adapter{mailbox};
    EXPECT_TRUE(adapter.mute());
    EXPECT_TRUE(adapter.unmute());
    const auto seen = chip.commands();
    ASSERT_EQ(seen.size(), 2);
    EXPECT_TRUE(std::holds_alternative<dsp::Mute>(seen.front()));
    EXPECT_TRUE(std::holds_alternative<dsp::Unmute>(seen.back()));
}

/// Without the supply both say AnalogOff.
// uses-cert: stamp GOLD AD99-5849-52A7-A6CF
TEST(MuteAdapter, TellsAMissingSupply)
{
    dsp::AudioMailbox mailbox;
    ScriptedDsp chip{mailbox, std::unexpected(dsp::DspError::NotPowered)};
    dsp_ports::MuteAdapter adapter{mailbox};
    EXPECT_EQ(adapter.mute().error(), svc::SourceError::AnalogOff);
    EXPECT_EQ(adapter.unmute().error(), svc::SourceError::AnalogOff);
}

/// Any other failure names the operation that failed.
// uses-cert: stamp GOLD F5FB-99B7-5C8D-56BD
TEST(MuteAdapter, NamesTheFailedOperation)
{
    dsp::AudioMailbox mailbox;
    ScriptedDsp chip{mailbox, std::unexpected(dsp::DspError::Spi)};
    dsp_ports::MuteAdapter adapter{mailbox};
    EXPECT_EQ(adapter.mute().error(), svc::SourceError::MuteFailed);
    EXPECT_EQ(adapter.unmute().error(), svc::SourceError::UnmuteFailed);
}

/// Every cause of the DSP task has its fixed answer to mute and unmute.
// uses-cert: stamp GOLD 0114-675D-A157-236C
TEST(MuteAdapter, AnswersEveryCauseOfTheDspTask)
{
    std::size_t at = 0;
    for (const auto& row : dsp_ports::test::outcomes::kCauses) {
        EXPECT_EQ(std::to_underlying(row.cause), at++);
        dsp::AudioMailbox mailbox;
        ScriptedDsp chip{mailbox, std::unexpected(row.cause)};
        dsp_ports::MuteAdapter adapter{mailbox};
        EXPECT_EQ(adapter.mute().error(), row.mute) << "cause " << at;
        EXPECT_EQ(adapter.unmute().error(), row.unmute) << "cause " << at;
    }
}

/// Under a held sound both mute() and unmute() give its reason.
// uses-cert: stamp GOLD 02FA-0C47-7564-ABC4
TEST(MuteAdapter, TellsAHeldSoundWithItsReason)
{
    for (const auto& row : dsp_ports::test::outcomes::kCauses) {
        if (!svc::isHeld(row.route)) {
            continue;
        }
        dsp::AudioMailbox mailbox;
        ScriptedDsp chip{mailbox, std::unexpected(row.cause)};
        dsp_ports::MuteAdapter adapter{mailbox};
        EXPECT_EQ(adapter.mute().error(), row.route);
        EXPECT_EQ(adapter.unmute().error(), row.route);
    }
}
