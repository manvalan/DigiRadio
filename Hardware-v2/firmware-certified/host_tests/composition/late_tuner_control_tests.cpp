// uses-cert: stamp-file GOLD DCBF-6357-D600-C833
/// @file
/// LateTunerControl before and after the radio is attached.
#include <gtest/gtest.h>

#include "composition/late_tuner_control.hpp"

namespace {

/// The state of a tuner that has started.
// uses-cert: stamp GOLD 8FEB-F578-CC93-C18F
api::TunerStatusView bootedView()
{
    api::TunerStatusView view;
    view.booted = true;
    return view;
}

/// Tuner that answers booted and counts the calls.
// uses-cert: stamp GOLD CD1F-AE7C-2474-ED65
class FakeTuner final : public api::ITunerControl {
public:
    /// Calls received.
    mutable int calls = 0;

    [[nodiscard]] std::expected<api::TunerStatusView, api::PortFailure>
    // uses-cert: stamp GOLD 5BC8-3939-6CF1-6AB8
    status() const override
    {
        return bootedView();
    }

    // uses-cert: stamp GOLD EFBC-4F94-8387-D40E
    [[nodiscard]] std::expected<api::TunerStatusView, api::PortFailure> tune(
        const api::TuneRequest& /*request*/) override
    {
        return bootedView();
    }

    // uses-cert: stamp GOLD 80EC-B1A5-BA7C-49A8
    [[nodiscard]] std::expected<void, api::PortFailure> play(
        const api::PlayRequest& /*request*/) override
    {
        return {};
    }

    [[nodiscard]] std::expected<core::Frequency<core::kHz>, api::PortFailure>
    // uses-cert: stamp GOLD A785-C45A-0C12-6E12
    seek(api::SeekDirection /*direction*/,
         core::Delay<core::ms> /*deadline*/) override
    {
        return core::Frequency<core::kHz>{1};
    }

    [[nodiscard]] std::expected<std::vector<api::DabServiceView>,
                                api::PortFailure>
    // uses-cert: stamp GOLD 292D-1C4A-3171-4D93
    services() const override
    {
        return std::vector<api::DabServiceView>{api::DabServiceView{}};
    }
};

constexpr core::Delay<core::ms> kDeadline{1};

}  // namespace

// uses-cert: stamp GOLD 9179-6449-82E6-EC91
TEST(LateTunerControl, EveryCallIsUnavailableBeforeTheRadioExists)
{
    composition::LateTunerControl tuner;
    const auto unavailable = api::PortFailure::Unavailable;

    EXPECT_EQ(tuner.status().error(), unavailable);
    EXPECT_EQ(tuner.tune({}).error(), unavailable);
    EXPECT_EQ(tuner.play({}).error(), unavailable);
    EXPECT_EQ(tuner.seek(api::SeekDirection::Up, kDeadline).error(),
              unavailable);
    EXPECT_EQ(tuner.services().error(), unavailable);
}

// uses-cert: stamp GOLD 253D-0351-80B6-09DC
TEST(LateTunerControl, EveryCallGoesToTheAttachedTuner)
{
    FakeTuner real;
    composition::LateTunerControl tuner;
    tuner.attach(real);

    EXPECT_TRUE(tuner.status()->booted);
    EXPECT_TRUE(tuner.tune({})->booted);
    EXPECT_TRUE(tuner.play({}).has_value());
    EXPECT_EQ(tuner.seek(api::SeekDirection::Down, kDeadline)->value(), 1);
    EXPECT_EQ(tuner.services()->size(), 1U);
}
