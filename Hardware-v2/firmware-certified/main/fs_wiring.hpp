// uses-cert: stamp-file GOLD 7742-6930-495D-1E5C
/// @file
/// The services loop of the board and the filesystem it serves: the volume
/// on U3, the fs task and what health and diag read of them.
#pragma once

#include <atomic>
#include <expected>
#include <optional>

#include "api/diag_source.hpp"
#include "boot/health_section.hpp"
#include "boot/periodic_compose.hpp"
#include "boot/run_condition.hpp"
#include "boot_shell/periodic_task.hpp"
#include "storage/file_store.hpp"
#include "storage/fs_mount.hpp"
#include "storage/fs_service.hpp"
#include "storage/fs_timing_recorder.hpp"
#include "storage/stack_gauge.hpp"
#include "storage/fs_worker.hpp"
#include "storage_health/boot_ota_state.hpp"
#include "storage_health/fs_task_gauges.hpp"
#include "storage_shell/freertos_fs_queue.hpp"
#include "storage_shell/idf_littlefs_api.hpp"
#include "storage_shell/idf_stack_gauge.hpp"
#include "storage_shell/littlefs_volume.hpp"
#include "storage_shell/monitor_heartbeat.hpp"
#include "storage_shell/posix_file_io.hpp"
#include "u3_wiring.hpp"

namespace firmware {

struct FsSide;
struct Link;

/// The library of the filesystem and the files it reaches.
// uses-cert: stamp GOLD 7C58-E7D0-8CB0-105B
struct FsFlash {
    /// Puts the files under the directory of the slides.
    FsFlash();

    /// The filesystem library.
    storage_shell::IdfLittleFsApi calls;
    /// The files of the mounted volume.
    storage_shell::PosixFileIo io;
};

/// What the fs task and the service exchange with the rest of the board.
// uses-cert: stamp GOLD D6CA-D4BA-21D9-9F97
struct FsSignals {
    /// The beat is the one of the fs task in the monitor of the link.
    FsSignals(Link& link, const boot::IOtaState& update) noexcept;

    /// Carries a format to the fs task.
    storage_shell::FreeRtosFsQueue queue;
    /// Beats while a format runs.
    storage_shell::MonitorHeartbeat heart;
    /// Whether an update is being received.
    storage_health::BootOtaState ota;
};

/// What is measured of the filesystem and of its two tasks.
// uses-cert: stamp GOLD 18A0-F673-3F8D-20CC
struct FsGauges {
    /// Both must outlive the gauges.
    FsGauges(const boot::HeartbeatMonitor& monitor,
             const storage::IClock& clock) noexcept;

    /// Asks FreeRTOS about the calling task.
    storage_shell::IdfStackGauge stack;
    /// Sampled by the fs task.
    storage::StackMark fsTask;
    /// Sampled by the services task.
    storage::StackMark services;
    /// Durations of mounts, erases and formats.
    storage::FsTimingRecorder timing;
    /// The figures of the two tasks.
    storage_health::FsTaskGauges tasks;
};

/// The volume on U3 and the one owner of it.
// uses-cert: stamp GOLD 4529-F5B6-2EBF-3D00
struct FsCore {
    /// Only an ID that the probe read from an idle U3 is attached.
    FsCore(FsSide& side, const storage::U3Probe& probe) noexcept;

    /// LittleFS on U3.
    storage_shell::LittleFsVolume volume;
    /// Decides, mounts and formats.
    storage::FsMount mount;
    /// Whole files over the raw ones.
    storage::FileStore files;
    /// Serialises mount, format and files.
    storage::FsService service;
};

/// The persistent fs task, which runs the formats.
// uses-cert: stamp GOLD 3C0A-FEC6-518A-0F75
struct FsRunner {
    /// Builds the task; starts nothing.
    FsRunner(FsSide& side, FsCore& core, Link& link,
             const boot::IRunCondition& run) noexcept;

    /// One round of the task.
    storage::FsWorker worker;
    /// The round, followed by the sample of the stack.
    storage::StackSampledWork sampled;
    /// The supervised task.
    boot_shell::PeriodicTask task;
};

/// What exists once U3 has been looked at.
// uses-cert: stamp GOLD 95F8-E0E6-23FF-7AC6
struct FsStack {
    /// Builds the volume and the task over the side.
    FsStack(FsSide& side, const storage::U3Probe& probe, Link& link,
            const boot::IRunCondition& run) noexcept;

    /// The volume and its service.
    FsCore core;
    /// The fs task.
    FsRunner runner;
};

/// The filesystem of the board. Its tick is the short step of the services
/// loop.
// uses-cert: stamp GOLD C679-6DD4-F597-EE3B
struct FsSide final : public core::IPeriodic {
    /// Builds what exists before the look at U3; touches nothing. U3 must
    /// outlive the filesystem.
    FsSide(Link& link, const boot::IOtaState& update, U3Side& u3) noexcept;

    /// Builds the stack over what the look of U3 found, gives the volume to
    /// U3 and its service to the watch, and starts the fs task. Call it
    /// once, from the boot task, after U3Side::start() and before the
    /// services task.
    void start(Link& link, const boot::IRunCondition& run);

    /// Mounts or hands over a format.
    void tick(core::Instant<core::ms> now) override;

    /// The published state, Starting before start(). Any task may ask.
    [[nodiscard]] storage::FsSnapshot snapshot() const;

    /// SPI3, the attach and the check of U3.
    U3Side& u3;
    /// The library and the files.
    FsFlash flash;
    /// Queue, heartbeat and update state.
    FsSignals signals;
    /// Durations, silence and stacks.
    FsGauges gauges;
    /// The volume and the task, from the start on.
    std::optional<FsStack> stack;
    /// The service, for the other tasks, once the stack is whole.
    std::atomic<const storage::FsService*> published{nullptr};
};

/// The "fs" member of the health card. The web side holds it, so it is bound
/// to the filesystem once that exists, before any task starts.
// uses-cert: stamp GOLD 97F2-81BD-148B-6A41
class FsHealthCard final : public boot::IHealthSection {
public:
    /// Reads the given side, which must outlive the card.
    // uses-cert: stamp GOLD 6B27-2BC6-2B50-94A5
    void bind(const FsSide& side) noexcept { side_ = &side; }

    [[nodiscard]] boot::SectionName name() const override;

    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const FsSide* side_{nullptr};
};

/// The diagnostics of the board followed by the "filesystem" entry.
// uses-cert: stamp GOLD 45B0-158B-50A9-5D8C
class FsDiagEntry final : public api::IDiagSource {
public:
    /// Both must outlive this object.
    // uses-cert: stamp GOLD 4173-E59A-A1BE-FBC6
    FsDiagEntry(const api::IDiagSource& board, const FsSide& side) noexcept
        : board_{board}, side_{side}
    {
    }

    [[nodiscard]] std::expected<api::DiagReport, api::PortFailure>
    diagnostics() const override;

private:
    const api::IDiagSource& board_;
    const FsSide& side_;
};

/// What the services task ticks, with U3 and the filesystem, which are two
/// of its steps.
// uses-cert: stamp GOLD 9910-4CA8-5CCA-3D2F
struct ServicesLoop {
    /// Builds the loop; starts nothing. The power side and the audio loop
    /// must outlive it.
    ServicesLoop(Link& link, const boot::IOtaState& update,
                 core::IPeriodic& power, core::IPeriodic& audio) noexcept;

    /// U3 on SPI3.
    U3Side u3;
    /// The filesystem on U3.
    FsSide fs;
    /// The steps of the loop, all ticked in order at every period. The list
    /// is written in the constructor: add a step there, as one more entry.
    boot::PeriodicList work;
};

}  // namespace firmware
