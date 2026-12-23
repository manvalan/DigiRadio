// uses-cert: stamp-file GOLD 9EF0-FB1A-24AE-8FAA
/// @file
/// Composition of the filesystem (filesystem.md 4) and of the services loop.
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
// uses-cert: stamp GOLD F398-C12A-77EF-CC11
boot::PeriodicList stepList(core::IPeriodic* const (&steps)[N])
{
    static_assert(N <= boot::kMaxPeriodicJobs, "too many service steps");
    return *boot::PeriodicList::make(steps);
}

}  // namespace

/// The files live in the directory of the slides.
// uses-cert: stamp GOLD 033E-C4EA-108E-A983
FsFlash::FsFlash() : io(storage_shell::kSlidesPath) {}

/// The update state is the one the Wi-Fi roaming reads.
// uses-cert: stamp GOLD 467E-A748-90E2-AFFA
FsSignals::FsSignals(Link& link, const boot::IOtaState& update) noexcept
    : heart(link.monitor, link.clock), ota(update)
{
}

/// The silence of the fs task is read in the monitor where it beats.
// uses-cert: stamp GOLD D5E6-DFD5-77CF-B8A5
FsGauges::FsGauges(const boot::HeartbeatMonitor& monitor,
                   const storage::IClock& clock) noexcept
    : timing(clock), tasks(monitor, {fsTask, services})
{
}

/// The volume beats and yields between the erased blocks of a format.
// uses-cert: stamp GOLD 894A-6BCB-C129-82AF
FsCore::FsCore(FsSide& side, const storage::U3Probe& probe) noexcept
    : volume({side.u3.flash.attach, side.flash.calls, side.u3.bus.yield,
              side.signals.ota, side.signals.heart, side.gauges.timing},
             probe),
      mount(volume),
      files(side.flash.io, volume),
      service({.mount = mount,
               .files = files,
               .volume = volume,
               .io = side.flash.io,
               .ota = side.signals.ota,
               .jobs = side.signals.queue,
               .timing = side.gauges.timing})
{
}

/// The task beats in the monitor of the link, under the Fs identity.
// uses-cert: stamp GOLD 3E31-CCC8-B9CC-C64D
FsRunner::FsRunner(FsSide& side, FsCore& core, Link& link,
                   const boot::IRunCondition& run) noexcept
    : worker(side.signals.queue, core.service),
      sampled(worker, side.gauges.fsTask, side.gauges.stack),
      task(link.tasks,
           boot_shell::PeriodicParts{sampled, link.monitor, link.clock,
                                     link.delay, run},
           storage_shell::fsTaskPlan())
{
}

/// Built in the order the parts depend on each other.
// uses-cert: stamp GOLD 6C5F-D956-0044-78E6
FsStack::FsStack(FsSide& side, const storage::U3Probe& probe, Link& link,
                 const boot::IRunCondition& run) noexcept
    : core(side, probe),
      runner(side, core, link, run)
{
}

/// Nothing here talks to U3.
// uses-cert: stamp GOLD CD20-B55A-66F2-DDA2
FsSide::FsSide(Link& link, const boot::IOtaState& update,
               U3Side& u3) noexcept
    : u3(u3), signals(link, update), gauges(link.monitor, u3.bus.clock)
{
}

/// The look was taken by U3Side::start(): this one touches nothing. The
/// service is published only after the probe is recorded. A task that
/// cannot start is not retried: its heartbeat stays registered and silent.
// uses-cert: stamp GOLD 34E5-EC36-3C93-9D42
void FsSide::start(Link& link, const boot::IRunCondition& run)
{
    const storage::U3Look& found = u3.bus.look.look();
    stack.emplace(*this, found.probe, link, run);
    u3.flash.activity.bind(stack->core.volume);
    u3.watch.watchVolume(stack->core.service);
    stack->core.service.start(found.probe);
    published.store(&stack->core.service);
    static_cast<void>(stack->runner.task.start());
}

/// A step that fails is tried again at a later one, as FsService decides;
/// what failed is in the published state.
// uses-cert: stamp GOLD 6A87-FDC4-5D61-A69A
void FsSide::tick(core::Instant<core::ms> /*now*/)
{
    if (stack) {
        static_cast<void>(stack->core.service.step());
    }
    // The services task mounts: its stack is sampled where it runs.
    gauges.services.sample(gauges.stack);
}

// uses-cert: stamp GOLD 3907-0800-EF56-081D
storage::FsSnapshot FsSide::snapshot() const
{
    const storage::FsService* service = published.load();
    return service != nullptr ? service->snapshot() : storage::FsSnapshot{};
}

// uses-cert: stamp GOLD 490C-B003-9F01-0F02
boot::SectionName FsHealthCard::name() const
{
    return boot::SectionName::fixed(storage_health::kSectionName);
}

// uses-cert: stamp GOLD F875-91B7-2278-D843
std::optional<boot::SectionValue> FsHealthCard::renderValue() const
{
    if (side_ == nullptr) {
        return std::nullopt;
    }
    return boot::sectionValueOrNone(
        storage_health::renderFsMember(side_->snapshot(),
                                       side_->gauges.tasks.read()));
}

std::expected<api::DiagReport, api::PortFailure>
// uses-cert: stamp GOLD 58D4-2E33-7398-9FF3
FsDiagEntry::diagnostics() const
{
    auto report = board_.diagnostics();
    if (report) {
        report->checks.push_back(
            storage_health::fsDiagOf(side_.snapshot()));
    }
    return report;
}

/// U3 and the filesystem come last: a read of U3 or a mount never delays
/// the power side.
// uses-cert: stamp GOLD D1DE-1140-4148-E47B
ServicesLoop::ServicesLoop(Link& link, const boot::IOtaState& update,
                           core::IPeriodic& power,
                           core::IPeriodic& audio) noexcept
    : fs(link, update, u3),
      // The steps in the order they run: a new step is one more entry here.
      work(stepList({&power, &audio, &u3, &fs}))
{
}

}  // namespace firmware
