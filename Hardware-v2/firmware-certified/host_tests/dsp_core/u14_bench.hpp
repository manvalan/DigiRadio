// uses-cert: stamp-file GOLD C86F-4E77-CE9A-694E
/// @file
/// The U14 operation on fake hardware, inside the DSP task.
#pragma once

#include "boot/wifi_roaming.hpp"
#include "dsp/muted_maintenance.hpp"
#include "dsp/u14_service.hpp"
#include "platform_core/command_key_for_tests.hpp"
#include "task_bench.hpp"
#include "u14_fakes.hpp"
#include "u14_test_data.hpp"

namespace dsp::test {

/// A command as the dispatcher would hand it on.
// uses-cert: stamp GOLD E575-E88B-38DC-8D03
inline platform::ExplicitCommand commandFrom(platform::CommandSource source)
{
    return platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(), source);
}

/// Update state that a test sets.
// uses-cert: stamp GOLD 55E0-16EE-72EB-EA3A
class FakeOta : public boot::IOtaState {
public:
    // uses-cert: stamp GOLD BA3C-D895-FB6F-DE8E
    bool inProgress() const override { return receiving; }

    /// Whether an update is being received.
    bool receiving = false;
};

/// Bridge state that a test sets.
// uses-cert: stamp GOLD 07EA-4114-87BB-8835
class FakeBridge : public dsp::IBridgeActivity {
public:
    // uses-cert: stamp GOLD 2B93-EE83-9726-24E8
    dsp::BridgeState state() const override { return now; }

    /// What the bridge says.
    dsp::BridgeState now = dsp::BridgeState::Closed;
};

/// The committed image and writer, parsed.
// uses-cert: stamp GOLD 21C5-ADEF-B6AD-C8AA
struct U14Data {
    /// Bytes of the self boot image.
    Buffer bootBytes = committedSelfBoot();
    /// Bytes of the writer program.
    Buffer writerBytes = committedWriter();
    /// The parsed self boot image.
    dsp::SelfBootImage image{*dsp::SelfBootImage::parse(bootBytes)};
    /// The parsed writer.
    dsp::ProgramImage writer{*dsp::ProgramImage::parse(writerBytes)};
};

/// The EEPROM behind the writer and the job that reads it.
// uses-cert: stamp GOLD 4877-2793-2536-498F
struct U14Chip {
    /// The fake chip.
    FakeU14Link link;
    /// Its driver.
    dsp::Eeprom25aa1024 eeprom{link};
    /// The stepped read.
    dsp::U14ReadJob read{eeprom};
};

/// What may speak against an operation.
// uses-cert: stamp GOLD 57D9-4AF5-636C-A1BE
struct U14Conditions {
    /// The update state.
    FakeOta ota;
    /// The bridge.
    FakeBridge bridge;
};

/// The DSP side: the writer and the lending of the chip.
// uses-cert: stamp GOLD 0B06-8C70-E277-0D71
struct U14Lending {
    /// Puts the writer in the DSP of the bench.
    // uses-cert: stamp GOLD 1C3C-A846-C602-A754
    U14Lending(TaskBench& bench, const dsp::ProgramImage& writer)
        : session{bench.parts.boot, bench.parts.loader, writer},
          maintenance{bench.service, bench.controls} {}

    /// The writer session.
    dsp::U14WriterSession session;
    /// Lends the chip after a mute.
    dsp::MutedMaintenance maintenance;
};

/// The service, the chip behind the writer and the task that steps them.
// uses-cert: stamp GOLD 8A77-ED03-8FCB-A0D2
struct U14Bench {
    /// The DSP and its task, without a job.
    TaskBench dsp;
    /// Image and writer.
    U14Data data;
    /// The EEPROM.
    U14Chip chip;
    /// Update and bridge.
    U14Conditions others;
    /// The DSP side.
    U14Lending lending{dsp, data.writer};
    /// The service under test.
    dsp::U14Service u14{{dsp.board.power, others.ota, others.bridge},
        {lending.session, chip.read}, data.image, lending.maintenance};
    /// A task that steps the service.
    dsp::DspTaskTick task{{dsp.service, dsp.controls, dsp.mailbox,
        dsp.snapshot, dsp.board.clock,
        {dsp.effects, dsp.paths, dsp.sound.features,
            dsp.sound.mixing.scenes},
        {dsp.origin, u14, dsp.hold, dsp.update}},
        dsp.sweeper};

    /// Accepts a read, as a command over HTTP does.
    // uses-cert: stamp GOLD 4E01-4447-3AB3-CA38
    std::expected<void, dsp::U14Refusal> request()
    {
        return u14.request(*dsp::U14Check::make(
            commandFrom(platform::CommandSource::Http)));
    }

    /// Ticks the task until the operation ends.
    // uses-cert: stamp GOLD EDF8-EC16-963D-76F6
    void finish()
    {
        while (u14.activity() != dsp::U14Activity::Idle) {
            task.tick();
        }
    }
};

}  // namespace dsp::test
