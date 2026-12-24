// uses-cert: stamp-file GOLD 9137-821D-AB5A-6C17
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
// uses-cert: stamp GOLD 17B0-72B0-7B89-4C4A
class Doorstep {
public:
    /// Watches the mutexes held in the bytes of this object.
    template <typename Object>
    // uses-cert: stamp GOLD B97B-15B8-F843-F62A
    explicit Doorstep(const Object& object) noexcept
        : first_{addressOf(&object)}, end_{addressOf(&object + 1)}
    {
    }

    /// True when the mutex is one of the watched object.
    // uses-cert: stamp GOLD F3B5-44D5-00EE-7982
    [[nodiscard]] bool guards(const pthread_mutex_t* mutex) const noexcept
    {
        return addressOf(mutex) >= first_ && addressOf(mutex) < end_;
    }

    /// Run by the stopped task: says it arrived, then waits.
    // uses-cert: stamp GOLD 40E2-B1D7-2399-3587
    void pause()
    {
        reached_.set_value();
        released_.get_future().wait();
    }

    /// True once the task arrived; false after the safety timeout.
    // uses-cert: stamp GOLD 7A03-391E-CF15-AA5E
    [[nodiscard]] bool waitArrival()
    {
        return reached_.get_future().wait_for(kSafetyTimeout) ==
               std::future_status::ready;
    }

    /// Lets the stopped task take the mutex.
    // uses-cert: stamp GOLD 29B1-90B8-C485-CC6C
    void release() { released_.set_value(); }

private:
    /// The address as a number, so that any two can be ordered.
    // uses-cert: stamp GOLD A2D2-F88C-E9E8-6ED3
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
// uses-cert: stamp GOLD F92F-DBDB-6962-FAD9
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
// uses-cert: stamp GOLD AE4A-F3E9-15B4-F7E6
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
// uses-cert: stamp GOLD E179-11F7-131A-B56E
platform::ExplicitCommand presetCommand()
{
    return platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(),
        platform::CommandSource::UserPreset);
}

/// A boot preset on its own task, stopped after its check of the latch and
/// before the gate takes its lock.
// uses-cert: stamp GOLD 791E-A7B3-5EB3-9C2E
struct HeldPreset {
    // uses-cert: stamp GOLD 1E9A-9348-DE04-8CFA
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
// uses-cert: stamp GOLD F0B7-0271-8C97-1A52
struct PersonOff {
    // uses-cert: stamp GOLD 8490-FD59-2120-AD6B
    explicit PersonOff(LockRig& rig)
        : task{[this, &rig] {
              EXPECT_TRUE(
                  rig.control.turnOff(power_test::command()).has_value());
              done.set_value();
          }}
    {
    }

    /// True when the command ends within the window.
    // uses-cert: stamp GOLD E216-C503-2C9E-9957
    [[nodiscard]] bool endsSoon()
    {
        return done.get_future().wait_for(power_test::kSlipWindow) ==
               std::future_status::ready;
    }

    std::promise<void> done;
    std::thread task;
};

/// Checks that the domain is off, every pin floats and the preset is over.
// uses-cert: stamp GOLD 89EB-E8C3-1B3A-534B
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
// uses-cert: stamp GOLD 76EA-2B79-50AB-0CAC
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

// uses-cert: stamp GOLD 6269-267F-D12C-9B4C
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
