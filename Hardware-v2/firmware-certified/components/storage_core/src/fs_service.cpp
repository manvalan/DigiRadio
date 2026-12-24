// uses-cert: stamp-file GOLD 16A2-1852-38CF-7D10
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

/// The refusal of a file call while a format runs.
// uses-cert: stamp GOLD 3BED-C398-86C1-C6DC
std::unexpected<FsFileError> notMounted() noexcept
{
    return std::unexpected{FsFileError::NotMounted};
}

/// Publishes that a format of the volume of the mount runs.
// uses-cert: stamp GOLD D9BD-0F54-6C8A-C902
void publishFormatting(SnapshotBox& box, const FsMount& mount)
{
    FsSnapshot running = box.read();
    running.state = FsState::Formatting;
    running.diag = mount.diag();
    box.publish(running);
}

/// Runs the format of the job on the mount. Formatting is published, so
/// no other task touches the mount meanwhile.
// uses-cert: stamp GOLD 3EBC-CABB-B66E-E9D7
platform::PlatformStatus formatted(FsMount& mount, FormatSlot& slot,
                                   FsJob job)
{
    if (job == FsJob::FormatBlank) {
        return mount.formatBlank();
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

/// Why a request cannot be kept, if it cannot.
// uses-cert: stamp GOLD A525-39DA-B844-2CE6
std::optional<FsRequestError> refusal(
    const platform::ExplicitCommand& command, const IOtaState& ota,
    const FsSnapshot& now)
{
    if (!platform::isPersonCommand(command.source())) {
        return FsRequestError::NotAPerson;
    }
    if (ota.activity() == OtaActivity::Running) {
        return FsRequestError::OtaInProgress;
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

}  // namespace

// uses-cert: stamp GOLD 4E0D-3A84-24BA-B889
void FsService::start(const U3Probe& probe)
{
    const auto hold = parts_.access.hold();
    probe_ = probe;
}

// uses-cert: stamp GOLD 60FF-E6FE-B673-DE45
platform::PlatformStatus FsService::step()
{
    if (parts_.ota.activity() == OtaActivity::Running) {
        return {};
    }
    const auto hold = parts_.access.hold();
    if (parts_.access.formatting()) {
        return {};
    }
    if (probe_) {
        return mountProbed();
    }
    return slot_.waiting() ? handOver(FsJob::FormatCommanded)
                           : platform::PlatformStatus{};
}

// uses-cert: stamp GOLD 87B5-E67A-D301-40C0
platform::PlatformStatus FsService::runFormat(FsJob job)
{
    // Without the lock: an erase must make no other task wait.
    const platform::PlatformStatus done =
        formatted(parts_.mount, slot_, job);
    const auto hold = parts_.access.hold();
    publish();
    return cleared(parts_.io, parts_.access.box(), done);
}

// uses-cert: stamp GOLD ADA0-FF3B-F1D0-8702
std::expected<void, FsRequestError> FsService::requestFormat(
    const platform::ExplicitCommand& command)
{
    const FsSnapshot now = parts_.access.box().read();
    if (const auto why = refusal(command, parts_.ota, now)) {
        return std::unexpected{*why};
    }
    return slot_.put(command);
}

// uses-cert: stamp GOLD A2AF-C2A2-DBBE-F63C
platform::PlatformStatus FsService::mountProbed()
{
    const platform::PlatformStatus mounted = parts_.mount.mountFor(*probe_);
    if (mounted || !parts_.mount.blankToFormat()) {
        probe_.reset();
        publish();
        return cleared(parts_.io, parts_.access.box(), mounted);
    }
    // An update that started meanwhile: the probe is kept for a later step.
    if (parts_.ota.activity() == OtaActivity::Running) {
        return {};
    }
    const platform::PlatformStatus handed = handOver(FsJob::FormatBlank);
    if (handed) {
        probe_.reset();
    }
    return handed;
}

// uses-cert: stamp GOLD E9AD-DAB7-9105-466A
platform::PlatformStatus FsService::handOver(FsJob job)
{
    // Before the push: the fs task publishes the result after it.
    publishFormatting(parts_.access.box(), parts_.mount);
    const platform::PlatformStatus pushed = parts_.jobs.push(job);
    if (!pushed) {
        publish();
    }
    return pushed;
}

// uses-cert: stamp GOLD 0F72-61E8-9995-E2CC
void FsService::publish()
{
    FsSnapshot now;
    now.diag = parts_.mount.diag();
    now.state = phaseOf(now.diag);
    if (const auto usage = parts_.volume.usage()) {
        now.usage = *usage;
    }
    parts_.access.box().publish(now);
}

// uses-cert: stamp GOLD 99BD-25DB-D815-A046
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

// uses-cert: stamp GOLD E001-0A6F-289B-B178
std::expected<core::Size<core::bytes>, FsFileError> FsService::read(
    const FileName& name, std::span<std::uint8_t> out) const
{
    const auto hold = parts_.access.hold();
    if (parts_.access.formatting()) {
        return notMounted();
    }
    return parts_.access.noted(parts_.files.read(name, out));
}

// uses-cert: stamp GOLD 4A31-3BBC-CF0C-D210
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
