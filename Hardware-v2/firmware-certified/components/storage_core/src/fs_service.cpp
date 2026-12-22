// uses-cert: stamp-file GOLD 72B5-426C-206C-C21C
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

}  // namespace

// uses-cert: stamp GOLD 5D70-7770-4951-C996
void FsService::start(const U3Probe& probe)
{
    const std::lock_guard hold{lock_};
    probe_ = probe;
}

// uses-cert: stamp GOLD BB0F-C421-A8D5-4978
platform::PlatformStatus FsService::step()
{
    if (parts_.ota.activity() == OtaActivity::Running) {
        return {};
    }
    const std::lock_guard hold{lock_};
    return probe_ ? mountProbed() : formatRequested();
}

// uses-cert: stamp GOLD 6AD2-95E4-E99E-710A
std::expected<void, FsRequestError> FsService::requestFormat(
    const platform::ExplicitCommand& command)
{
    if (const auto why = refusal(command)) {
        return std::unexpected{*why};
    }
    return slot_.put(command);
}

// uses-cert: stamp GOLD 2FB0-5E32-36B9-0AA9
std::optional<FsRequestError> FsService::refusal(
    const platform::ExplicitCommand& command) const
{
    if (!platform::isPersonCommand(command.source())) {
        return FsRequestError::NotAPerson;
    }
    if (parts_.ota.activity() == OtaActivity::Running) {
        return FsRequestError::OtaInProgress;
    }
    const FsSnapshot now = box_.read();
    if (now.state == FsState::Mounted) {
        return FsRequestError::VolumeMounted;
    }
    if (now.state == FsState::Starting ||
        now.diag.target == FsTarget::None) {
        return FsRequestError::NoTarget;
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD B198-FB94-FF1A-4938
platform::PlatformStatus FsService::mountProbed()
{
    const platform::PlatformStatus mounted = parts_.mount.mountFor(*probe_);
    probe_.reset();
    publish();
    if (mounted && !parts_.io.removeLeftovers()) {
        return std::unexpected{platform::PlatformError::Driver};
    }
    return mounted;
}

// uses-cert: stamp GOLD FE0F-209F-554A-7220
platform::PlatformStatus FsService::formatRequested()
{
    const auto command = slot_.waiting();
    if (!command) {
        return {};
    }
    slot_.begin();
    FsSnapshot running = box_.read();
    running.state = FsState::Formatting;
    box_.publish(running);
    const platform::PlatformStatus done =
        parts_.mount.formatOnCommand(*command);
    publish();
    slot_.done();
    return done;
}

// uses-cert: stamp GOLD BEC4-351B-C8F4-4917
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

// uses-cert: stamp GOLD 1DDD-3002-FCC0-8858
std::expected<ReplaceOutcome, FsFileError> FsService::replace(
    const FileName& name, std::span<const std::uint8_t> data)
{
    if (slot_.activity() == FormatActivity::Running) {
        return notMounted();
    }
    const std::lock_guard hold{lock_};
    const auto done = parts_.files.replace(name, data);
    if (done == ReplaceOutcome::Written) {
        publish();
    }
    return done;
}

// uses-cert: stamp GOLD C582-71CB-D501-1D46
std::expected<core::Size<core::bytes>, FsFileError> FsService::read(
    const FileName& name, std::span<std::uint8_t> out) const
{
    if (slot_.activity() == FormatActivity::Running) {
        return notMounted();
    }
    const std::lock_guard hold{lock_};
    return parts_.files.read(name, out);
}

// uses-cert: stamp GOLD 0A1F-DD62-3FC3-0143
std::expected<void, FsFileError> FsService::remove(const FileName& name)
{
    if (slot_.activity() == FormatActivity::Running) {
        return notMounted();
    }
    const std::lock_guard hold{lock_};
    const auto done = parts_.files.remove(name);
    if (done) {
        publish();
    }
    return done;
}

}  // namespace storage
