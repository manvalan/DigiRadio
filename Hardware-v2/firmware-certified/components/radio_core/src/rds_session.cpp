// uses-cert: stamp-file GOLD 5856-F52D-CB7A-E404
/// @file
/// The RDS session.

#include "radio/rds_session.hpp"

#include "radio/band.hpp"

namespace radio {

// uses-cert: stamp GOLD F271-CBC5-7157-5FDB
RdsSession::RdsSession(SiTransport& transport,
                       const IBootStatus& boot,
                       StcWaiter& stc) noexcept
    : reader_(TunerLink(transport, boot, stc, Band::Fm))
{
}

// uses-cert: stamp GOLD 205E-B84C-53BA-832F
RadioStatus RdsSession::poll(core::Instant<core::ms> at)
{
    return reader_.drain(decoder_, at).transform(
        [this](const RdsDrain& drain) { count(drain); });
}

// uses-cert: stamp GOLD 37B9-DB97-46FC-03FB
RdsSnapshot RdsSession::snapshot() const noexcept
{
    RdsSnapshot now = decoder_.snapshot();
    now.sync = sync_;
    return now;
}

// uses-cert: stamp GOLD 2B50-54B9-16D4-FDBD
RdsStats RdsSession::stats() const noexcept
{
    return stats_;
}

// uses-cert: stamp GOLD C3F6-6171-5280-F2C8
void RdsSession::reset() noexcept
{
    decoder_.reset();
    sync_ = RdsSync::Lost;
}

// uses-cert: stamp GOLD 2467-0FB2-BBF2-2CD2
void RdsSession::count(const RdsDrain& drain) noexcept
{
    stats_.read += drain.read;
    stats_.rejected += drain.rejected;
    stats_.losses += drain.losses;
    sync_ = drain.sync;
}

}  // namespace radio
