// uses-cert: stamp-file GOLD 7EBC-D3C9-98EB-EDFC
/// @file
/// Steps, requests and file calls of the filesystem service.
#include "storage/fs_service.hpp"

namespace storage {
namespace {

/// Phase that goes with the diagnostic of the mount.
// uses-cert: stamp GOLD C8B2-542A-5206-75A4
FsState phaseOf(const FsDiag& diag) noexcept
{
    if (diag.reason == FsReason::NotRun) {
        return FsState::Starting;
    }
    return diag.verdict == Verdict::Pass ? FsState::Mounted
                                         : FsState::Unavailable;
}

/// The diagnostic of the mount as the others see it: a part whose format
/// waits did not fail, it waits, blank or with a format that was cut.
// uses-cert: stamp GOLD B038-D2E6-65A9-F05F
FsDiag published(FsDiag diag,
                 const std::optional<FsReason>& waiting) noexcept
{
    if (waiting && diag.reason == FsReason::MountFailed) {
        diag.reason = *waiting;
    }
    return diag;
}

/// The refusal of a file call while a format runs.
// uses-cert: stamp GOLD 3BED-C398-86C1-C6DC
std::unexpected<FsFileError> notMounted() noexcept
{
    return std::unexpected{FsFileError::NotMounted};
}

/// Publishes that a format runs, with the diagnostic the others see: a
/// format that resumes keeps the name of its wait.
// uses-cert: stamp GOLD E75B-99EC-5303-3DD0
void publishFormatting(SnapshotBox& box, FsDiag diag)
{
    FsSnapshot running = box.read();
    running.state = FsState::Formatting;
    running.diag = diag;
    box.publish(running);
}

/// Runs the format of the job on the mount. Formatting is published, so
/// no other task touches the mount meanwhile.
// uses-cert: stamp GOLD DA4F-BE88-F574-C084
platform::PlatformStatus formatted(FsMount& mount, FormatSlot& slot,
                                   FsJob job)
{
    if (job == FsJob::FormatBlank) {
        return mount.formatUnattended();
    }
    const auto command = slot.waiting();
    if (!command) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    slot.begin();
    const platform::PlatformStatus done = mount.formatOnCommand(*command);
    slot.done();
    return done;
}

/// Why the update or the power refuse a person's format, if they do. An
/// image on trial does not: a person may format then.
// uses-cert: stamp GOLD 5D44-C656-1F5C-2C4E
std::optional<FsRequestError> guardRefusal(const FsGuards& guards)
{
    if (guards.ota.activity() == OtaActivity::Running) {
        return FsRequestError::OtaInProgress;
    }
    if (guards.window.now() == FormatHold::LowPower) {
        return FsRequestError::BatteryLow;
    }
    return std::nullopt;
}

/// Why a request cannot be kept, if it cannot.
// uses-cert: stamp GOLD 6800-D18C-4827-695D
std::optional<FsRequestError> refusal(
    const platform::ExplicitCommand& command, const FsGuards& guards,
    const FsSnapshot& now)
{
    if (!platform::isPersonCommand(command.source())) {
        return FsRequestError::NotAPerson;
    }
    if (const auto why = guardRefusal(guards)) {
        return why;
    }
    if (now.state == FsState::Formatting) {
        return FsRequestError::AlreadyRunning;
    }
    if (now.state == FsState::Mounted) {
        return FsRequestError::VolumeMounted;
    }
    if (now.state == FsState::Starting ||
        now.diag.target == FsTarget::None) {
        return FsRequestError::NoTarget;
    }
    return std::nullopt;
}

/// The status of a mount, or Driver, with the volume marked, when the
/// leftovers of a mounted volume cannot be removed.
// uses-cert: stamp GOLD DE12-BCA3-9028-9FF7
platform::PlatformStatus cleared(IFileIo& io, SnapshotBox& box,
                                 const platform::PlatformStatus& mounted)
{
    if (mounted && !io.removeLeftovers()) {
        box.markIoFailed();
        return std::unexpected{platform::PlatformError::Driver};
    }
    return mounted;
}

/// The format a step hands over, if any: a person's first, then the one a
/// blank part waits for, once no update, low battery or trial holds it.
// uses-cert: stamp GOLD 2DD2-F229-36F0-6094
std::optional<FsJob> nextFormat(const FormatSlot& slot,
                                const std::optional<FsReason>& waiting,
                                const FsGuards& guards)
{
    if (slot.waiting()) {
        return FsJob::FormatCommanded;
    }
    if (waiting && guards.ota.activity() == OtaActivity::Idle &&
        guards.window.now() == FormatHold::None) {
        return FsJob::FormatBlank;
    }
    return std::nullopt;
}

}  // namespace

// uses-cert: stamp GOLD 84BA-CFD5-DBEC-102E
void FsService::start(const U3Probe& probe)
{
    const auto hold = parts_.access.hold();
    probe_ = probe;
}

// uses-cert: stamp GOLD F514-BD70-8F06-C50A
platform::PlatformStatus FsService::step()
{
    if (parts_.guards.ota.activity() == OtaActivity::Running) {
        return {};
    }
    const auto hold = parts_.access.hold();
    if (parts_.access.formatting()) {
        return {};
    }
    if (probe_) {
        const platform::PlatformStatus mounted = mountProbed();
        if (!blank_) {
            return mounted;
        }
    }
    return handOverNext();
}

// uses-cert: stamp GOLD 3082-435D-5820-5377
platform::PlatformStatus FsService::runFormat(
    FsJob job, core::Instant<core::ms> startedAt)
{
    parts_.access.box().noteFormatStart(startedAt);
    // Without the lock: an erase must make no other task wait.
    const platform::PlatformStatus done =
        formatted(parts_.mount, slot_, job);
    if (!done) {
        parts_.access.box().noteFormatError(done.error());
    }
    const auto hold = parts_.access.hold();
    publish();
    return cleared(parts_.io, parts_.access.box(), done);
}

// uses-cert: stamp GOLD 1384-58B8-12E1-37C9
std::expected<void, FsRequestError> FsService::requestFormat(
    const platform::ExplicitCommand& command)
{
    const FsSnapshot now = parts_.access.box().read();
    if (const auto why = refusal(command, parts_.guards, now)) {
        return std::unexpected{*why};
    }
    return slot_.put(command);
}

// uses-cert: stamp GOLD 7401-E719-0D1E-0002
platform::PlatformStatus FsService::mountProbed()
{
    const platform::PlatformStatus mounted = parts_.mount.mountFor(*probe_);
    probe_.reset();
    if (!mounted) {
        blank_ = parts_.mount.unattendedReason();
    }
    publish();
    // A blank part waits for its format: the step asks the window now.
    return blank_ ? platform::PlatformStatus{}
                       : cleared(parts_.io, parts_.access.box(), mounted);
}

// uses-cert: stamp GOLD 4A68-D147-5CF9-B4CD
platform::PlatformStatus FsService::handOverNext()
{
    const std::optional<FsJob> job = nextFormat(slot_, blank_, parts_.guards);
    if (!job) {
        return {};
    }
    // Before the push: the fs task publishes the result after it.
    publishFormatting(parts_.access.box(),
                      published(parts_.mount.diag(), blank_));
    const platform::PlatformStatus pushed = parts_.jobs.push(*job);
    if (!pushed) {
        publish();
        return pushed;
    }
    // A handed format, a person's too, ends the wait of a blank part.
    blank_.reset();
    return pushed;
}

// uses-cert: stamp GOLD 8EC8-5CE4-2036-3F27
void FsService::publish()
{
    FsSnapshot now;
    now.diag = published(parts_.mount.diag(), blank_);
    now.state = phaseOf(now.diag);
    if (const auto usage = parts_.volume.usage()) {
        now.usage = *usage;
    }
    parts_.access.box().publish(now);
}

// uses-cert: stamp GOLD 1B5E-BDCC-2B1A-DA20
std::expected<ReplaceOutcome, FsFileError> FsService::replace(
    const FileName& name, std::span<const std::uint8_t> data)
{
    const auto hold = parts_.access.hold();
    if (parts_.access.formatting()) {
        return notMounted();
    }
    const auto done = parts_.access.noted(parts_.files.replace(name, data));
    if (done == ReplaceOutcome::Written) {
        publish();
    }
    return done;
}

// uses-cert: stamp GOLD 14F7-1D6A-7540-40BF
std::expected<core::Size<core::bytes>, FsFileError> FsService::read(
    const FileName& name, std::span<std::uint8_t> out) const
{
    const auto hold = parts_.access.hold();
    if (parts_.access.formatting()) {
        return notMounted();
    }
    return parts_.access.noted(parts_.files.read(name, out));
}

// uses-cert: stamp GOLD EE7A-A56E-7895-5360
std::expected<void, FsFileError> FsService::remove(const FileName& name)
{
    const auto hold = parts_.access.hold();
    if (parts_.access.formatting()) {
        return notMounted();
    }
    const auto done = parts_.access.noted(parts_.files.remove(name));
    if (done) {
        publish();
    }
    return done;
}

}  // namespace storage
