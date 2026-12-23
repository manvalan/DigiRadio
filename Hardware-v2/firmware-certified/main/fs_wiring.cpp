// uses-cert: stamp-file GOLD BB4E-41B9-DE23-83D8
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

/// The host of U3 is SPI3; the look releases its pads before opening it.
// uses-cert: stamp GOLD 2BA5-BC7D-AB6B-F906
FsBus::FsBus() noexcept
    : spi(platform::SpiHostId::ExtFlash), look({spi, pads, yield, clock})
{
}

/// The files live in the directory of the slides.
// uses-cert: stamp GOLD B706-E8B8-585D-69B9
FsFlash::FsFlash() : io(storage_shell::kSlidesPath) {}

/// The update state is the one the Wi-Fi roaming reads.
// uses-cert: stamp GOLD 467E-A748-90E2-AFFA
FsSignals::FsSignals(Link& link, const boot::IOtaState& update) noexcept
    : heart(link.monitor, link.clock), ota(update)
{
}

/// The volume beats and yields between the erased blocks of a format.
// uses-cert: stamp GOLD 029A-886C-7BA7-AD16
FsCore::FsCore(FsSide& side, const storage::U3Probe& probe) noexcept
    : volume({side.flash.attach, side.flash.calls, side.bus.yield,
              side.signals.ota, side.signals.heart},
             probe),
      mount(volume),
      files(side.flash.io, volume),
      service({.mount = mount,
               .files = files,
               .volume = volume,
               .io = side.flash.io,
               .ota = side.signals.ota,
               .jobs = side.signals.queue})
{
}

/// The watch publishes on the check of the side.
// uses-cert: stamp GOLD 785D-C05A-46E8-AF42
FsWatch::FsWatch(FsSide& side, const FsCore& core) noexcept
    : identity(side.flash.api, core.volume),
      watch(side.check, core.service, identity)
{
}

/// The task beats in the monitor of the link, under the Fs identity.
// uses-cert: stamp GOLD 8FA6-E983-8E9F-791D
FsRunner::FsRunner(FsSignals& signals, FsCore& core, Link& link,
                   const boot::IRunCondition& run) noexcept
    : worker(signals.queue, core.service),
      task(link.tasks,
           boot_shell::PeriodicParts{worker, link.monitor, link.clock,
                                     link.delay, run},
           storage_shell::fsTaskPlan())
{
}

/// Built in the order the parts depend on each other.
// uses-cert: stamp GOLD 9BBF-678C-ABF4-D8D3
FsStack::FsStack(FsSide& side, const storage::U3Probe& probe, Link& link,
                 const boot::IRunCondition& run) noexcept
    : core(side, probe),
      watch(side, core),
      runner(side.signals, core, link, run)
{
}

/// Nothing here talks to U3.
// uses-cert: stamp GOLD 0FD1-BC4A-CAE9-F07F
FsSide::FsSide(Link& link, const boot::IOtaState& update) noexcept
    : signals(link, update)
{
}

/// The service is published only after the probe is recorded. A task that
/// cannot start is not retried: its heartbeat stays registered and silent.
// uses-cert: stamp GOLD 6E9E-2306-CF07-4B2E
void FsSide::start(Link& link, const boot::IRunCondition& run)
{
    const storage::U3Look& found = bus.look.look();
    stack.emplace(*this, found.probe, link, run);
    stack->watch.watch.booted(found, link.clock.now());
    stack->core.service.start(found.probe);
    published.store(&stack->core.service);
    static_cast<void>(stack->runner.task.start());
}

/// A step that fails is tried again at a later one, as FsService decides;
/// what failed is in the published state.
// uses-cert: stamp GOLD FACD-1C0B-4507-1B00
void FsSide::tick(core::Instant<core::ms> now)
{
    if (!stack) {
        return;
    }
    static_cast<void>(stack->core.service.step());
    stack->watch.watch.tick(now);
}

// uses-cert: stamp GOLD FD86-C4E4-6EC8-326B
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

// uses-cert: stamp GOLD 4716-861D-D00B-ADE3
std::optional<boot::SectionValue> FsHealthCard::renderValue() const
{
    if (side_ == nullptr) {
        return std::nullopt;
    }
    return boot::sectionValueOrNone(
        storage_health::renderFsMember(side_->snapshot()));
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

/// The filesystem comes last: a mount never delays the power side.
// uses-cert: stamp GOLD A669-C7EE-D273-CDEA
ServicesLoop::ServicesLoop(Link& link, const boot::IOtaState& update,
                           core::IPeriodic& power,
                           core::IPeriodic& audio) noexcept
    : fs(link, update),
      // The steps in the order they run: a new step is one more entry here.
      work(stepList({&power, &audio, &fs}))
{
}

}  // namespace firmware
