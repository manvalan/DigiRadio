// uses-cert: stamp-file GOLD 9F5E-D39C-83D1-E105
/// @file
/// Composition of the filesystem on U3 (filesystem.md 4-bis, W6) and of
/// the services loop.
#include "fs_wiring.hpp"

#include <cstddef>

#include "boot/periodic_constants.hpp"
#include "composition/power_side.hpp"
#include "storage_health/fs_diag_check.hpp"
#include "storage_health/fs_health_constants.hpp"
#include "storage_health/fs_health_section.hpp"
#include "storage_shell/fs_task_plan.hpp"
#include "storage_shell/storage_shell_constants.hpp"

#include "system_routes.hpp"
#include "wiring.hpp"

namespace firmware {

namespace {

/// The list of the steps written in place. It cannot be refused: the count
/// is checked when compiled and each entry is the address of an object.
template <std::size_t N>
// uses-cert: stamp GOLD F6EF-CED2-607D-A532
boot::PeriodicList stepList(core::IPeriodic* const (&steps)[N])
{
    static_assert(N <= boot::kMaxPeriodicJobs, "too many service steps");
    return *boot::PeriodicList::make(steps);
}

/// The partition handle of the block device. It cannot be refused: the
/// device is a member, never null.
// uses-cert: stamp GOLD C10F-8C69-A877-23D9
storage::PartitionHandle handleOf(storage_shell::U3BlockDevice& device)
{
    return *storage::PartitionHandle::make(device.blockdev());
}

}  // namespace

/// The files and the temporary file live in the directory of the slides.
// uses-cert: stamp GOLD 7410-513D-9F51-090C
FsFiles::FsFiles()
    : io(storage_shell::kSlidesPath), temp(storage_shell::kSlidesPath)
{
}

/// Built in the order the parts depend on each other.
// uses-cert: stamp GOLD 8A39-9AD8-5282-998D
FsBlock::FsBlock(U3Transport& transport, const storage::U3Probe& probe,
                 const storage::IOtaState& ota) noexcept
    : gate(transport.io, probe, ota),
      ops(transport.io, gate),
      attach(transport.io, handleOf(device))
{
}

/// The volume beats and yields between the erased blocks of a format.
// uses-cert: stamp GOLD 04B6-C897-6066-7814
FsCore::FsCore(FsSide& side, FsBlock& block,
               const storage::U3Probe& probe) noexcept
    : volume({block.attach, block.calls, side.u3.transport.yield,
              side.conditions.ota, side.u3.transport.heart,
              side.files.access},
             probe),
      mount(volume),
      files(side.files.io, volume),
      service({.mount = mount,
               .files = files,
               .volume = volume,
               .io = side.files.io,
               .guards = {.ota = side.conditions.ota,
                          .window = side.conditions.window},
               .jobs = side.queue,
               .access = side.files.access})
{
}

/// The task beats in the monitor of the link, under the Fs identity.
// uses-cert: stamp GOLD A9F7-2F7A-C5F9-E8E8
FsRunner::FsRunner(FsSide& side, FsCore& core, Link& link,
                   const boot::IRunCondition& run) noexcept
    : writer({.access = side.files.access,
              .temp = side.files.temp,
              .ota = side.conditions.ota,
              .room = {.io = side.files.io, .volume = core.volume}}),
      worker(side.queue, core.service),
      hooks(side.files.access, side.mountedWork(),
            {.writer = writer, .reader = side.files.reader}),
      round(stepList({&side, &worker, &hooks})),
      task(link.tasks,
           boot_shell::PeriodicParts{round, link.monitor, link.clock,
                                     link.delay, run},
           storage_shell::fsTaskPlan())
{
}

/// Built in the order the parts depend on each other.
// uses-cert: stamp GOLD 5091-98AF-F9AD-7F23
FsStack::FsStack(FsSide& side, const storage::U3Probe& probe, Link& link,
                 const boot::IRunCondition& run) noexcept
    : block(side.u3.transport, probe, side.conditions.ota),
      core(side, block, probe),
      runner(side, core, link, run)
{
}

// uses-cert: stamp GOLD 0786-3084-EEB3-9032
void NoMountedWork::afterMount(storage::IFileWriter& /*writer*/,
                               const storage::IFileReader& /*reader*/)
{
}

/// Nothing here talks to U3.
/// The battery is read through the source an update reads too.
// uses-cert: stamp GOLD BAC2-BBFA-EF23-FE28
FsConditions::FsConditions(const boot::IOtaState& update,
                           const power::BatteryLatch& battery,
                           const boot::IBootStateQuery& image) noexcept
    : ota(update), window({.power = power, .image = image})
{
    power.attach(battery);
}

// uses-cert: stamp GOLD 6FD1-FA6B-791A-A957
FsSide::FsSide(const boot::IOtaState& update,
               const power::BatteryLatch& battery,
               const boot::IBootStateQuery& image, U3Side& u3) noexcept
    : u3(u3), conditions(update, battery, image)
{
}

/// Without a look there is no probe, so nothing is built. A task that
/// cannot start is not retried: its heartbeat stays registered and silent.
// uses-cert: stamp GOLD B8BA-DD90-4257-003F
void FsSide::start(Link& link, const boot::IRunCondition& run)
{
    if (!u3.found) {
        return;
    }
    const storage::U3Probe& probe = u3.found->probe;
    stack.emplace(*this, probe, link, run);
    u3.watch.watchVolume(stack->core.service);
    files.format.attach(stack->control);
    stack->core.service.start(probe);
    // The fs task mounts at its first round: no other task waits for U3.
    if (!stack->runner.task.start()) {
        files.access.markTaskFailed();
    }
}

/// Ticked by the fs task. A step that fails is tried again at a later one,
/// as FsService decides; what failed is in the published state.
// uses-cert: stamp GOLD E883-524D-704F-AC4B
void FsSide::tick(core::Instant<core::ms> /*now*/)
{
    if (stack) {
        static_cast<void>(stack->core.service.step());
    }
}

// uses-cert: stamp GOLD DE07-0C49-0C1A-BC45
boot::SectionName FsHealthCard::name() const
{
    return boot::SectionName::fixed(storage_health::kSectionName);
}

// uses-cert: stamp GOLD 799C-673B-87C9-E2E5
std::optional<boot::SectionValue> FsHealthCard::renderValue() const
{
    if (side_ == nullptr || clock_ == nullptr) {
        return std::nullopt;
    }
    return boot::sectionValueOrNone(storage_health::renderFsMember(
        side_->snapshot(), {.now = clock_->now(),
                            .idReadAt = side_->u3.watch.lastIdAt()}));
}

std::expected<api::DiagReport, api::PortFailure>
// uses-cert: stamp GOLD 4631-D89C-25F1-B4D7
FsDiagEntry::diagnostics() const
{
    auto report = board_.diagnostics();
    if (report) {
        report->checks.push_back(storage_health::fsDiagOf(side_.snapshot()));
    }
    return report;
}

/// U3 comes after the power side and the audio: its read never delays
/// them. The sleep of the Wi-Fi station reads the round the power side has
/// just published. The filesystem is not a step: the fs task mounts it.
// uses-cert: stamp GOLD 512D-8863-B9ED-9F7D
ServicesLoop::ServicesLoop(const ServicesLoopParts& parts,
                           const ListenSideParts& listen,
                           const SleepSources& timer) noexcept
    : u3(parts.link),
      fs(parts.system.update, parts.power.battery(),
         parts.system.confirmation.gate.image, u3),
      desk(timer.analog),
      listening(listen, desk),
      button({listening.starter, listening.stopper, listen.control,
              listen.idle.update, listening.keeper, listen.idle.standby}),
      sleep(timer, listening, desk),
      work(stepList({&parts.power, &parts.wifiSleep, &parts.audio,
                     &button.job, &listening.starter, &sleep.paced,
                     &listening.quiet, &listening.keeper, &u3}))
{
}

/// The look comes first: the filesystem is built over what it found.
// uses-cert: stamp GOLD F90C-9C7F-12BD-980D
void ServicesLoop::start(Link& link, const boot::IRunCondition& run)
{
    u3.start(link.clock);
    fs.start(link, run);
}

}  // namespace firmware
