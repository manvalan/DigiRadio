// uses-cert: stamp-file GOLD 5867-7B35-2C33-287E
/// @file
/// Host tests of the one rule of which source can be listened to.

#include <array>

#include <gtest/gtest.h>

#include "svc/source_selectability.hpp"

namespace {

using svc::AudioSource;
using svc::BluetoothRole;
using svc::Selectability;

constexpr std::array kOthers{AudioSource::Fm, AudioSource::Dab,
                             AudioSource::Esp32, AudioSource::Beep};

}  // namespace

// uses-cert: stamp GOLD 299F-B5CD-1783-3286
TEST(RoleSelectability, ASendingModuleForbidsBluetooth)
{
    const svc::RoleSelectability rule{BluetoothRole::A2dpSource};
    EXPECT_EQ(rule.of(AudioSource::Bluetooth), Selectability::RoleForbids);
}

// uses-cert: stamp GOLD E2F9-944C-65E3-4DAF
TEST(RoleSelectability, AReceivingModuleAllowsBluetooth)
{
    const svc::RoleSelectability rule{BluetoothRole::Sink};
    EXPECT_EQ(rule.of(AudioSource::Bluetooth), Selectability::Selectable);
}

// uses-cert: stamp GOLD 04DC-1BD0-0900-2C63
TEST(RoleSelectability, TheRoleTouchesNoOtherSource)
{
    const svc::RoleSelectability rule{BluetoothRole::A2dpSource};
    for (const AudioSource source : kOthers) {
        EXPECT_EQ(rule.of(source), Selectability::Selectable);
    }
}

// uses-cert: stamp GOLD 85CF-9B8B-ED40-7DF4
TEST(RoleSelectability, TheProductRuleIsTheOneOfItsRole)
{
    EXPECT_EQ(svc::kRoleSelectability.of(AudioSource::Bluetooth),
              Selectability::RoleForbids);
}
