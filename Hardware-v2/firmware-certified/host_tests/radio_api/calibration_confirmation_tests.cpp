// uses-cert: stamp-file GOLD 738C-2BF8-E19C-C9E0
/// @file
/// Only the values of the last measure are stored: the port over a real radio
/// service and a fake record.

#include <gtest/gtest.h>

#include <optional>

#include "../radio_core/fake_antenna_store.hpp"
#include "calibration_adapter_values.hpp"
#include "calibration_rig.hpp"
#include "fake_crystal_job_proposal.hpp"
#include "radio/scan_box.hpp"
#include "radio_api/calibration_control_adapter.hpp"

namespace {

using Failure = api::CalibrationFailure;
constexpr core::Delay<core::ms> kWithin = radio_api_test::kApplyWithin;

/// Carries out each command at once on the service.
// uses-cert: stamp GOLD 5178-AFCA-D6E2-8E1F
class ServiceQueue final : public radio_api::IRadioCommandQueue {
public:
    // uses-cert: stamp GOLD 1298-BC74-5C96-5965
    explicit ServiceQueue(radio::RadioService& service) : service_(service) {}

    [[nodiscard]] std::expected<radio::CommandStatus,
                                radio_api::QueueFailure>
    // uses-cert: stamp GOLD 3AC8-073E-22CB-CE97
    submit(const radio::RadioCommand& command,
           core::Instant<core::ms>) override
    {
        return service_.handle(command);
    }

private:
    radio::RadioService& service_;
};

/// A clock that stands still.
// uses-cert: stamp GOLD 15AB-85C9-D487-2A19
class StillClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD A04C-D2E7-F6F7-0649
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{core::Delay<core::ms>{0}};
    }
};

/// The port over a radio that hears one station off.
// uses-cert: stamp GOLD 29A0-9CB3-6F62-0F0F
struct Rig {
    radio_test::CalibrationRig radio;
    ServiceQueue queue{radio.service};
    StillClock clock;
    radio_test::FakeAntennaStore antennas;
    radio_api_test::FakeCrystalJobProposal job;
    radio::ScanBox scans{clock};
    radio_api::CalibrationControlAdapter adapter{
        {queue, clock, radio.seams.analog, antennas, job, scans}};

    // uses-cert: stamp GOLD F740-50F4-0C24-59C7
    [[nodiscard]] std::expected<api::CrystalProposalView, Failure> measure()
    {
        return adapter.measureCrystal(
            {radio_test::station(radio_test::kFirstStationKhz).frequency(),
             std::nullopt, api::ListeningPolicy::Keep},
            radio_api_test::kMeasureWithin);
    }

    /// The change that confirms what a measure proposed.
    // uses-cert: stamp GOLD AF57-C93D-846F-7C57
    [[nodiscard]] api::CrystalChange proposed()
    {
        return measure().value().proposed;
    }

    /// Why the change is refused; the record must stay untouched.
    // uses-cert: stamp GOLD 8F97-6185-EDB7-B95E
    [[nodiscard]] Failure refusal(const api::CrystalChange& change)
    {
        const auto applied = adapter.applyCrystal(change, kWithin);
        EXPECT_FALSE(applied.has_value());
        EXPECT_FALSE(radio.seams.store.saved.has_value());
        return applied.error();
    }
};

/// The change with another bias than the proposed one.
// uses-cert: stamp GOLD 1D3C-D805-3084-0A4F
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
// uses-cert: stamp GOLD 7A82-2F96-591B-F729
api::CrystalChange otherCrystal(api::CrystalChange change)
{
    const core::Frequency<core::Hz> next{change.frequency.value().value() + 1};
    change.frequency = api::CrystalFrequencySetting::make(next).value();
    return change;
}

}  // namespace

// uses-cert: stamp GOLD 5D4B-61BB-1466-6104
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

// uses-cert: stamp GOLD 3636-1789-7A2A-CBB9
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

// uses-cert: stamp GOLD 7425-F93E-6628-54A2
TEST(CalibrationConfirmation, RefusesOtherValues)
{
    Rig rig;
    const auto change = otherBias(rig.proposed());
    EXPECT_EQ(rig.refusal(change), Failure::NotMeasured);
}

// uses-cert: stamp GOLD D6CF-2045-8085-0643
TEST(CalibrationConfirmation, RefusesAfterANewPowerOn)
{
    Rig rig;
    const auto change = rig.proposed();
    rig.radio.seams.analog.cycles = rig.radio.seams.analog.cycles.next();
    EXPECT_EQ(rig.refusal(change), Failure::NotMeasured);
}

// uses-cert: stamp GOLD 261E-DE51-4AF1-888D
TEST(CalibrationConfirmation, TellsThatTheAnalogSideIsOff)
{
    Rig rig;
    const auto change = rig.proposed();
    rig.radio.seams.analog.on = false;
    EXPECT_EQ(rig.refusal(change), Failure::AnalogOff);
}

// uses-cert: stamp GOLD 59D3-D462-8497-8ACE
TEST(CalibrationConfirmation, ForgetsAfterAFailedMeasure)
{
    Rig rig;
    const auto change = rig.proposed();
    rig.radio.seams.analog.on = false;
    ASSERT_FALSE(rig.measure().has_value());
    rig.radio.seams.analog.on = true;
    EXPECT_EQ(rig.refusal(change), Failure::NotMeasured);
}

// uses-cert: stamp GOLD 0E7D-0566-6EAD-A414
TEST(CalibrationConfirmation, RefusesAnotherCrystalFrequency)
{
    Rig rig;
    const auto change = otherCrystal(rig.proposed());
    EXPECT_EQ(rig.refusal(change), Failure::NotMeasured);
}
