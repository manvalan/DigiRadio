// uses-cert: stamp-file GOLD 844F-C415-E4FB-92A7
/// @file
/// Only the values of the last measure are stored: the port over a real radio
/// service and a fake record.

#include <gtest/gtest.h>

#include <optional>

#include "calibration_rig.hpp"
#include "radio_api/calibration_control_adapter.hpp"

namespace {

using Failure = api::CalibrationFailure;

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
// uses-cert: stamp GOLD E1DF-FB53-8B10-5AB0
struct Rig {
    radio_test::CalibrationRig radio;
    ServiceQueue queue{radio.service};
    StillClock clock;
    radio_api::CalibrationControlAdapter adapter{queue, clock,
                                                 radio.seams.analog};

    // uses-cert: stamp GOLD 088F-0BAA-6688-E52C
    [[nodiscard]] std::expected<api::CrystalProposalView, Failure> measure()
    {
        return adapter.measureCrystal(
            {radio_test::station(radio_test::kFirstStationKhz).frequency(),
             std::nullopt, api::InterruptChoice::Keep});
    }

    /// The change that confirms what a measure proposed.
    // uses-cert: stamp GOLD A56E-01CC-DD3F-B33A
    [[nodiscard]] api::CrystalChange proposed()
    {
        const auto view = measure().value().proposed;
        return {view.bias, view.crystal, view.trim};
    }

    /// Why the change is refused; the record must stay untouched.
    // uses-cert: stamp GOLD AC5A-133A-4772-72D6
    [[nodiscard]] Failure refusal(const api::CrystalChange& change)
    {
        const auto applied = adapter.applyCrystal(change);
        EXPECT_FALSE(applied.has_value());
        EXPECT_FALSE(radio.seams.store.saved.has_value());
        return applied.error();
    }
};

/// The change with another bias than the proposed one.
// uses-cert: stamp GOLD 6082-231F-9F1F-2E25
api::CrystalChange otherBias(api::CrystalChange change)
{
    const auto next = static_cast<std::uint8_t>(change.bias->value() + 1);
    change.bias = api::CrystalBiasSetting::make(next).value();
    return change;
}

/// The change with another crystal than the proposed one.
// uses-cert: stamp GOLD 7E41-C990-9D1C-66CB
api::CrystalChange otherCrystal(api::CrystalChange change)
{
    change.crystal = core::Frequency<core::Hz>{change.crystal->value() + 1};
    return change;
}

}  // namespace

// uses-cert: stamp GOLD 542C-3042-E51F-D058
TEST(CalibrationConfirmation, RefusesWithoutAMeasure)
{
    Rig rig;
    const api::CrystalChange change{std::nullopt, std::nullopt, std::nullopt};
    EXPECT_EQ(rig.refusal(change), Failure::NotMeasured);
}

// uses-cert: stamp GOLD 9964-4ED9-3F39-02DF
TEST(CalibrationConfirmation, StoresTheProposedValuesOnce)
{
    Rig rig;
    const auto change = rig.proposed();
    ASSERT_TRUE(rig.adapter.applyCrystal(change).has_value());
    ASSERT_TRUE(rig.radio.seams.store.saved.has_value());
    EXPECT_EQ(rig.radio.seams.store.saved->crystal.value(), change.crystal);
    const auto again = rig.adapter.applyCrystal(change);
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
