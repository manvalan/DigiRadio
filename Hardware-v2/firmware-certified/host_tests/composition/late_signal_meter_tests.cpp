// uses-cert: stamp-file GOLD 6862-8674-DA1D-5711
/// @file
/// LateSignalMeter before and after the radio is attached.
#include <gtest/gtest.h>

#include <thread>

#include "composition/late_signal_meter.hpp"

namespace {

/// A meter that reads a locked DAB signal of a good score.
// uses-cert: stamp GOLD CC20-53BA-813B-2063
class FakeMeter final : public api::ISignalMeter {
public:
    [[nodiscard]] std::expected<api::SignalQualityView, api::PortFailure>
    // uses-cert: stamp GOLD C136-80F2-7830-2E15
    quality() const override
    {
        api::SignalQualityView view;
        view.band = api::TunerBand::Dab;
        view.lock = api::SignalLock::Locked;
        view.grade = api::SignalGrade::Good;
        return view;
    }
};

/// A meter whose analog section is off.
// uses-cert: stamp GOLD 7466-8254-44C7-1B48
class OffMeter final : public api::ISignalMeter {
public:
    [[nodiscard]] std::expected<api::SignalQualityView, api::PortFailure>
    // uses-cert: stamp GOLD 4375-0464-63EC-5F5A
    quality() const override
    {
        return std::unexpected(api::PortFailure::AnalogOff);
    }
};

}  // namespace

// uses-cert: stamp GOLD D59C-F333-A3F0-007F
TEST(LateSignalMeter, ReadingIsUnavailableBeforeTheRadioExists)
{
    const composition::LateSignalMeter signal;

    EXPECT_EQ(signal.quality().error(), api::PortFailure::Unavailable);
}

// uses-cert: stamp GOLD 9519-5DBE-CC35-DC8F
TEST(LateSignalMeter, ReadingComesFromTheAttachedMeter)
{
    const FakeMeter real;
    composition::LateSignalMeter signal;
    signal.attach(real);

    const auto reading = signal.quality();
    ASSERT_TRUE(reading.has_value());
    EXPECT_EQ(reading->band, api::TunerBand::Dab);
    EXPECT_EQ(reading->lock, api::SignalLock::Locked);
    EXPECT_EQ(reading->grade, api::SignalGrade::Good);
}

// uses-cert: stamp GOLD 85B7-6474-DC22-18EF
TEST(LateSignalMeter, RefusalOfTheMeterIsPassedOn)
{
    const OffMeter off;
    composition::LateSignalMeter signal;
    signal.attach(off);

    EXPECT_EQ(signal.quality().error(), api::PortFailure::AnalogOff);
}

// uses-cert: stamp GOLD C1DB-4EB0-DC7C-B81A
TEST(LateSignalMeter, ReadersAfterTheAttachSeeTheMeter)
{
    // The start attaches before the server serves the route: a reader that
    // starts after the attach sees the meter.
    const FakeMeter real;
    composition::LateSignalMeter signal;
    signal.attach(real);

    std::thread reader([&signal] {
        EXPECT_EQ(signal.quality()->lock, api::SignalLock::Locked);
    });
    reader.join();
}
