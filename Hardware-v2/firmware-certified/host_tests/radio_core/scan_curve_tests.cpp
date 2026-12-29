// uses-cert: stamp-file GOLD 52C6-2D7E-CF46-46C8
/// @file
/// Host tests of the curve of the DAB antenna on the chip of the rig.

#include <array>
#include <cstdlib>
#include <optional>

#include <gtest/gtest.h>

#include "curve_test_constants.hpp"
#include "fake_curve_air.hpp"
#include "fake_dab_band.hpp"
#include "radio/curve_math.hpp"
#include "radio/dab_channel_set.hpp"
#include "scan_service_rig.hpp"

namespace {

using radio::ScanState;

/// A rig that listens to the middle FM station, with the antenna on air.
// uses-cert: stamp GOLD 984F-EED6-84F6-F82F
struct Rig : radio_test::ScanServiceRig {
    // uses-cert: stamp GOLD 4F3B-986A-CB46-FF17
    Rig()
    {
        base.chip.replies().air().dab = &dab;
        base.chip.replies().air().curve = &antenna;
        antenna.rssi = peaks;
        band.air(radio_test::kLowStation);
        band.air(radio_test::kMidStation);
        static_cast<void>(give(radio::command::TuneFm{
            *radio::FmFrequency::make(
                core::Frequency<core::kHz>{radio_test::kMidStationKhz}),
            radio::TuneOrigin::Person}));
        atBoot = band.mutes().size();
    }

    /// The curve of 6D and 12A.
    // uses-cert: stamp GOLD 930D-5C4D-E222-F2D7
    static radio::ScanRequest curveRequest()
    {
        radio::ScanRequest request{.kind = radio::ScanKind::AntennaCurve,
                                   .band = radio::Band::Dab};
        request.targets.channels.add(
            *radio::DabChannel::fromIndex(radio_test::kChannel6D));
        request.targets.channels.add(
            *radio::DabChannel::fromIndex(radio_test::kChannel12A));
        return request;
    }

    /// The test curve: a peak on each channel, 1 dB less every 4 steps.
    // uses-cert: stamp GOLD EB1A-0780-816A-55AD
    static std::int16_t peaks(std::uint8_t channel, std::uint16_t capacitor)
    {
        const std::int32_t peak = channel == radio_test::kChannel6D
                                      ? radio_test::kPeakOn6D
                                      : radio_test::kPeakOn12A;
        const std::int32_t away = std::abs(capacitor - peak);
        return static_cast<std::int16_t>(
            radio_test::kCurvePeakQ8 - away * radio_test::kCurveSlopeQ8);
    }

    /// Every published point.
    // uses-cert: stamp GOLD 07F9-602E-20DF-730A
    [[nodiscard]] std::vector<radio::SpectrumPoint> points() const
    {
        std::array<std::optional<radio::SpectrumPoint>,
                   radio::kScanPointCapacity>
            out{};
        const std::size_t count =
            base.seams.scans.box.copyPoints(0, out);
        std::vector<radio::SpectrumPoint> found;
        for (std::size_t place = 0; place < count; ++place) {
            found.push_back(*out[place]);
        }
        return found;
    }

    radio_test::FakeDabBand dab;
    radio_test::FakeCurveAir antenna;
    std::size_t atBoot = 0;
};

/// The capacitor of the n-th tune of a channel.
// uses-cert: stamp GOLD 0C53-5F33-C32F-80C4
std::uint16_t capacitorOfStep(std::size_t step)
{
    return static_cast<std::uint16_t>(radio_test::kCurveFirstCap +
                                      step * radio_test::kCurveCapStride);
}

/// Three channels that never answer, then 6D.
// uses-cert: stamp GOLD 8937-4B67-9AC1-B337
radio::ScanRequest deafRequest()
{
    radio::ScanRequest request{.kind = radio::ScanKind::AntennaCurve,
                               .band = radio::Band::Dab};
    const std::array<std::size_t, radio_test::kDeafRequestChannels> channels{
        radio_test::kDeafChannelA, radio_test::kDeafChannelB,
        radio_test::kDeafChannelC, radio_test::kChannel6D};
    for (const std::size_t channel : channels) {
        request.targets.channels.add(*radio::DabChannel::fromIndex(channel));
    }
    return request;
}

}  // namespace

/// Each channel is tuned with every capacitor of the step, each point read
/// kCurveReads times.
// uses-cert: stamp GOLD C03B-5C60-516F-85B0
TEST(ScanCurve, TunesEveryCapacitorAndReadsEachPoint)
{
    Rig rig;
    ASSERT_TRUE(rig.start(Rig::curveRequest()));
    rig.runToEnd();
    const auto& tunes = rig.antenna.tunes;
    const std::size_t all = 2 * radio_test::kCurveStepsPerChannel;
    ASSERT_GE(tunes.size(), all);
    for (std::size_t step = 0; step < all; ++step) {
        const std::size_t onChannel =
            step % radio_test::kCurveStepsPerChannel;
        EXPECT_EQ(tunes[step].second, capacitorOfStep(onChannel));
    }
    EXPECT_EQ(tunes.front().first, radio_test::kChannel6D);
    EXPECT_EQ(tunes[all - 1].first, radio_test::kChannel12A);
    EXPECT_EQ(rig.antenna.readings, all * radio_test::kCurveReadsPerPoint);
}

/// Every point is published with its capacitor and its RSSI, and the
/// points give the line through the two peaks.
// uses-cert: stamp GOLD A898-F33C-E140-54F1
TEST(ScanCurve, PublishesThePointsOfALine)
{
    Rig rig;
    ASSERT_TRUE(rig.start(Rig::curveRequest()));
    rig.runToEnd();
    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.report().kind, radio::ScanKind::AntennaCurve);
    EXPECT_EQ(rig.report().progress.value(), radio::kScanWholePercent);
    const auto points = rig.points();
    ASSERT_EQ(points.size(), 2 * radio_test::kCurveStepsPerChannel);
    std::vector<radio::CurvePoint> curve;
    for (const radio::SpectrumPoint& point : points) {
        ASSERT_TRUE(point.curve.has_value());
        curve.push_back({*point.channel, point.curve->capacitor,
                         point.curve->rssi});
    }
    EXPECT_EQ(curve.front().rssi.q8,
              Rig::peaks(radio_test::kChannel6D, radio_test::kCurveFirstCap));
    const auto fit = radio::proposeLine(curve);
    ASSERT_TRUE(fit.has_value());
    EXPECT_EQ(fit->best.at(0).capacitor.chipValue(), radio_test::kPeakOn6D);
    EXPECT_EQ(fit->best.at(1).capacitor.chipValue(), radio_test::kPeakOn12A);
}

/// At the end the radio is silent no more and plays the station of before.
// uses-cert: stamp GOLD 50F0-7A31-F651-178E
TEST(ScanCurve, GivesBackTheStationAndTheSound)
{
    Rig rig;
    ASSERT_TRUE(rig.start(Rig::curveRequest()));
    rig.runToEnd();
    EXPECT_EQ(rig.base.service.health().chip.band, radio::Band::Fm);
    EXPECT_EQ(rig.band.tuned(), radio_test::kMidStation);
    EXPECT_TRUE(radio_test::silencedThenSounding(rig.band, rig.atBoot));
}

/// The band changes in the first turn only: however many turns the curve
/// takes, the plan of DAB goes to the chip once and the curve is muted
/// once (Verifica 3, PR 374, mutant S04).
// uses-cert: stamp GOLD 6391-8CC4-BDC9-42F7
TEST(ScanCurve, PreparesInItsFirstTurnOnly)
{
    Rig rig;
    const std::size_t plans = radio_test::plansSent(rig.base);
    ASSERT_TRUE(rig.start(Rig::curveRequest()));

    ASSERT_GT(rig.runToEnd(), 1U);

    EXPECT_EQ(radio_test::plansSent(rig.base), plans + 1);
    EXPECT_EQ(radio_test::mutingsSince(rig.band, rig.atBoot), 1U);
}

/// A cancel ends it and gives the station of before back.
// uses-cert: stamp GOLD 0C2B-E358-E44B-6B2F
TEST(ScanCurve, ACancelGivesTheStationBack)
{
    Rig rig;
    ASSERT_TRUE(rig.start(Rig::curveRequest()));
    static_cast<void>(rig.give(radio::command::AdvanceScan{}));
    static_cast<void>(rig.give(radio::command::CancelScan{}));
    EXPECT_EQ(rig.report().state, ScanState::Failed);
    EXPECT_EQ(rig.band.tuned(), radio_test::kMidStation);
    EXPECT_TRUE(radio_test::silencedThenSounding(rig.band, rig.atBoot));
}

/// A tune of a person stops it at once.
// uses-cert: stamp GOLD 70B1-F5A9-EF2E-79C6
TEST(ScanCurve, APersonsTuneStopsIt)
{
    Rig rig;
    ASSERT_TRUE(rig.start(Rig::curveRequest()));
    static_cast<void>(rig.give(radio::command::AdvanceScan{}));
    static_cast<void>(rig.give(radio::command::TuneFm{
        *radio::FmFrequency::make(
            core::Frequency<core::kHz>{radio_test::kLowStationKhz}),
        radio::TuneOrigin::Person}));
    EXPECT_EQ(rig.base.service.scanActivity(), radio::ScanActivity::Idle);
    EXPECT_EQ(rig.report().state, ScanState::Failed);
    EXPECT_EQ(rig.band.tuned(), radio_test::kLowStation);
}

/// A reading the chip refuses is tried again on the next turn: the point
/// is read and the curve stays whole (Architetto, 28/12 02:55).
// uses-cert: stamp GOLD 78DE-E2E9-373B-1C4A
TEST(ScanCurve, ARefusedPointIsTriedAgain)
{
    Rig rig;
    rig.antenna.refuse = {radio_test::kRefusedReading};
    ASSERT_TRUE(rig.start(Rig::curveRequest()));
    rig.runToEnd();
    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.report().tally.skipped, 0U);
    EXPECT_EQ(rig.report().completeness, radio::ScanCompleteness::Complete);
    EXPECT_EQ(rig.points().size(), 2 * radio_test::kCurveStepsPerChannel);
    const auto& tunes = rig.antenna.tunes;
    ASSERT_EQ(tunes.size(), 2 * radio_test::kCurveStepsPerChannel + 1);
    // The second point of 6D was refused: it is tuned twice.
    EXPECT_EQ(tunes[1], tunes[2]);
}

/// A point refused twice drops its channel, not the curve: the next
/// channel is measured whole and the job ends at its last point.
// uses-cert: stamp GOLD F3CE-85FE-167A-E37E
TEST(ScanCurve, APointRefusedTwiceDropsItsChannelOnly)
{
    Rig rig;
    rig.antenna.deaf = {static_cast<std::uint8_t>(radio_test::kChannel6D)};
    ASSERT_TRUE(rig.start(Rig::curveRequest()));
    rig.runToEnd();
    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.report().completeness, radio::ScanCompleteness::Complete);
    EXPECT_EQ(rig.report().progress.value(), radio::kScanWholePercent);
    const radio::DabChannelSet& dropped = rig.report().tally.dropped;
    ASSERT_EQ(dropped.count(), 1U);
    EXPECT_EQ(dropped.at(0)->index().value(), radio_test::kChannel6D);
    const auto points = rig.points();
    ASSERT_EQ(points.size(), radio_test::kCurveStepsPerChannel);
    EXPECT_EQ(points.front().channel->index().value(),
              radio_test::kChannel12A);
    EXPECT_EQ(rig.antenna.tunes.size(),
              2 + radio_test::kCurveStepsPerChannel);
}

/// The retry is one for each point, not for each channel: a point read
/// again gives the next refused point of the channel its retry too.
// uses-cert: stamp GOLD 7D06-878E-700D-7D0A
TEST(ScanCurve, EachRefusedPointHasItsOwnRetry)
{
    Rig rig;
    rig.antenna.refuse = {radio_test::kRefusedReading,
                          radio_test::kSecondRefusedReading};
    ASSERT_TRUE(rig.start(Rig::curveRequest()));
    rig.runToEnd();
    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.report().tally.dropped.count(), 0U);
    EXPECT_EQ(rig.points().size(), 2 * radio_test::kCurveStepsPerChannel);
    EXPECT_EQ(rig.antenna.tunes.size(),
              2 * radio_test::kCurveStepsPerChannel + 2);
}

/// Three channels dropped in a row end the curve: the fourth, which
/// answers, is never tuned.
// uses-cert: stamp GOLD 4EE9-173E-4561-F805
TEST(ScanCurve, ThreeChannelsDroppedInARowEndIt)
{
    Rig rig;
    rig.antenna.deaf = {static_cast<std::uint8_t>(radio_test::kDeafChannelA),
                        static_cast<std::uint8_t>(radio_test::kDeafChannelB),
                        static_cast<std::uint8_t>(radio_test::kDeafChannelC)};
    ASSERT_TRUE(rig.start(deafRequest()));
    rig.runToEnd();
    EXPECT_EQ(rig.report().state, ScanState::Failed);
    EXPECT_EQ(rig.report().tally.dropped.count(), radio_test::kDropsInARow);
    EXPECT_TRUE(rig.points().empty());
    EXPECT_EQ(rig.antenna.tunes.size(), 2 * radio_test::kDropsInARow);
}

/// A chip that stops answering ends the curve.
// uses-cert: stamp GOLD 4A31-C0CE-339B-BC40
TEST(ScanCurve, AChipOutOfReachEndsIt)
{
    Rig rig;
    ASSERT_TRUE(rig.start(Rig::curveRequest()));
    static_cast<void>(rig.give(radio::command::AdvanceScan{}));
    rig.base.chip.breakBus();
    rig.runToEnd();
    EXPECT_EQ(rig.base.service.scanActivity(), radio::ScanActivity::Idle);
    EXPECT_EQ(rig.report().state, ScanState::Failed);
    // The fault tells a failed chip from a cancel.
    EXPECT_TRUE(rig.report().tally.fault.has_value());
}

/// A cancel leaves no fault: the reader tells it from a failed chip.
// uses-cert: stamp GOLD 3CEC-521C-6A0A-5F83
TEST(ScanCurve, ACancelLeavesNoFault)
{
    Rig rig;
    ASSERT_TRUE(rig.start(Rig::curveRequest()));
    static_cast<void>(rig.give(radio::command::AdvanceScan{}));
    static_cast<void>(rig.give(radio::command::CancelScan{}));
    EXPECT_EQ(rig.report().state, ScanState::Failed);
    EXPECT_FALSE(rig.report().tally.fault.has_value());
}

/// The channels are found by their names, and only those of the plan.
// uses-cert: stamp GOLD 6127-5DB9-B7DF-78FB
TEST(DabChannelNamed, FindsTheChannelsOfThePlanOnly)
{
    const auto channel = radio::dabChannelNamed("12A");
    ASSERT_TRUE(channel.has_value());
    EXPECT_EQ(channel->name(), "12A");
    EXPECT_FALSE(radio::dabChannelNamed("12Z").has_value());
    EXPECT_FALSE(radio::dabChannelNamed("").has_value());
}

/// The analog side going off (update, standby, switch-off) drops the curve,
/// and nothing takes it up again when the side is back.
// uses-cert: stamp GOLD D8C2-D38D-63E8-05B9
TEST(ScanCurve, ThePowerGoingOffDropsItForGood)
{
    Rig rig;
    ASSERT_TRUE(rig.start(Rig::curveRequest()));
    static_cast<void>(rig.give(radio::command::AdvanceScan{}));
    rig.base.seams.analog.on = false;
    static_cast<void>(rig.give(radio::command::AdvanceScan{}));
    EXPECT_EQ(rig.base.service.scanActivity(), radio::ScanActivity::Idle);
    EXPECT_EQ(rig.report().state, ScanState::Failed);
    rig.base.seams.analog.on = true;
    rig.base.seams.analog.cycles = rig.base.seams.analog.cycles.next();
    const std::size_t before = rig.antenna.tunes.size();
    static_cast<void>(rig.give(radio::command::AdvanceScan{}));
    EXPECT_EQ(rig.base.service.scanActivity(), radio::ScanActivity::Idle);
    EXPECT_EQ(rig.antenna.tunes.size(), before);
}

/// A curve runs out of time as any job: partial.
// uses-cert: stamp GOLD A92C-1D19-A917-A0F4
TEST(ScanCurve, IsPartialWhenItsTimeEnds)
{
    Rig rig;
    auto request = Rig::curveRequest();
    request.budget = radio_test::kCurveShortBudget;
    ASSERT_TRUE(rig.start(request));
    rig.runToEnd();
    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.report().completeness, radio::ScanCompleteness::Incomplete);
}

/// FM has no curve.
// uses-cert: stamp GOLD C66B-F977-8C86-6D11
TEST(ScanCurve, IsRefusedOnFm)
{
    Rig rig;
    auto request = Rig::curveRequest();
    request.band = radio::Band::Fm;
    EXPECT_EQ(rig.start(request).error(), radio::RadioError::BadArgument);
}
