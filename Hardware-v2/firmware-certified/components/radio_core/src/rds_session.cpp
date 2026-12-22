// uses-cert: stamp-file GOLD 2D4C-4EDA-C8B1-65C9
/// @file
/// The RDS session.

#include "radio/rds_session.hpp"

#include "radio/band.hpp"

namespace radio {

// uses-cert: stamp GOLD 0F09-4D49-55AE-E2EF
RdsSession::RdsSession(SiTransport& transport,
                       const IBootStatus& boot,
                       StcWaiter& stc) noexcept
    : reader_(TunerLink(transport, boot, stc, Band::Fm))
{
}

// uses-cert: stamp GOLD 2D20-4424-8765-E235
RadioStatus RdsSession::poll(core::Instant<core::ms> at)
{
    return reader_.drain(decoder_, at).transform(
        [this](const RdsDrain& drain) { count(drain); });
}

// uses-cert: stamp GOLD 70A8-0524-D03A-3204
RdsSnapshot RdsSession::snapshot() const noexcept
{
    RdsSnapshot now = decoder_.snapshot();
    now.sync = sync_;
    return now;
}

// uses-cert: stamp GOLD 76B1-A607-3A7E-1EBF
RdsStats RdsSession::stats() const noexcept
{
    return stats_;
}

// uses-cert: stamp GOLD 9A37-90BA-B059-FDB3
void RdsSession::reset() noexcept
{
    decoder_.reset();
    sync_ = RdsSync::Lost;
}

// uses-cert: stamp GOLD C8B0-D182-FD91-2CE7
void RdsSession::count(const RdsDrain& drain) noexcept
{
    stats_.read += drain.read;
    stats_.rejected += drain.rejected;
    stats_.losses += drain.losses;
    sync_ = drain.sync;
}

}  // namespace radio
