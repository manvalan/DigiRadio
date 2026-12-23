// uses-cert: stamp-file GOLD C1CE-2E04-0A76-6EB2
/// @file
/// Host test of the lock of the analog control: a boot preset already past
/// its check never powers the domain after a person switched it off.

#include <cstdint>
#include <future>
#include <thread>

#include <pthread.h>

#include <gtest/gtest.h>

#include "command_key_for_tests.hpp"
#include "fake_analog_preference.hpp"
#include "gate_rig.hpp"
#include "person_command.hpp"
#include "power/analog_control.hpp"
#include "power_chapter_test_constants.hpp"

namespace {

using platform_test::FakeGpioPin;
using power_test::kSafetyTimeout;
using power_test::kStart;

/// Stops one task just before it locks a mutex that lies inside an object,
/// until another task lets it go on.
// uses-cert: stamp GOLD 4AC6-BF80-2FF2-D2C5
class Doorstep {
public:
    /// Watches the mutexes held in the bytes of this object.
    template <typename Object>
    // uses-cert: stamp GOLD 2C14-A6B5-3527-6B42
    explicit Doorstep(const Object& object) noexcept
        : first_{addressOf(&object)}, end_{addressOf(&object + 1)}
    {
    }

    /// True when the mutex is one of the watched object.
    // uses-cert: stamp GOLD CDDC-86DD-B0DC-B52D
    [[nodiscard]] bool guards(const pthread_mutex_t* mutex) const noexcept
    {
        return addressOf(mutex) >= first_ && addressOf(mutex) < end_;
    }

    /// Run by the stopped task: says it arrived, then waits.
    // uses-cert: stamp GOLD DBFA-0AFB-CD9D-27C9
    void pause()
    {
        reached_.set_value();
        released_.get_future().wait();
    }

    /// True once the task arrived; false after the safety timeout.
    // uses-cert: stamp GOLD 138A-6BA6-96EE-7989
    [[nodiscard]] bool waitArrival()
    {
        return reached_.get_future().wait_for(kSafetyTimeout) ==
               std::future_status::ready;
    }

    /// Lets the stopped task take the mutex.
    // uses-cert: stamp GOLD 3A61-67A4-938D-9F27
    void release() { released_.set_value(); }

private:
    /// The address as a number, so that any two can be ordered.
    // uses-cert: stamp GOLD D779-5777-C144-1FE1
    [[nodiscard]] static std::uintptr_t addressOf(const void* place) noexcept
    {
        return reinterpret_cast<std::uintptr_t>(place);
    }

    std::uintptr_t first_;
    std::uintptr_t end_;
    std::promise<void> reached_;
    std::promise<void> released_;
};

/// A new slot of thread-specific data.
// uses-cert: stamp GOLD 8D09-BCB2-CEFE-56ED
pthread_key_t makeSlot() noexcept
{
    pthread_key_t slot{};
    EXPECT_EQ(pthread_key_create(&slot, nullptr), 0);
    return slot;
}

/// Where a task keeps the doorstep it has to stop at; empty for every other
/// task. The linker hands the wrapper below the mutex alone, so the task
/// itself carries it.
const pthread_key_t kDoorstepSlot = makeSlot();

/// A control over the fake power domain, after a good start-up.
// uses-cert: stamp GOLD 6B4E-F8C0-14AD-5714
struct LockRig {
    platform_test::FakePowerDomain domain;
    power_test::FakeAnalogPreference preference;
    power::BootPresetLatch preset;
    power::BatteryLatch battery;
    power::AnalogControl control{
        domain.gate,
        power::ChargeSafety::fromBoot(power::StartupReport{}),
        {preference, preset, battery}};
};

/// The token of the preference applied after the boot.
// uses-cert: stamp GOLD F9CF-10A2-B0E0-F87B
platform::ExplicitCommand presetCommand()
{
    return platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(),
        platform::CommandSource::UserPreset);
}

/// A boot preset on its own task, stopped after its check of the latch and
/// before the gate takes its lock.
// uses-cert: stamp GOLD D685-F858-38E8-DC8D
struct HeldPreset {
    // uses-cert: stamp GOLD C1AA-DA56-83FD-B1C9
    explicit HeldPreset(LockRig& rig)
        : step{rig.domain.gate}, task{[this, &rig] {
              EXPECT_EQ(pthread_setspecific(kDoorstepSlot, &step), 0);
              EXPECT_TRUE(rig.control.turnOn(presetCommand(), kStart)
                              .has_value());
          }}
    {
    }

    Doorstep step;
    std::thread task;
};

/// A person's turnOff on its own task.
// uses-cert: stamp GOLD C12B-5C17-822F-5918
struct PersonOff {
    // uses-cert: stamp GOLD 0F2D-F58C-22DB-A637
    explicit PersonOff(LockRig& rig)
        : task{[this, &rig] {
              EXPECT_TRUE(
                  rig.control.turnOff(power_test::command()).has_value());
              done.set_value();
          }}
    {
    }

    /// True when the command ends within the window.
    // uses-cert: stamp GOLD F0AA-52F8-5F49-FE07
    [[nodiscard]] bool endsSoon()
    {
        return done.get_future().wait_for(power_test::kSlipWindow) ==
               std::future_status::ready;
    }

    std::promise<void> done;
    std::thread task;
};

/// Checks that the domain is off, every pin floats and the preset is over.
// uses-cert: stamp GOLD DAA7-9231-87A1-340C
void expectOffForGood(const LockRig& rig)
{
    for (const FakeGpioPin& pin : rig.domain.analog.pins) {
        EXPECT_EQ(pin.state(), FakeGpioPin::PinState::HighZ);
    }
    EXPECT_FALSE(rig.domain.rails.analogEnabled());
    EXPECT_EQ(rig.domain.enable.outputLevel(), core::PinLevel::Low);
    EXPECT_TRUE(rig.preset.spent());
}

}  // namespace

/// The real lock, under the name the linker gives it with --wrap.
extern "C" int __real_pthread_mutex_lock(pthread_mutex_t* mutex);

/// Every lock of this program: stops the armed task at its doorstep.
// uses-cert: stamp GOLD 416D-47C3-1426-BA83
extern "C" int __wrap_pthread_mutex_lock(pthread_mutex_t* mutex)
{
    auto* const step =
        static_cast<Doorstep*>(pthread_getspecific(kDoorstepSlot));
    if (step != nullptr && step->guards(mutex)) {
        pthread_setspecific(kDoorstepSlot, nullptr);
        step->pause();
    }
    return __real_pthread_mutex_lock(mutex);
}

// uses-cert: stamp GOLD EC81-2957-25E3-C3B7
TEST(AnalogControlLock, APresetPastItsCheckNeverPowersAfterAPersonsOff)
{
    LockRig rig;
    HeldPreset preset{rig};
    EXPECT_TRUE(preset.step.waitArrival());

    PersonOff person{rig};
    const bool overtook = person.endsSoon();
    preset.step.release();
    preset.task.join();
    person.task.join();

    EXPECT_FALSE(overtook);
    expectOffForGood(rig);
}
