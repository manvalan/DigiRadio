// uses-cert: stamp-file GOLD 8CAD-BF0A-93CA-AA3B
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

}  // namespace

// uses-cert: stamp GOLD AF7C-56C0-7183-966B
void FsService::start(const U3Probe& probe)
{
    const std::lock_guard hold{lock_};
    probe_ = probe;
}

// uses-cert: stamp GOLD 67EC-BE54-AC1F-F8EA
platform::PlatformStatus FsService::step()
{
    if (parts_.ota.activity() == OtaActivity::Running) {
        return {};
    }
    const std::lock_guard hold{lock_};
    return probe_ ? mountProbed() : formatRequested();
}

// uses-cert: stamp GOLD 1DFE-BEA2-3D00-2443
std::expected<void, FsRequestError> FsService::requestFormat(
    const platform::ExplicitCommand& command)
{
    if (const auto why = refusal(command, parts_.ota, box_.read())) {
        return std::unexpected{*why};
    }
    return slot_.put(command);
}

// uses-cert: stamp GOLD 6BA1-DB13-88C0-BD64
platform::PlatformStatus FsService::mountProbed()
{
    const platform::PlatformStatus mounted = parts_.mount.mountFor(*probe_);
    if (!mounted && parts_.mount.blankToFormat()) {
        return formatBlank();
    }
    probe_.reset();
    publish();
    return cleared(parts_.io, box_, mounted);
}

// uses-cert: stamp GOLD DFCB-D6B9-D19A-A03A
platform::PlatformStatus FsService::formatBlank()
{
    if (parts_.ota.activity() == OtaActivity::Running) {
        return {};
    }
    probe_.reset();
    publishFormatting(box_, parts_.mount);
    const platform::PlatformStatus done = parts_.mount.formatBlank();
    publish();
    return cleared(parts_.io, box_, done);
}

// uses-cert: stamp GOLD F16D-14FA-0DDB-4437
platform::PlatformStatus FsService::formatRequested()
{
    const auto command = slot_.waiting();
    if (!command) {
        return {};
    }
    slot_.begin();
    publishFormatting(box_, parts_.mount);
    const platform::PlatformStatus done =
        parts_.mount.formatOnCommand(*command);
    publish();
    slot_.done();
    return done;
}

// uses-cert: stamp GOLD D5FA-FFCF-3E49-2343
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

// uses-cert: stamp GOLD B5B9-8B14-E08C-F237
std::expected<ReplaceOutcome, FsFileError> FsService::replace(
    const FileName& name, std::span<const std::uint8_t> data)
{
    if (formatting(box_)) {
        return notMounted();
    }
    const std::lock_guard hold{lock_};
    const auto done = noted(box_, parts_.files.replace(name, data));
    if (done == ReplaceOutcome::Written) {
        publish();
    }
    return done;
}

// uses-cert: stamp GOLD 8077-F93F-151E-5778
std::expected<core::Size<core::bytes>, FsFileError> FsService::read(
    const FileName& name, std::span<std::uint8_t> out) const
{
    if (formatting(box_)) {
        return notMounted();
    }
    const std::lock_guard hold{lock_};
    return noted(box_, parts_.files.read(name, out));
}

// uses-cert: stamp GOLD 1E6B-CBF9-256D-E375
std::expected<void, FsFileError> FsService::remove(const FileName& name)
{
    if (formatting(box_)) {
        return notMounted();
    }
    const std::lock_guard hold{lock_};
    const auto done = noted(box_, parts_.files.remove(name));
    if (done) {
        publish();
    }
    return done;
}

}  // namespace storage
