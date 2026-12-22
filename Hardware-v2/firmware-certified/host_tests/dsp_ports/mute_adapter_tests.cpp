// uses-cert: stamp-file GOLD CDC1-F842-C0CD-A445
/// @file
/// Host tests of the mute over the DSP task.

#include <gtest/gtest.h>

#include <variant>

#include "dsp_ports/mute_adapter.hpp"
#include "scripted_dsp.hpp"

namespace {

using dsp_ports::test::ScriptedDsp;

}  // namespace

/// mute() and unmute() each send their command.
// uses-cert: stamp GOLD 527E-E202-9592-6D89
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
// uses-cert: stamp GOLD EB2E-1230-7DC3-B8C3
TEST(MuteAdapter, TellsAMissingSupply)
{
    dsp::AudioMailbox mailbox;
    ScriptedDsp chip{mailbox, std::unexpected(dsp::DspError::NotPowered)};
    dsp_ports::MuteAdapter adapter{mailbox};
    EXPECT_EQ(adapter.mute().error(), svc::SourceError::AnalogOff);
    EXPECT_EQ(adapter.unmute().error(), svc::SourceError::AnalogOff);
}

/// Any other failure names the operation that failed.
// uses-cert: stamp GOLD DA20-5A4D-0688-C035
TEST(MuteAdapter, NamesTheFailedOperation)
{
    dsp::AudioMailbox mailbox;
    ScriptedDsp chip{mailbox, std::unexpected(dsp::DspError::Spi)};
    dsp_ports::MuteAdapter adapter{mailbox};
    EXPECT_EQ(adapter.mute().error(), svc::SourceError::MuteFailed);
    EXPECT_EQ(adapter.unmute().error(), svc::SourceError::UnmuteFailed);
}
