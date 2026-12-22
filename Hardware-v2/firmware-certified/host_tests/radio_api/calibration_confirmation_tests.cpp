// uses-cert: stamp-file GOLD 0C90-5965-7312-69D1
/// @file
/// Only the values of the last measure are stored: the port over a real radio
/// service and a fake record.

#include <gtest/gtest.h>

#include <optional>

#include "../radio_core/fake_antenna_store.hpp"
#include "calibration_adapter_values.hpp"
#include "calibration_rig.hpp"
#include "radio_api/calibration_control_adapter.hpp"

namespace {

using Failure = api::CalibrationFailure;
constexpr core::Delay<core::ms> kWithin = radio_api_test::kApplyWithin;

/// Carries out each command at once on the service.
// uses-cert: stamp GOLD 38B4-78E0-66D0-53C6
class ServiceQueue final : public radio_api::IRadioCommandQueue {
public:
    // uses-cert: stamp GOLD D035-DF65-8595-A481
    explicit ServiceQueue(radio::RadioService& service) : service_(service) {}

    [[nodiscard]] std::expected<radio::CommandStatus,
                                radio_api::QueueFailure>
    // uses-cert: stamp GOLD FB32-5808-A1A8-ECF6
    submit(const radio::RadioCommand& command,
           core::Instant<core::ms>) override
    {
        return service_.handle(command);
    }

private:
    radio::RadioService& service_;
};

/// A clock that stands still.
// uses-cert: stamp GOLD 2141-3DEE-0625-8D40
class StillClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD A214-20B3-BE37-9084
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{core::Delay<core::ms>{0}};
    }
};

/// The port over a radio that hears one station off.
// uses-cert: stamp GOLD F1DD-33BC-E853-F2DB
struct Rig {
    radio_test::CalibrationRig radio;
    ServiceQueue queue{radio.service};
    StillClock clock;
    radio_test::FakeAntennaStore antennas;
    radio_api::CalibrationControlAdapter adapter{queue, clock,
                                                 radio.seams.analog,
                                                 antennas};

    // uses-cert: stamp GOLD 43AF-2813-2CD3-19F0
    [[nodiscard]] std::expected<api::CrystalProposalView, Failure> measure()
    {
        return adapter.measureCrystal(
            {radio_test::station(radio_test::kFirstStationKhz).frequency(),
             std::nullopt, api::ListeningPolicy::Keep},
            radio_api_test::kMeasureWithin);
    }

    /// The change that confirms what a measure proposed.
    // uses-cert: stamp GOLD 729F-C121-97E5-133D
    [[nodiscard]] api::CrystalChange proposed()
    {
        return measure().value().proposed;
    }

    /// Why the change is refused; the record must stay untouched.
    // uses-cert: stamp GOLD FD50-49ED-3035-87F5
    [[nodiscard]] Failure refusal(const api::CrystalChange& change)
    {
        const auto applied = adapter.applyCrystal(change, kWithin);
        EXPECT_FALSE(applied.has_value());
        EXPECT_FALSE(radio.seams.store.saved.has_value());
        return applied.error();
    }
};

/// The change with another bias than the proposed one.
// uses-cert: stamp GOLD 6A9A-26D0-4268-72F1
api::CrystalChange otherBias(api::CrystalChange change)
{
    const auto next =
        static_cast<std::uint8_t>(change.bias.value().value() + 1);
    change.bias =
        api::CrystalBiasSetting::make(core::Id<api::CrystalBiasTag>{next})
            .value();
    return change;
}

/// The change with another crystal than the proposed one.
// uses-cert: stamp GOLD 972F-3F0B-7AE6-4176
api::CrystalChange otherCrystal(api::CrystalChange change)
{
    const core::Frequency<core::Hz> next{change.frequency.value().value() + 1};
    change.frequency = api::CrystalFrequencySetting::make(next).value();
    return change;
}

}  // namespace

// uses-cert: stamp GOLD 5699-B131-D546-A4D4
TEST(CalibrationConfirmation, RefusesWithoutAMeasure)
{
    Rig rig;
    const api::CrystalChange change{
        api::CrystalFrequencySetting::make(radio_api_test::kAccepted).value(),
        api::CrystalBiasSetting::make(core::Id<api::CrystalBiasTag>{0})
            .value(),
        api::CrystalTrimSetting::make(core::Id<api::CrystalTrimTag>{0})
            .value()};
    EXPECT_EQ(rig.refusal(change), Failure::NotMeasured);
}

// uses-cert: stamp GOLD A751-54BA-3C83-5533
TEST(CalibrationConfirmation, StoresTheProposedValuesOnce)
{
    Rig rig;
    const auto change = rig.proposed();
    ASSERT_TRUE(rig.adapter.applyCrystal(change, kWithin).has_value());
    ASSERT_TRUE(rig.radio.seams.store.saved.has_value());
    EXPECT_EQ(rig.radio.seams.store.saved->crystal.value(),
              change.frequency.value());
    const auto again = rig.adapter.applyCrystal(change, kWithin);
    ASSERT_FALSE(again.has_value());
    EXPECT_EQ(again.error(), Failure::NotMeasured);
}

// uses-cert: stamp GOLD CE73-7395-1F5F-54C7
TEST(CalibrationConfirmation, RefusesOtherValues)
{
    Rig rig;
    const auto change = otherBias(rig.proposed());
    EXPECT_EQ(rig.refusal(change), Failure::NotMeasured);
}

// uses-cert: stamp GOLD 8071-3C45-578D-5415
TEST(CalibrationConfirmation, RefusesAfterANewPowerOn)
{
    Rig rig;
    const auto change = rig.proposed();
    rig.radio.seams.analog.cycles = rig.radio.seams.analog.cycles.next();
    EXPECT_EQ(rig.refusal(change), Failure::NotMeasured);
}

// uses-cert: stamp GOLD F702-4AAA-4B00-748B
TEST(CalibrationConfirmation, TellsThatTheAnalogSideIsOff)
{
    Rig rig;
    const auto change = rig.proposed();
    rig.radio.seams.analog.on = false;
    EXPECT_EQ(rig.refusal(change), Failure::AnalogOff);
}

// uses-cert: stamp GOLD 622E-EAC8-7D48-8725
TEST(CalibrationConfirmation, ForgetsAfterAFailedMeasure)
{
    Rig rig;
    const auto change = rig.proposed();
    rig.radio.seams.analog.on = false;
    ASSERT_FALSE(rig.measure().has_value());
    rig.radio.seams.analog.on = true;
    EXPECT_EQ(rig.refusal(change), Failure::NotMeasured);
}

// uses-cert: stamp GOLD DF3C-6778-E737-EE9A
TEST(CalibrationConfirmation, RefusesAnotherCrystalFrequency)
{
    Rig rig;
    const auto change = otherCrystal(rig.proposed());
    EXPECT_EQ(rig.refusal(change), Failure::NotMeasured);
}
