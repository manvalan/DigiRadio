// uses-cert: stamp-file GOLD D536-A16E-D1A7-CEB5
/// @file
/// Steps, requests and file calls of the filesystem service.
#include "storage/fs_service.hpp"

namespace storage {
namespace {

/// Phase that goes with the diagnostic of the mount.
// uses-cert: stamp GOLD 2E70-6DB8-1100-8F32
FsState phaseOf(const FsDiag& diag) noexcept
{
    if (diag.reason == FsReason::NotRun) {
        return FsState::Starting;
    }
    return diag.verdict == Verdict::Pass ? FsState::Mounted
                                         : FsState::Unavailable;
}

/// The refusal of a file call while a format runs.
// uses-cert: stamp GOLD E792-0A05-5D7D-C61E
std::unexpected<FsFileError> notMounted() noexcept
{
    return std::unexpected{FsFileError::NotMounted};
}

/// Publishes that a format of the volume of the mount runs.
// uses-cert: stamp GOLD 9F5D-16AB-4A7E-9026
void publishFormatting(SnapshotBox& box, const FsMount& mount)
{
    FsSnapshot running = box.read();
    running.state = FsState::Formatting;
    running.diag = mount.diag();
    box.publish(running);
}

/// Whether the files are out of reach because a format runs.
// uses-cert: stamp GOLD A96F-2576-E935-7847
bool formatting(const SnapshotBox& box)
{
    return box.read().state == FsState::Formatting;
}

/// Runs the format of the job on the mount. Formatting is published, so
/// no other task touches the mount meanwhile.
// uses-cert: stamp GOLD D71D-6FEB-AFEA-52D5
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
// uses-cert: stamp GOLD E6C2-17A8-9A8B-B253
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

/// Marks the volume when a file call failed on it.
template <typename Value>
// uses-cert: stamp GOLD 60A0-A95B-BF56-9D1B
std::expected<Value, FsFileError> noted(
    SnapshotBox& box, const std::expected<Value, FsFileError>& done)
{
    if (!done && done.error() == FsFileError::Io) {
        box.markIoFailed();
    }
    return done;
}

/// The status of a mount, or Driver, with the volume marked, when the
/// leftovers of a mounted volume cannot be removed.
// uses-cert: stamp GOLD 42F0-49E3-09D6-4775
platform::PlatformStatus cleared(IFileIo& io, SnapshotBox& box,
                                 const platform::PlatformStatus& mounted)
{
    if (mounted && !io.removeLeftovers()) {
        box.markIoFailed();
        return std::unexpected{platform::PlatformError::Driver};
    }
    return mounted;
}

/// Ends a format: clears the leftovers and takes the stretch after the last
/// erased block, the publication included.
// uses-cert: stamp GOLD 285B-6DF3-EFEE-13C7
platform::PlatformStatus settled(const FsService::Parts& parts,
                                 SnapshotBox& box,
                                 const platform::PlatformStatus& done)
{
    const platform::PlatformStatus status = cleared(parts.io, box, done);
    parts.timing.settled();
    return status;
}

}  // namespace

// uses-cert: stamp GOLD 872A-E06F-843B-4CEB
void FsService::start(const U3Probe& probe)
{
    const std::lock_guard hold{lock_};
    probe_ = probe;
}

// uses-cert: stamp GOLD 1CBD-5EE0-947E-2C19
platform::PlatformStatus FsService::step()
{
    if (parts_.ota.activity() == OtaActivity::Running) {
        return {};
    }
    const std::lock_guard hold{lock_};
    if (formatting(box_)) {
        return {};
    }
    if (probe_) {
        return mountProbed();
    }
    return slot_.waiting() ? handOver(FsJob::FormatCommanded)
                           : platform::PlatformStatus{};
}

// uses-cert: stamp GOLD BA74-3BF2-359D-6EB4
platform::PlatformStatus FsService::runFormat(FsJob job)
{
    // Without the lock: an erase must make no other task wait.
    const platform::PlatformStatus done =
        formatted(parts_.mount, slot_, job);
    const std::lock_guard hold{lock_};
    publish();
    return settled(parts_, box_, done);
}

// uses-cert: stamp GOLD FBED-5830-6506-6227
FsSnapshot FsService::snapshot() const
{
    FsSnapshot now = box_.read();
    now.timings = parts_.timing.read();
    return now;
}

// uses-cert: stamp GOLD 8CAD-07D3-6ADE-31DF
std::expected<void, FsRequestError> FsService::requestFormat(
    const platform::ExplicitCommand& command)
{
    if (const auto why = refusal(command, parts_.ota, box_.read())) {
        return std::unexpected{*why};
    }
    return slot_.put(command);
}

// uses-cert: stamp GOLD F03F-953E-BA0B-7FC4
platform::PlatformStatus FsService::mountProbed()
{
    const platform::PlatformStatus mounted = parts_.mount.mountFor(*probe_);
    if (mounted || !parts_.mount.blankToFormat()) {
        probe_.reset();
        publish();
        return cleared(parts_.io, box_, mounted);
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

// uses-cert: stamp GOLD 903F-8349-ABAD-146B
platform::PlatformStatus FsService::handOver(FsJob job)
{
    // Before the push: the fs task publishes the result after it.
    publishFormatting(box_, parts_.mount);
    const platform::PlatformStatus pushed = parts_.jobs.push(job);
    if (!pushed) {
        publish();
    }
    return pushed;
}

// uses-cert: stamp GOLD F18D-BEB6-5774-84D1
void FsService::publish()
{
    FsSnapshot now;
    now.diag = parts_.mount.diag();
    now.state = phaseOf(now.diag);
    if (const auto usage = parts_.volume.usage()) {
        now.usage = *usage;
    }
    box_.publish(now);
}

// uses-cert: stamp GOLD 6A8B-52A2-EC60-2C58
std::expected<ReplaceOutcome, FsFileError> FsService::replace(
    const FileName& name, std::span<const std::uint8_t> data)
{
    const std::lock_guard hold{lock_};
    if (formatting(box_)) {
        return notMounted();
    }
    const auto done = noted(box_, parts_.files.replace(name, data));
    if (done == ReplaceOutcome::Written) {
        publish();
    }
    return done;
}

// uses-cert: stamp GOLD 53C1-F6B5-30C1-D799
std::expected<core::Size<core::bytes>, FsFileError> FsService::read(
    const FileName& name, std::span<std::uint8_t> out) const
{
    const std::lock_guard hold{lock_};
    if (formatting(box_)) {
        return notMounted();
    }
    return noted(box_, parts_.files.read(name, out));
}

// uses-cert: stamp GOLD 7F91-1D3F-05F7-C69F
std::expected<void, FsFileError> FsService::remove(const FileName& name)
{
    const std::lock_guard hold{lock_};
    if (formatting(box_)) {
        return notMounted();
    }
    const auto done = noted(box_, parts_.files.remove(name));
    if (done) {
        publish();
    }
    return done;
}

}  // namespace storage
