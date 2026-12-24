// uses-cert: stamp-file GOLD 3C4A-88E6-849B-1B9F
/// @file
/// Composition of the filesystem on U3 (filesystem.md 4-bis, W6) and of
/// the services loop.
#include "fs_wiring.hpp"

#include <cstddef>

#include "boot/periodic_constants.hpp"
#include "storage_health/fs_diag_check.hpp"
#include "storage_health/fs_health_constants.hpp"
#include "storage_health/fs_health_section.hpp"
#include "storage_shell/fs_task_plan.hpp"
#include "storage_shell/storage_shell_constants.hpp"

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
// uses-cert: stamp GOLD 91EE-8C15-FEA4-FBDB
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
// uses-cert: stamp GOLD 57A9-5C4A-E21F-6B37
FsCore::FsCore(FsSide& side, FsBlock& block,
               const storage::U3Probe& probe) noexcept
    : volume({block.attach, block.calls, side.u3.transport.yield, side.ota,
              side.u3.transport.heart},
             probe),
      mount(volume),
      files(side.files.io, volume),
      service({.mount = mount,
               .files = files,
               .volume = volume,
               .io = side.files.io,
               .ota = side.ota,
               .jobs = side.queue,
               .access = side.files.access})
{
}

/// The task beats in the monitor of the link, under the Fs identity.
// uses-cert: stamp GOLD 163D-786F-FFA7-B612
FsRunner::FsRunner(FsSide& side, FsCore& core, Link& link,
                   const boot::IRunCondition& run) noexcept
    : writer({.access = side.files.access,
              .temp = side.files.temp,
              .ota = side.ota,
              .room = {.io = side.files.io, .volume = core.volume}}),
      worker(side.queue, core.service),
      hooks(side.files.access, side.mountedWork(),
            {.writer = writer, .reader = side.files.reader}),
      round(stepList({&worker, &hooks})),
      task(link.tasks,
           boot_shell::PeriodicParts{round, link.monitor, link.clock,
                                     link.delay, run},
           storage_shell::fsTaskPlan())
{
}

/// Built in the order the parts depend on each other.
// uses-cert: stamp GOLD 3736-21CB-C87E-2F1B
FsStack::FsStack(FsSide& side, const storage::U3Probe& probe, Link& link,
                 const boot::IRunCondition& run) noexcept
    : block(side.u3.transport, probe, side.ota),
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
// uses-cert: stamp GOLD 273B-FC0C-A000-64D0
FsSide::FsSide(const boot::IOtaState& update, U3Side& u3) noexcept
    : u3(u3), ota(update)
{
}

/// Without a look there is no probe, so nothing is built. A task that
/// cannot start is not retried: its heartbeat stays registered and silent.
// uses-cert: stamp GOLD 3C14-601A-1425-3DC9
void FsSide::start(Link& link, const boot::IRunCondition& run)
{
    if (!u3.found) {
        return;
    }
    const storage::U3Probe& probe = u3.found->probe;
    stack.emplace(*this, probe, link, run);
    u3.watch.watchVolume(stack->core.service);
    stack->core.service.start(probe);
    // The first step mounts here, on the boot task, before the audio.
    static_cast<void>(stack->core.service.step());
    static_cast<void>(stack->runner.task.start());
}

/// A step that fails is tried again at a later one, as FsService decides;
/// what failed is in the published state.
// uses-cert: stamp GOLD 076B-2798-5054-BF2B
void FsSide::tick(core::Instant<core::ms> /*now*/)
{
    if (stack) {
        static_cast<void>(stack->core.service.step());
    }
}

// uses-cert: stamp GOLD 58A7-D261-CBC2-CDD8
boot::SectionName FsHealthCard::name() const
{
    return boot::SectionName::fixed(storage_health::kSectionName);
}

// uses-cert: stamp GOLD 1E71-DF00-966D-DBD4
std::optional<boot::SectionValue> FsHealthCard::renderValue() const
{
    if (side_ == nullptr) {
        return std::nullopt;
    }
    return boot::sectionValueOrNone(
        storage_health::renderFsMember(side_->snapshot()));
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

/// U3 and the filesystem come after the power side and the audio: a read
/// of U3 or a mount never delays them.
// uses-cert: stamp GOLD 4761-81D0-B826-76EE
ServicesLoop::ServicesLoop(const ServicesLoopParts& parts,
                           const ListenSideParts& listen) noexcept
    : u3(parts.link),
      fs(parts.update, u3),
      listening(listen),
      work(stepList(
          {&parts.power, &parts.audio, &listening.starter, &u3, &fs}))
{
}

/// The look comes first: the filesystem is built over what it found.
// uses-cert: stamp GOLD 0D4A-B42B-FCE7-9C77
void ServicesLoop::start(Link& link, const boot::IRunCondition& run)
{
    u3.start(link.clock);
    fs.start(link, run);
}

}  // namespace firmware
