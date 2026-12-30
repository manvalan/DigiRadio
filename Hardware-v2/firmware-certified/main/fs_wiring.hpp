// uses-cert: stamp-file GOLD E5D7-AD61-C6F3-8C0E
/// @file
/// The filesystem on U3 over the transport by hand, the fs task that is the
/// only writer of U3, and the services loop that mounts it.
#pragma once

#include <optional>

#include "api/diag_source.hpp"
#include "boot/health_section.hpp"
#include "boot/periodic_compose.hpp"
#include "boot/run_condition.hpp"
#include "boot/wifi_roaming.hpp"
#include "boot_shell/periodic_task.hpp"
#include "composition/battery_update_power.hpp"
#include "composition/boot_format_window.hpp"
#include "button_side.hpp"
#include "boot/boot_state_query.hpp"
#include "power/battery_state.hpp"
#include "storage/file_store.hpp"
#include "storage/flash_session.hpp"
#include "storage/fs_access.hpp"
#include "storage_health/fs_control.hpp"
#include "storage_health/late_fs_control.hpp"
#include "storage/fs_file_reader.hpp"
#include "storage/fs_file_writer.hpp"
#include "storage/fs_mount.hpp"
#include "storage/fs_service.hpp"
#include "storage/fs_worker.hpp"
#include "storage/mounted_hook.hpp"
#include "storage_health/boot_ota_state.hpp"
#include "storage_shell/bit_bang_flash_attach.hpp"
#include "storage_shell/freertos_fs_queue.hpp"
#include "storage_shell/idf_littlefs_blockdev_api.hpp"
#include "storage_shell/littlefs_volume.hpp"
#include "storage_shell/posix_file_io.hpp"
#include "storage_shell/posix_temp_file.hpp"
#include "storage_shell/u3_block_device.hpp"
#include "storage_shell/u3_block_ops.hpp"
#include "listen_side.hpp"
#include "sleep_side.hpp"
#include "svc/sleep_desk.hpp"
#include "u3_wiring.hpp"

namespace composition {
class PowerSide;
}  // namespace composition

namespace firmware {

struct FsSide;
struct Link;
struct SystemSources;

/// The files of the volume and the lock that guards them. They exist from
/// the boot on and answer NotMounted until the volume is mounted.
// uses-cert: stamp GOLD F402-552C-1A23-D880
struct FsFiles {
    /// Puts the files under the directory of the slides.
    FsFiles();

    /// The raw files.
    storage_shell::PosixFileIo io;
    /// The temporary file of the stream writer.
    storage_shell::PosixTempFile temp;
    /// The lock and the published state.
    storage::FsAccess access;
    /// The block reader that any task may use.
    storage::FsFileReader reader{access, io};
    /// The format port the web side holds from the boot on: unavailable
    /// until the stack exists, then the control of the stack.
    storage_health::LateFsControl format;
};

/// The block device of U3, over the transport and a gate that knows the
/// part the boot probed.
// uses-cert: stamp GOLD 3B5A-752D-0CCD-3BEE
struct FsBlock {
    /// Only the probed part is written; the transport and the update state
    /// must outlive the device.
    FsBlock(U3Transport& transport, const storage::U3Probe& probe,
            const storage::IOtaState& ota) noexcept;

    /// One session per write: same ID, no update.
    storage::FlashSession gate;
    /// Pages and sectors over the transport.
    storage_shell::U3BlockOps ops;
    /// The esp_blockdev that esp_littlefs mounts.
    storage_shell::U3BlockDevice device{ops};
    /// The calls of esp_littlefs on the device.
    storage_shell::IdfLittleFsBlockdevApi calls{device, ops};
    /// Hands out the device once U3 answers the probed ID again.
    storage_shell::BitBangFlashAttach attach;
};

/// The volume and its one owner.
// uses-cert: stamp GOLD 6702-D47D-62BE-5F83
struct FsCore {
    /// The volume beats and yields between the erased blocks of a format.
    FsCore(FsSide& side, FsBlock& block,
           const storage::U3Probe& probe) noexcept;

    /// LittleFS on U3.
    storage_shell::LittleFsVolume volume;
    /// Decides, mounts and formats.
    storage::FsMount mount;
    /// Whole files over the raw ones.
    storage::FileStore files;
    /// Serialises mount, format and files.
    storage::FsService service;
};

/// The fs task: the mount, the formats, and the hook once the volume is
/// mounted.
// uses-cert: stamp GOLD 77CA-2EF2-25A9-FCAB
struct FsRunner {
    /// Builds the task; starts nothing.
    FsRunner(FsSide& side, FsCore& core, Link& link,
             const boot::IRunCondition& run) noexcept;

    /// The stream writer, used only on this task.
    storage::FsFileWriter writer;
    /// Runs a handed format.
    storage::FsWorker worker;
    /// Runs the hook once.
    storage::MountedHookRunner hooks;
    /// The three works of a round: mount step, format, hook.
    boot::PeriodicList round;
    /// The supervised task.
    boot_shell::PeriodicTask task;
};

/// What exists once U3 has been looked at.
// uses-cert: stamp GOLD 8987-7967-53C1-DC31
struct FsStack {
    /// Builds the device, the volume and the task over the probe.
    FsStack(FsSide& side, const storage::U3Probe& probe, Link& link,
            const boot::IRunCondition& run) noexcept;

    /// The block device.
    FsBlock block;
    /// The volume and its service.
    FsCore core;
    /// The fs task.
    FsRunner runner;
    /// The format port of a person over the service.
    storage_health::FsControl control{core.service};
};

/// The hook of a boot that registered none.
// uses-cert: stamp GOLD 8CFF-F9F6-A797-9300
struct NoMountedWork final : public storage::IMountedHook {
    /// Nothing to do on the files.
    void afterMount(storage::IFileWriter& writer,
                    const storage::IFileReader& reader) override;
};

/// What may hold a mount or a format: the busy flash, and for a blank part the
/// battery and the trial of the running image.
// uses-cert: stamp GOLD 7DB3-26B6-FD2B-C01E
struct FsConditions {
    /// Reads the sources, which must outlive the conditions.
    FsConditions(const boot::IOtaState& update,
                 const power::BatteryLatch& battery,
                 const boot::IBootStateQuery& image) noexcept;

    /// Whether the flash is busy.
    storage_health::BootOtaState ota;
    /// TooLow on a battery too low for an update.
    composition::BatteryUpdatePower power;
    /// The window of the format of a blank part, over the power and the
    /// state of the running image.
    composition::BootFormatWindow window;
};

/// The filesystem of the board. Its tick, on the fs task, mounts the volume
/// or hands over a format.
// uses-cert: stamp GOLD 59E4-CE79-BEB8-1BF0
struct FsSide final : public core::IPeriodic {
    /// Builds what exists before the look at U3; touches nothing. U3 must
    /// outlive the filesystem.
    FsSide(const boot::IOtaState& update, const power::BatteryLatch& battery,
           const boot::IBootStateQuery& image, U3Side& u3) noexcept;

    /// Registers the work of the first mount, which must outlive the side.
    /// Call it before start().
    // uses-cert: stamp GOLD 3FC3-A0F2-EC72-0D0F
    void hook(storage::IMountedHook& work) noexcept { work_ = &work; }

    /// Builds the stack over what the look of U3 found and starts the fs
    /// task, which mounts the volume at its first round; the boot never
    /// waits for U3. Call it once, after U3Side::start().
    void start(Link& link, const boot::IRunCondition& run);

    /// Mounts or hands over a format.
    void tick(core::Instant<core::ms> now) override;

    /// The published state, Starting before start(). Any task may ask.
    // uses-cert: stamp GOLD 79FD-139F-A636-41AC
    [[nodiscard]] storage::FsSnapshot snapshot() const
    {
        return files.access.box().read();
    }

    /// The work of the first mount: the registered one, or nothing.
    // uses-cert: stamp GOLD B1B9-7B16-1C33-7FB1
    [[nodiscard]] storage::IMountedHook& mountedWork() const noexcept
    {
        return *work_;
    }

    /// U3, its transport and its watch.
    U3Side& u3;
    /// Carries a format to the fs task.
    storage_shell::FreeRtosFsQueue queue;
    /// The update, the battery and the trial.
    FsConditions conditions;
    /// The files and the reader, from the boot on.
    FsFiles files;
    /// The hook when none is registered.
    NoMountedWork idle;
    /// The volume and the task, from the start on.
    std::optional<FsStack> stack;

private:
    storage::IMountedHook* work_{&idle};
};

/// The "fs" member of the health card. The web side holds it, so it is bound
/// to the filesystem once that exists, before any task starts.
// uses-cert: stamp GOLD 383A-3104-9B96-4641
class FsHealthCard final : public boot::IHealthSection {
public:
    /// Reads the given side and clock, which must outlive the card.
    // uses-cert: stamp GOLD 854F-2536-48F6-8AB1
    void bind(const FsSide& side, const core::IMonotonicClock& clock) noexcept
    {
        side_ = &side;
        clock_ = &clock;
    }

    [[nodiscard]] boot::SectionName name() const override;

    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const FsSide* side_{nullptr};
    const core::IMonotonicClock* clock_{nullptr};
};

/// The diagnostics of the board followed by the "filesystem" entry.
// uses-cert: stamp GOLD 3675-85FE-C416-1369
class FsDiagEntry final : public api::IDiagSource {
public:
    /// Both must outlive this object.
    // uses-cert: stamp GOLD 1A3F-34DE-3F4D-AC6E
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

/// What the services loop is built over. All of it outlives the loop.
// uses-cert: stamp GOLD F812-8563-90DA-0549
struct ServicesLoopParts {
    /// Heartbeats, clock and tasks.
    Link& link;
    /// The update and the trial of the running image, which hold the
    /// filesystem.
    const SystemSources& system;
    /// The power side, the first step, whose battery holds a format.
    composition::PowerSide& power;
    /// The audio loop, the third step.
    core::IPeriodic& audio;
    /// The sleep of the Wi-Fi station on VBUS, the step after the power.
    core::IPeriodic& wifiSleep;
};

/// What the services task ticks, with U3, one of its steps, and the
/// filesystem it builds.
// uses-cert: stamp GOLD 9EA4-DFE1-5AA9-6EA5
struct ServicesLoop {
    /// Builds the loop; starts nothing. The parts of the listening and of
    /// the sleep must outlive it.
    ServicesLoop(const ServicesLoopParts& parts,
                 const ListenSideParts& listen,
                 const SleepSources& timer) noexcept;

    /// Looks at U3, then builds the filesystem and starts its task, which
    /// mounts it. Call it once, from the boot task, before the services
    /// task.
    void start(Link& link, const boot::IRunCondition& run);

    /// U3, read and written by hand.
    U3Side u3;
    /// The filesystem on U3.
    FsSide fs;
    /// What is asked of the sleep; before the listening, which ends it.
    svc::SleepDesk desk;
    /// The switch-on by listening, one of the steps.
    ListenSide listening;
    /// The BOOT button, one of the steps.
    ButtonSide button;
    /// The sleep timer, one of the steps.
    SleepSide sleep;
    /// The steps of the loop, all ticked in order at every period. The list
    /// is written in the constructor: add a step there, as one more entry.
    boot::PeriodicList work;
};

}  // namespace firmware
