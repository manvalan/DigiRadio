// uses-cert: stamp-file GOLD 51AC-D05F-AE1C-D0DA
/// @file
/// The last time of the SNTP client, shared between its task and the others.

#include "svc_shell/sntp_time_source.hpp"

#include "svc_shell/sntp_settings.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD 1339-55C6-4CD7-BE45
SntpTimeSource::SntpTimeSource(ISntpApi& api,
                               const core::IMonotonicClock& clock)
    : api_(api), clock_(clock)
{
}

// uses-cert: stamp GOLD BB4A-C4E9-C2C5-B32F
std::expected<void, SntpError> SntpTimeSource::start()
{
    if (state() == SntpState::Running) {
        return {};
    }
    const auto started = startClient();
    setState(started ? SntpState::Running : SntpState::Failed);
    return started;
}

// uses-cert: stamp GOLD 0B58-8FBF-CCEB-1CC3
std::expected<void, SntpError> SntpTimeSource::startClient()
{
    const auto settings = defaultSntpSettings();
    if (!settings) {
        return std::unexpected(SntpError::StartFailed);
    }
    // No lock here: the client may call the listener while it starts.
    return api_.start(*settings, *this);
}

// uses-cert: stamp GOLD EF0D-7183-8EAA-5A56
std::optional<svc::TimeSample> SntpTimeSource::latest() const
{
    const std::scoped_lock lock(mutex_);
    return latest_;
}

// uses-cert: stamp GOLD CA45-D1C0-DFB6-8643
void SntpTimeSource::onTime(svc::UtcTime utc)
{
    const std::scoped_lock lock(mutex_);
    latest_ = svc::TimeSample{utc, clock_.now(), svc::TimeSource::Network};
}

// uses-cert: stamp GOLD 76DD-5F43-18E9-6086
void SntpTimeSource::onInvalidTime()
{
    const std::scoped_lock lock(mutex_);
    ++invalid_;
}

// uses-cert: stamp GOLD 6F88-6167-EF87-70EB
SntpState SntpTimeSource::state() const
{
    const std::scoped_lock lock(mutex_);
    return state_;
}

// uses-cert: stamp GOLD 909D-3443-5293-954F
std::uint32_t SntpTimeSource::invalidCount() const
{
    const std::scoped_lock lock(mutex_);
    return invalid_;
}

// uses-cert: stamp GOLD 975D-4C18-117E-B75E
void SntpTimeSource::setState(SntpState state)
{
    const std::scoped_lock lock(mutex_);
    state_ = state;
}

}  // namespace svc_shell
