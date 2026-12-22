// uses-cert: stamp-file GOLD 9B85-6BB4-2A4D-25FF
/// @file
/// Host tests of the beating pause: the longest silence of a cold tune.

#include <algorithm>

#include <gtest/gtest.h>

#include "crystal_values.hpp"
#include "beating_delay_test_constants.hpp"
#include "calibration_test_constants.hpp"
#include "boot/boot_constants.hpp"
#include "radio/beating_delay.hpp"
#include "radio/post_boot_configurator.hpp"
#include "service_rig.hpp"

namespace {

using radio_test::FakeRadioTime;

/// Watchdog that keeps the longest silence.
// uses-cert: stamp GOLD 6890-A365-DD03-77F2
class GapAlive final : public radio::IAlive {
public:
    // uses-cert: stamp GOLD 3C84-C4C9-128E-DAEA
    explicit GapAlive(const radio::IClockMs& clock) noexcept : clock_(clock)
    {
    }

    // uses-cert: stamp GOLD EEA3-6C58-7CE5-4696
    void beat() override
    {
        longest_ = std::max(longest_, clock_.nowMs() - last_);
        last_ = clock_.nowMs();
    }

    // uses-cert: stamp GOLD 44F2-C218-A148-A261
    [[nodiscard]] std::uint64_t longestMs() const noexcept
    {
        return longest_;
    }

private:
    const radio::IClockMs& clock_;
    std::uint64_t last_ = 0;
    std::uint64_t longest_ = 0;
};

/// RSTB and the chip behind the analog gates.
// uses-cert: stamp GOLD 792F-F03F-FC7A-1730
struct BootLines {
    // uses-cert: stamp GOLD AA17-4CC2-9153-47E7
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
// uses-cert: stamp GOLD D6F3-3B8C-8433-9F7A
struct BeatingPause {
    // uses-cert: stamp GOLD BF1A-8D69-C9C4-4F36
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
// uses-cert: stamp GOLD 4792-B8DE-1B44-B71D
struct BeatingWires {
    // uses-cert: stamp GOLD 955E-B18D-B460-6F10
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
    radio::PostBootConfigurator setup;
};

/// A service whose waits beat, on a chip the test can hold back.
// uses-cert: stamp GOLD 3E90-1900-B824-3D00
struct ColdTune {
    radio_test::Bench bench;
    radio_test::ServiceChip chip{bench.chip};
    radio_test::ServiceSeams seams{radio_test::StoreSetup::Good};
    BeatingWires wires{bench, chip, seams.analog};
    radio_test::Images images;
    radio::BootLoader loader{
        {wires.transport, wires.lines.gates.rstb, wires.pause.delay, bench.time,
         wires.setup},
        {images.patch, images.fm, images.dab},
        seams.crystal};
    radio::RadioService service{{loader, wires.transport, wires.stc,
                                 seams.flash, wires.lines.gates.window,
                                 wires.pause.alive,
                                 {seams.crystal, seams.store,
                                  wires.pause.delay}}};
};

// uses-cert: stamp GOLD 259C-ACDB-17E7-E8CA
TEST(BeatingDelay, WaitsThenBeats)
{
    FakeRadioTime time;
    GapAlive alive{time};
    radio::BeatingDelay delay{time, alive};
    delay.waitMs(radio_test::kPauseMs);
    EXPECT_EQ(time.nowMs(), radio_test::kPauseMs);
    EXPECT_EQ(alive.longestMs(), radio_test::kPauseMs);
}

// uses-cert: stamp GOLD 00D7-F2AB-8A87-4B93
TEST(BeatingDelay, AColdDabTuneNeverStaysSilentForTheTimeout)
{
    ColdTune rig;
    rig.chip.replies().withholdStc();
    const auto status = rig.service.handle(radio::command::TuneDab{
        *radio::DabChannel::fromIndex(radio_test::kLastIndex)});
    ASSERT_FALSE(status.outcome.has_value());
    EXPECT_EQ(status.outcome.error(), radio::RadioError::Timeout);
    const auto timeoutMs =
        static_cast<std::uint64_t>(boot::kHeartbeatTimeout.value());
    EXPECT_GT(rig.bench.time.nowMs(), timeoutMs);
    EXPECT_LT(rig.wires.pause.alive.longestMs(), timeoutMs);
}

// uses-cert: stamp GOLD 5EA2-C70A-66BD-00B4
TEST(BeatingDelay, ACrystalMeasureBeatsDuringItsWaits)
{
    ColdTune rig;
    rig.chip.replies().hearStation(radio_test::kFirstStationUnits,
                                   radio_test::kSteps);
    const auto status = rig.service.handle(radio::command::Calibration{
        radio::command::MeasureCrystal{
            *radio::FmFrequency::fromKHz(radio_test::kFirstStationKhz),
            std::nullopt, radio::ListeningPolicy::Keep}});
    ASSERT_TRUE(status.calibration && status.calibration->has_value());
    const auto timeoutMs =
        static_cast<std::uint64_t>(boot::kHeartbeatTimeout.value());
    EXPECT_GT(rig.bench.time.nowMs(), timeoutMs);
    EXPECT_LT(rig.wires.pause.alive.longestMs(), timeoutMs);
}

}  // namespace
