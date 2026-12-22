// uses-cert: stamp-file GOLD E77B-1F28-CDBB-FB48
/// @file
/// The last time of the SNTP client, shared between its task and the others.

#include "svc_shell/sntp_time_source.hpp"

#include "svc_shell/sntp_constants.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD 3876-8506-4937-C521
SntpTimeSource::SntpTimeSource(ISntpApi& api,
                               const core::IMonotonicClock& clock)
    : api_(api), clock_(clock)
{
}

// uses-cert: stamp GOLD D2F2-6684-A0F0-455D
std::expected<void, SntpError> SntpTimeSource::start()
{
    if (state() == SntpState::Running) {
        return {};
    }
    // No lock here: the client may call the listener while it starts.
    const auto started = api_.start(SntpSettings{kNtpServer}, *this);
    setState(started ? SntpState::Running : SntpState::Failed);
    return started;
}

// uses-cert: stamp GOLD FF1B-37AB-FD21-6C4B
std::optional<svc::TimeSample> SntpTimeSource::latest() const
{
    const std::scoped_lock lock(mutex_);
    return latest_;
}

// uses-cert: stamp GOLD 1464-F2BF-BFF1-0829
void SntpTimeSource::onTime(svc::UtcTime utc)
{
    const std::scoped_lock lock(mutex_);
    latest_ = svc::TimeSample{utc, clock_.now(), svc::TimeSource::Network};
}

// uses-cert: stamp GOLD 8050-813C-5DF5-3A17
void SntpTimeSource::onInvalidTime()
{
    const std::scoped_lock lock(mutex_);
    ++invalid_;
}

// uses-cert: stamp GOLD C1E0-A12E-BFC6-9D3D
SntpState SntpTimeSource::state() const
{
    const std::scoped_lock lock(mutex_);
    return state_;
}

// uses-cert: stamp GOLD AB3F-D79E-2E75-6894
std::uint32_t SntpTimeSource::invalidCount() const
{
    const std::scoped_lock lock(mutex_);
    return invalid_;
}

// uses-cert: stamp GOLD 8278-E3C3-D343-A581
void SntpTimeSource::setState(SntpState state)
{
    const std::scoped_lock lock(mutex_);
    state_ = state;
}

}  // namespace svc_shell
