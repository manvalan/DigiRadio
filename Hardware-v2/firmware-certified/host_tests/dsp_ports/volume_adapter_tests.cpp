// uses-cert: stamp-file GOLD F522-BCE0-4B3C-3386
/// @file
/// Host tests of the volume port over the DSP task.

#include <gtest/gtest.h>

#include <utility>
#include <variant>

#include "dsp_ports/volume_adapter.hpp"
#include "dsp_ports_test_constants.hpp"
#include "scripted_dsp.hpp"

namespace {

using dsp_ports::test::ScriptedDsp;
using Cause = dsp::DspError;
using Told = svc::VolumeError;

/// What the port says for each failure of the DSP task.
constexpr std::pair<Cause, Told> kToldFor[] = {
    {Cause::NotPowered, Told::NotReady},
    {Cause::CoreNotRunning, Told::NotReady},
    {Cause::Busy, Told::NotReady},
    {Cause::Timeout, Told::Timeout},
    {Cause::OutcomeUnknown, Told::Timeout},
    {Cause::Spi, Told::Failed},
    {Cause::Unhealthy, Told::Failed},
    {Cause::BadArgument, Told::Failed},
    {Cause::PllNoLock, Told::Failed},
    {Cause::Download, Told::Failed},
    {Cause::BadImage, Told::Failed},
    {Cause::OptionMismatch, Told::Failed}};

/// The level in dB of the only command a set sends.
// uses-cert: stamp GOLD 8316-28A9-FE7B-CE31
double commandedDb(core::VolumeLevel level)
{
    dsp::AudioMailbox mailbox;
    ScriptedDsp chip{mailbox};
    dsp_ports::VolumeAdapter adapter{mailbox};
    EXPECT_TRUE(adapter.setVolume(level));
    const auto seen = chip.commands();
    EXPECT_EQ(seen.size(), 1);
    return std::get<dsp::SetVolumeDb>(seen.at(0)).db;
}

}  // namespace

/// One set is one volume command, at the level in dB.
// uses-cert: stamp GOLD 26F2-21DF-1535-1AA8
TEST(VolumeAdapter, SendsOneCommandAtTheLevel)
{
    EXPECT_EQ(commandedDb(dsp_ports::test::kAskedLevel),
              dsp_ports::test::kAskedLevelDb);
    EXPECT_EQ(commandedDb(dsp_ports::test::kQuietestLevel),
              dsp_ports::test::kQuietestDb);
    EXPECT_EQ(commandedDb(dsp_ports::test::kFullScaleLevel),
              dsp_ports::test::kFullScaleDb);
}

/// Every failure of the task is told as one of the port's.
// uses-cert: stamp GOLD 46FC-0EAD-FF3B-9900
TEST(VolumeAdapter, TellsEveryFailure)
{
    for (const auto& [cause, told] : kToldFor) {
        dsp::AudioMailbox mailbox;
        ScriptedDsp chip{mailbox, std::unexpected(cause)};
        dsp_ports::VolumeAdapter adapter{mailbox};
        EXPECT_EQ(adapter.setVolume(dsp_ports::test::kAskedLevel),
                  std::unexpected(told))
            << static_cast<int>(cause);
    }
}

/// A command nobody takes in time is withdrawn, never carried out later.
// uses-cert: stamp GOLD C242-43BB-48FB-99D7
TEST(VolumeAdapter, WithdrawsACommandNobodyTakes)
{
    dsp::AudioMailbox mailbox;
    dsp_ports::VolumeAdapter adapter{mailbox};
    EXPECT_EQ(adapter.setVolume(dsp_ports::test::kAskedLevel),
              std::unexpected(Told::Timeout));
    EXPECT_FALSE(mailbox.takeNext());
}
