// uses-cert: stamp-file GOLD F21A-54AD-48FD-3706
/// @file
/// The services loop of the board and the filesystem it serves: U3 on SPI3,
/// the volume on it, the fs task and what health and diag read of them.
#pragma once

#include <atomic>
#include <expected>
#include <optional>

#include "api/diag_source.hpp"
#include "boot/health_section.hpp"
#include "boot/network_stack_status.hpp"
#include "boot/periodic_compose.hpp"
#include "boot/run_condition.hpp"
#include "boot_shell/periodic_task.hpp"
#include "composition/mdns_periodic.hpp"
#include "composition/sta_mac.hpp"
#include "diag_board/flash_u3_check.hpp"
#include "diag_board/u3_watch.hpp"
#include "net_shell/idf_mdns_api.hpp"
#include "platform_shell/idf_spi_host_api.hpp"
#include "storage/file_store.hpp"
#include "storage/fs_mount.hpp"
#include "storage/fs_service.hpp"
#include "storage/fs_worker.hpp"
#include "storage/u3_boot_look.hpp"
#include "storage_health/boot_ota_state.hpp"
#include "storage_shell/esp_flash_identity.hpp"
#include "storage_shell/external_flash_attach.hpp"
#include "storage_shell/freertos_fs_queue.hpp"
#include "storage_shell/idf_clock.hpp"
#include "storage_shell/idf_esp_flash_api.hpp"
#include "storage_shell/idf_littlefs_api.hpp"
#include "storage_shell/idf_u3_pads.hpp"
#include "storage_shell/idf_yield.hpp"
#include "storage_shell/littlefs_volume.hpp"
#include "storage_shell/monitor_heartbeat.hpp"
#include "storage_shell/posix_file_io.hpp"

namespace firmware {

struct FsSide;
struct Link;
struct ServicesViews;

/// The announcement of the board on the local network, tried again at a slow
/// pace until it succeeds.
// uses-cert: stamp GOLD B656-BDB8-5E81-5C64
struct MdnsSide {
    /// Builds the announcement over the status of the network stack.
    explicit MdnsSide(const boot::NetworkStackStatusCell& stack) noexcept;

    /// The mDNS responder.
    net_shell::IdfMdnsApi api;
    /// The station address the name is made of.
    composition::IdfStaMac mac;
    /// Announces once the stack runs.
    composition::MdnsPeriodic announcement;
    /// Spaces the attempts of the announcement.
    boot::ThrottledPeriodic paced;
};

/// SPI3 and the one look at U3 of the boot.
// uses-cert: stamp GOLD E5EB-143E-7F82-BB6E
struct FsBus {
    /// Names the host and the pads; touches nothing.
    FsBus() noexcept;

    /// The driver of SPI3.
    platform_shell::IdfSpiHostApi spi;
    /// The pads of U3.
    storage_shell::IdfU3Pads pads;
    /// Gives the processor away during the waits on U3.
    storage_shell::IdfYield yield;
    /// Measures those waits.
    storage_shell::IdfClock clock;
    /// The look, which leaves no raw device on the bus.
    storage::U3BootLook look;
};

/// What makes U3 a partition, mounts it and reaches its files.
// uses-cert: stamp GOLD 9D32-991B-A8E5-4218
struct FsFlash {
    /// Puts the files under the directory of the slides.
    FsFlash();

    /// The device of U3 as esp_flash drives it.
    storage_shell::IdfEspFlashApi api;
    /// Hands U3 over to esp_flash.
    storage_shell::ExternalFlashAttach attach{api};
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

/// The volume on U3 and the one owner of it.
// uses-cert: stamp GOLD 6575-5024-3303-1F36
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

/// Keeps the verdict of U3 true after the boot.
// uses-cert: stamp GOLD 35A6-E0F5-B520-3217
struct FsWatch {
    /// Reads the ID through esp_flash, not while the volume erases.
    FsWatch(FsSide& side, const FsCore& core) noexcept;

    /// The ID of U3, read again.
    storage_shell::EspFlashIdentity identity;
    /// Feeds the check of U3.
    diag::U3Watch watch;
};

/// The persistent fs task, which runs the formats.
// uses-cert: stamp GOLD 2654-2ADC-B84C-2E16
struct FsRunner {
    /// Builds the task; starts nothing.
    FsRunner(FsSignals& signals, FsCore& core, Link& link,
             const boot::IRunCondition& run) noexcept;

    /// One round of the task.
    storage::FsWorker worker;
    /// The supervised task.
    boot_shell::PeriodicTask task;
};

/// What exists once U3 has been looked at.
// uses-cert: stamp GOLD 613E-13D8-316A-2CA5
struct FsStack {
    /// Builds the volume, the watch and the task over the side.
    FsStack(FsSide& side, const storage::U3Probe& probe, Link& link,
            const boot::IRunCondition& run) noexcept;

    /// The volume and its service.
    FsCore core;
    /// The watch of U3.
    FsWatch watch;
    /// The fs task.
    FsRunner runner;
};

/// The filesystem of the board. Its tick is the short step of the services
/// loop.
// uses-cert: stamp GOLD E085-A406-2296-B241
struct FsSide final : public core::IPeriodic {
    /// Builds what exists before the look at U3; touches nothing.
    FsSide(Link& link, const boot::IOtaState& update) noexcept;

    /// Looks at U3, builds the stack over what it found and starts the fs
    /// task. Call it once, from the boot task, before the services task.
    void start(Link& link, const boot::IRunCondition& run);

    /// Mounts or hands over a format, then watches U3.
    void tick(core::Instant<core::ms> now) override;

    /// The published state, Starting before start(). Any task may ask.
    [[nodiscard]] storage::FsSnapshot snapshot() const;

    /// SPI3 and the look.
    FsBus bus;
    /// What reaches U3 after the look.
    FsFlash flash;
    /// Queue, heartbeat and update state.
    FsSignals signals;
    /// The flash_u3 check.
    diag::FlashU3Check check;
    /// The volume, the watch and the task, from the start on.
    std::optional<FsStack> stack;
    /// The service, for the other tasks, once the stack is whole.
    std::atomic<const storage::FsService*> published{nullptr};
};

/// The "fs" member of the health card. The web side holds it, so it is bound
/// to the filesystem once that exists, before any task starts.
// uses-cert: stamp GOLD 793C-96FD-F082-7E3A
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

/// What the services task ticks: the power side, then the announcement,
/// then the filesystem.
// uses-cert: stamp GOLD 17DC-BA68-EFCA-253F
struct ServicesLoop {
    /// Builds the loop over the views of the start; starts nothing.
    ServicesLoop(Link& link, core::IPeriodic& power,
                 const ServicesViews& views) noexcept;

    /// The announcement on the local network.
    MdnsSide mdns;
    /// The filesystem on U3.
    FsSide fs;
    /// The steps of the loop, all ticked in order at every period. The list
    /// is written in the constructor: add a step there, as one more entry.
    boot::PeriodicList work;
};

}  // namespace firmware
