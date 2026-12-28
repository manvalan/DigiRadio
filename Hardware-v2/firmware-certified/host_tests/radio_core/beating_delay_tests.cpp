// uses-cert: stamp-file GOLD 09CE-E217-9E34-D8C5
/// @file
/// Host tests of the beating pause: the longest silence of a cold tune.

#include <algorithm>

#include <gtest/gtest.h>

#include "factory_setup.hpp"
#include "fm_test_values.hpp"
#include "crystal_values.hpp"
#include "beating_delay_test_constants.hpp"
#include "calibration_test_constants.hpp"
#include "boot/boot_constants.hpp"
#include "radio/beating_delay.hpp"
#include "radio/post_boot_configurator.hpp"
#include "service_rig.hpp"

namespace {

using radio_test::FakeRadioTime;

/// Half of the watchdog timeout, the margin a supervised task keeps, in the
/// unit of the fake clock.
constexpr auto kWatchdogMs =
    static_cast<std::uint64_t>(boot::kHeartbeatTimeout.value()) / 2;

/// Longest silence a task may keep: the longest block plus one period
/// must stay under half the watchdog timeout (Architetto 22/12 20:18 UTC).
/// An operation longer than this budget must therefore beat inside it.
constexpr auto kSilenceBudgetMs = kWatchdogMs / 2;

/// Watchdog that keeps the longest silence.
// uses-cert: stamp GOLD 1538-CCE3-98E0-675F
class GapAlive final : public radio::IAlive {
public:
    // uses-cert: stamp GOLD 334D-BCEC-EFA2-87D1
    explicit GapAlive(const core::IMonotonicClock& clock) noexcept
        : clock_(clock)
    {
    }

    // uses-cert: stamp GOLD 02CC-1BE5-EB89-4BF0
    void beat() override
    {
        longest_ = std::max(longest_, nowMs() - last_);
        last_ = nowMs();
    }

    // uses-cert: stamp GOLD 24A0-8991-CBBF-2099
    [[nodiscard]] std::uint64_t longestMs() const noexcept
    {
        return longest_;
    }

private:
    /// Milliseconds since the boot, as the clock reads them.
    // uses-cert: stamp GOLD 3B77-C4E0-F98A-7817
    [[nodiscard]] std::uint64_t nowMs() const
    {
        return static_cast<std::uint64_t>(
            clock_.now().fromOrigin().value());
    }

    const core::IMonotonicClock& clock_;
    std::uint64_t last_ = 0;
    std::uint64_t longest_ = 0;
};

/// RSTB and the chip behind the analog gates.
// uses-cert: stamp GOLD D0C2-D2AF-E3BD-C47E
struct BootLines {
    // uses-cert: stamp GOLD CB94-166C-3DE4-19C6
    BootLines(radio_test::Bench& bench,
              radio_test::ServiceChip& chip,
              const radio::IAnalogState& analog)
        : pin(bench.journal), gates(analog, pin, chip)
    {
    }

    radio_test::JournalPin pin;
    radio_test::ServiceGates gates;
};

/// The waits of the chip, each of them beating.
// uses-cert: stamp GOLD 9530-D16B-C0D6-307F
struct BeatingPause {
    // uses-cert: stamp GOLD B87A-F8A5-79FB-A992
    explicit BeatingPause(radio_test::Bench& bench) noexcept
        : alive(bench.time),
          journalDelay(bench.time, bench.journal),
          delay(journalDelay, alive)
    {
    }

    GapAlive alive;
    radio_test::JournalDelay journalDelay;
    radio::BeatingDelay delay;
};

/// The lines and the transport, with every wait beating.
// uses-cert: stamp GOLD B892-609D-4CD8-04F7
struct BeatingWires {
    // uses-cert: stamp GOLD F12A-FFD8-1D63-FB5B
    BeatingWires(radio_test::Bench& bench,
                 radio_test::ServiceChip& chip,
                 const radio::IAnalogState& analog)
        : lines(bench, chip, analog),
          pause(bench),
          waiter(lines.gates.bus, bench.time, pause.delay, nullptr),
          transport(lines.gates.bus, waiter),
          stc(transport, bench.time, pause.delay),
          setup(transport)
    {
    }

    BootLines lines;
    BeatingPause pause;
    radio::CtsWaiter waiter;
    radio::SiTransport transport;
    radio::StcWaiter stc;
    radio_test::FactorySetup setup;
};

/// A service whose waits beat, on a chip the test can hold back.
// uses-cert: stamp GOLD BBBA-8D16-72AC-CC99
struct ColdTune {
    radio_test::Bench bench;
    radio_test::ServiceChip chip{bench.chip};
    radio_test::ServiceSeams seams{radio_test::StoreSetup::Good,
                                   bench.time};
    BeatingWires wires{bench, chip, seams.analog};
    radio_test::ServiceImages images{seams,
                                     radio::SourcePriority::InternalFirst};
    radio::BootLoader loader{
        {wires.transport, wires.lines.gates.rstb, wires.pause.delay, bench.time,
         wires.setup},
        {images.synthetic.patch, images.synthetic.fm, images.synthetic.dab},
        seams.crystal};
    radio::RadioService service{{loader, wires.transport, wires.stc,
                                 images.chosen, wires.lines.gates.window,
                                 wires.pause.alive,
                                 {{seams.crystal, seams.store,
                                   wires.pause.delay,
                                   radio_test::kFallbackResolved},
                                  {seams.scans.box, bench.time,
                                   seams.scans.crystal}}}};
};

// uses-cert: stamp GOLD 362D-1266-61A1-04AF
TEST(BeatingDelay, WaitsThenBeats)
{
    FakeRadioTime time;
    GapAlive alive{time};
    radio::BeatingDelay delay{time, alive};
    delay.wait(core::Delay<core::ms>{radio_test::kPauseMs});
    EXPECT_EQ(time.nowMs(), radio_test::kPauseMs);
    EXPECT_EQ(alive.longestMs(), radio_test::kPauseMs);
}

// uses-cert: stamp GOLD 79F7-390F-F7E6-2BC5
TEST(BeatingDelay, AColdDabTuneNeverStaysSilentForHalfTheTimeout)
{
    ColdTune rig;
    rig.chip.replies().withholdStc();
    const auto status = rig.service.handle(radio::command::TuneDab{
        *radio::DabChannel::fromIndex(radio_test::kLastIndex),
        radio::TuneOrigin::Person});
    ASSERT_FALSE(status.outcome.has_value());
    EXPECT_EQ(status.outcome.error(), radio::RadioError::Timeout);
    EXPECT_GT(rig.bench.time.nowMs(), kSilenceBudgetMs);
    EXPECT_LT(rig.wires.pause.alive.longestMs(), kSilenceBudgetMs);
}

// uses-cert: stamp GOLD F7AA-D7CD-BAF9-D04D
TEST(BeatingDelay, ACrystalMeasureBeatsDuringItsWaits)
{
    ColdTune rig;
    rig.chip.replies().hearStation(radio_test::kFirstStationUnits,
                                   radio_test::kSteps);
    const auto status = rig.service.handle(radio::command::Calibration{
        radio::command::MeasureCrystal{
            *radio_test::fmAt(radio_test::kFirstStationKhz),
            std::nullopt, radio::ListeningPolicy::Keep}});
    ASSERT_TRUE(status.calibration && status.calibration->has_value());
    EXPECT_GT(rig.bench.time.nowMs(), kSilenceBudgetMs);
    EXPECT_LT(rig.wires.pause.alive.longestMs(), kSilenceBudgetMs);
}

}  // namespace
