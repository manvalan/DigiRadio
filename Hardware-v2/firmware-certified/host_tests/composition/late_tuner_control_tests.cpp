// uses-cert: stamp-file GOLD EFD9-7490-F3AB-5FEB
/// @file
/// LateTunerControl before and after the radio is attached.
#include <gtest/gtest.h>

#include "composition/late_tuner_control.hpp"

namespace {

/// The state of a tuner that has started.
// uses-cert: stamp GOLD 1066-5C25-A557-4A32
api::TunerStatusView bootedView()
{
    api::TunerStatusView view;
    view.booted = true;
    return view;
}

/// Tuner that answers booted and counts the calls.
// uses-cert: stamp GOLD 4E0C-7A76-E03F-6855
class FakeTuner final : public api::ITunerControl {
public:
    /// Calls received.
    mutable int calls = 0;

    [[nodiscard]] std::expected<api::TunerStatusView, api::PortFailure>
    // uses-cert: stamp GOLD 080D-A950-8C71-FFEE
    status() const override
    {
        return bootedView();
    }

    // uses-cert: stamp GOLD C36E-AED3-1B2F-951B
    [[nodiscard]] std::expected<api::TunerStatusView, api::PortFailure> tune(
        const api::TuneRequest& /*request*/) override
    {
        return bootedView();
    }

    // uses-cert: stamp GOLD 6B04-912A-DFA6-910D
    [[nodiscard]] std::expected<void, api::PortFailure> play(
        const api::PlayRequest& /*request*/) override
    {
        return {};
    }

    [[nodiscard]] std::expected<core::Frequency<core::kHz>, api::PortFailure>
    // uses-cert: stamp GOLD A3D5-FA03-9917-1C67
    seek(api::SeekDirection /*direction*/,
         core::Delay<core::ms> /*deadline*/) override
    {
        return core::Frequency<core::kHz>{1};
    }

    [[nodiscard]] std::expected<std::vector<api::DabServiceView>,
                                api::PortFailure>
    // uses-cert: stamp GOLD D072-BB2E-07BB-D536
    services() const override
    {
        return std::vector<api::DabServiceView>{api::DabServiceView{}};
    }
};

constexpr core::Delay<core::ms> kDeadline{1};

}  // namespace

// uses-cert: stamp GOLD A8D3-68C2-2268-E263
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

// uses-cert: stamp GOLD F5BD-5D81-D358-D213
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
