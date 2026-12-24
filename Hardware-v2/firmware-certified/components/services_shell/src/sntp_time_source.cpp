// uses-cert: stamp-file GOLD 984D-6296-5C0F-94C1
/// @file
/// The last time of the SNTP client, shared between its task and the others.

#include "svc_shell/sntp_time_source.hpp"

#include "svc_shell/sntp_settings.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD B0C3-0CB6-2EAC-4C33
SntpTimeSource::SntpTimeSource(ISntpApi& api,
                               const core::IMonotonicClock& clock)
    : api_(api), clock_(clock)
{
}

// uses-cert: stamp GOLD DECE-F5E7-4A93-8F4F
std::expected<void, SntpError> SntpTimeSource::start()
{
    if (state() == SntpState::Running) {
        return {};
    }
    const auto started = startClient();
    setState(started ? SntpState::Running : SntpState::Failed);
    return started;
}

// uses-cert: stamp GOLD 40CB-4F25-6F59-2CC2
std::expected<void, SntpError> SntpTimeSource::startClient()
{
    const auto settings = defaultSntpSettings();
    if (!settings) {
        return std::unexpected(SntpError::StartFailed);
    }
    // No lock here: the client may call the listener while it starts.
    return api_.start(*settings, *this);
}

// uses-cert: stamp GOLD C1CC-3E0A-195C-F600
std::optional<svc::TimeSample> SntpTimeSource::latest() const
{
    const std::scoped_lock lock(mutex_);
    return latest_;
}

// uses-cert: stamp GOLD EEC2-4C94-1D00-42F6
void SntpTimeSource::onTime(svc::UtcTime utc)
{
    const std::scoped_lock lock(mutex_);
    latest_ = svc::TimeSample{utc, clock_.now(), svc::TimeSource::Network};
}

// uses-cert: stamp GOLD 2C05-A2F6-AE13-3E2A
void SntpTimeSource::onInvalidTime()
{
    const std::scoped_lock lock(mutex_);
    ++invalid_;
}

// uses-cert: stamp GOLD 1030-77F3-9619-2DB1
SntpState SntpTimeSource::state() const
{
    const std::scoped_lock lock(mutex_);
    return state_;
}

// uses-cert: stamp GOLD DD95-44C3-E156-5287
std::uint32_t SntpTimeSource::invalidCount() const
{
    const std::scoped_lock lock(mutex_);
    return invalid_;
}

// uses-cert: stamp GOLD 1B0D-09FD-1268-8C4D
void SntpTimeSource::setState(SntpState state)
{
    const std::scoped_lock lock(mutex_);
    state_ = state;
}

}  // namespace svc_shell
