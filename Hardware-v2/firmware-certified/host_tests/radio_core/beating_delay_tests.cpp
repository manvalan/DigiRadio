// uses-cert: stamp-file GOLD 32DC-D160-B68B-8971
/// @file
/// Host tests of the beating pause: the longest silence of a cold tune.

#include <algorithm>

#include <gtest/gtest.h>

#include "beating_delay_test_constants.hpp"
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

/// RSTB and what runs after BOOT.
// uses-cert: stamp GOLD BEC0-C83E-6C3D-214C
struct BootLines {
    // uses-cert: stamp GOLD 6D33-962E-7BCC-2D25
    BootLines(radio_test::Bench& bench,
              radio::SiTransport& transport) noexcept
        : pin(bench.journal), setup(transport)
    {
    }

    radio_test::JournalPin pin;
    radio::PostBootConfigurator setup;
};

/// The lines and the transport, with every wait beating.
// uses-cert: stamp GOLD FA9C-2B59-499D-DF26
struct BeatingWires {
    // uses-cert: stamp GOLD DC71-A972-51BB-9170
    BeatingWires(radio_test::Bench& bench,
                 radio_test::ServiceChip& chip) noexcept
        : alive(bench.time),
          journalDelay(bench.time, bench.journal),
          delay(journalDelay, alive),
          waiter(chip, bench.time, delay, nullptr),
          transport(chip, waiter),
          stc(transport, bench.time, delay),
          lines(bench, transport)
    {
    }

    GapAlive alive;
    radio_test::JournalDelay journalDelay;
    radio::BeatingDelay delay;
    radio::CtsWaiter waiter;
    radio::SiTransport transport;
    radio::StcWaiter stc;
    BootLines lines;
};

/// A service whose waits beat, on a chip the test can hold back.
// uses-cert: stamp GOLD 1A9B-31B5-DDE4-0762
struct ColdTune {
    radio_test::Bench bench;
    radio_test::ServiceChip chip{bench.chip};
    radio_test::ServiceSeams seams{radio_test::StoreSetup::Good};
    BeatingWires wires{bench, chip};
    radio_test::Images images;
    radio::BootLoader loader{
        {wires.transport, wires.lines.pin, wires.delay, bench.time,
         wires.lines.setup},
        {images.patch, images.fm, images.dab},
        {radio_test::kBootIbias, radio_test::kBootXtalHz,
         radio_test::kBootCtun}};
    radio::RadioService service{{loader, wires.transport, wires.stc,
                                 seams.flash, seams.analog, wires.alive}};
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

// uses-cert: stamp GOLD 476E-2B2D-3773-7AEB
TEST(BeatingDelay, AColdDabTuneNeverStaysSilentForTheTimeout)
{
    ColdTune rig;
    rig.chip.withholdStc();
    const auto status = rig.service.handle(radio::command::TuneDab{
        *radio::DabChannel::fromIndex(radio_test::kLastIndex)});
    ASSERT_FALSE(status.outcome.has_value());
    EXPECT_EQ(status.outcome.error(), radio::RadioError::Timeout);
    EXPECT_GT(rig.bench.time.nowMs(), boot::kHeartbeatTimeoutMs);
    EXPECT_LT(rig.wires.alive.longestMs(), boot::kHeartbeatTimeoutMs);
}

}  // namespace
