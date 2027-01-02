// uses-cert: stamp-file GOLD 212B-2867-906A-F99E
/// @file
/// Host tests of the modes of the trial BLE switch and of the switch: it
/// starts Normal, and Off lasts 30 minutes, not one millisecond less.

#include <gtest/gtest.h>

#include "../instant_at.hpp"
#include "ble_maint/ble_trial_constants.hpp"
#include "ble_maint/ble_trial_mode.hpp"
#include "ble_maint/ble_trial_switch.hpp"
#include "ble_trial_test_constants.hpp"

namespace {

using ble_maint::BleTrialMode;
using ble_maint::BleTrialSwitch;
using ble_maint::parseBleTrialMode;
using ble_maint_test::kApprovedOffLimit;
using ble_maint_test::kSetAt;
using test_time::at;

/// One millisecond.
constexpr core::Delay<core::ms> kOneMs{1};

}  // namespace

// uses-cert: stamp GOLD 79A4-1286-1A87-1DBC
TEST(BleTrialMode, TheThreeNamesAreParsed)
{
    EXPECT_EQ(parseBleTrialMode("normal"), BleTrialMode::Normal);
    EXPECT_EQ(parseBleTrialMode("off"), BleTrialMode::Off);
    EXPECT_EQ(parseBleTrialMode("on"), BleTrialMode::On);
}

// uses-cert: stamp GOLD 7650-96D9-192F-DCDA
TEST(BleTrialMode, AnyOtherTextIsRefused)
{
    EXPECT_FALSE(parseBleTrialMode("").has_value());
    EXPECT_FALSE(parseBleTrialMode("OFF").has_value());
    EXPECT_FALSE(parseBleTrialMode("on ").has_value());
    EXPECT_FALSE(parseBleTrialMode("of").has_value());
}

// uses-cert: stamp GOLD C5DE-29DD-4493-2116
TEST(BleTrialMode, EachModeHasItsName)
{
    EXPECT_EQ(ble_maint::bleTrialModeName(BleTrialMode::Normal), "normal");
    EXPECT_EQ(ble_maint::bleTrialModeName(BleTrialMode::Off), "off");
    EXPECT_EQ(ble_maint::bleTrialModeName(BleTrialMode::On), "on");
}

// uses-cert: stamp GOLD DCEF-F9F1-1E40-CC30
TEST(BleTrialSwitch, TheLimitOfOffIsTheApprovedOne)
{
    EXPECT_EQ(ble_maint::kBleTrialOffLimit, kApprovedOffLimit);
}

// uses-cert: stamp GOLD CC59-8265-9002-6A19
TEST(BleTrialSwitch, ItStartsNormal)
{
    const BleTrialSwitch trial;

    EXPECT_EQ(trial.mode(at(kSetAt)), BleTrialMode::Normal);
}

// uses-cert: stamp GOLD 8DDE-141E-023F-3DEB
TEST(BleTrialSwitch, OffHoldsUntilJustBeforeTheLimit)
{
    BleTrialSwitch trial;
    trial.set(BleTrialMode::Off, at(kSetAt));

    EXPECT_EQ(trial.mode(at(kSetAt)), BleTrialMode::Off);
    EXPECT_EQ(trial.mode(at(kSetAt + kApprovedOffLimit - kOneMs)),
              BleTrialMode::Off);
}

// uses-cert: stamp GOLD 7CB3-80ED-2547-D451
TEST(BleTrialSwitch, OffIsNormalAgainAtTheLimit)
{
    BleTrialSwitch trial;
    trial.set(BleTrialMode::Off, at(kSetAt));

    EXPECT_EQ(trial.mode(at(kSetAt + kApprovedOffLimit)),
              BleTrialMode::Normal);
    EXPECT_EQ(trial.mode(at(kSetAt + kApprovedOffLimit + kApprovedOffLimit)),
              BleTrialMode::Normal);
}

// uses-cert: stamp GOLD CF69-B0D8-74B2-9454
TEST(BleTrialSwitch, OffSetAgainCountsFromTheNewSetting)
{
    BleTrialSwitch trial;
    trial.set(BleTrialMode::Off, at(kSetAt));
    trial.set(BleTrialMode::Off, at(kSetAt + kApprovedOffLimit - kOneMs));

    EXPECT_EQ(trial.mode(at(kSetAt + kApprovedOffLimit)), BleTrialMode::Off);
}

// uses-cert: stamp GOLD EF41-2B8B-FAFE-0841
TEST(BleTrialSwitch, OnNeverEndsByItself)
{
    BleTrialSwitch trial;
    trial.set(BleTrialMode::On, at(kSetAt));

    EXPECT_EQ(trial.mode(at(kSetAt + kApprovedOffLimit + kApprovedOffLimit)),
              BleTrialMode::On);
}

// uses-cert: stamp GOLD 08E1-75A9-1815-54F3
TEST(BleTrialSwitch, NormalIsSetBack)
{
    BleTrialSwitch trial;
    trial.set(BleTrialMode::On, at(kSetAt));
    trial.set(BleTrialMode::Normal, at(kSetAt));

    EXPECT_EQ(trial.mode(at(kSetAt)), BleTrialMode::Normal);
}
