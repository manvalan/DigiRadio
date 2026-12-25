// uses-cert: stamp-file GOLD 0851-A996-FD1E-94EB
/// @file
/// Transfer of one firmware image into an OTA slot.

#include "boot/ota_session.hpp"

#include "boot/byte_size.hpp"

namespace boot {

namespace {

/// Why the session ends when the sink does not begin.
// uses-cert: stamp GOLD 2BDB-7C16-8EBF-3F75
OtaSessionError beginFailure(SinkError error) noexcept
{
    return error == SinkError::RecoveryInstalling
               ? OtaSessionError::RecoveryInstalling
               : OtaSessionError::SinkFailed;
}

}  // namespace

// uses-cert: stamp GOLD EDB6-F1D9-DD16-356F
OtaSession::OtaSession(IOtaSink& sink,
                       core::Size<core::bytes> slotCapacity) noexcept
    : sink_(sink),
      capacity_(slotCapacity),
      state_(OtaState::Idle),
      declared_(byteSize(0)),
      received_(byteSize(0))
{
}

// uses-cert: stamp GOLD A98D-0D8A-C61E-2FE9
std::expected<void, OtaSessionError> OtaSession::start(
    SlotNumber slot, core::Size<core::bytes> declaredSize)
{
    if (state_ != OtaState::Idle) {
        return std::unexpected(OtaSessionError::WrongState);
    }
    const auto sized = checkDeclaredSize(declaredSize);
    if (!sized) {
        return sized;
    }
    const auto begun = beginSink(slot, declaredSize);
    if (!begun) {
        return abortWith(begun.error());
    }
    declared_ = declaredSize;
    received_ = byteSize(0);
    state_ = OtaState::Receiving;
    return {};
}

// uses-cert: stamp GOLD BE39-67F9-2BE9-CE7D
std::expected<void, OtaSessionError> OtaSession::beginSink(
    SlotNumber slot, core::Size<core::bytes> size)
{
    return sink_.begin(slot, size).transform_error(beginFailure);
}

// uses-cert: stamp GOLD 3F46-F34F-BABE-85D8
std::expected<void, OtaSessionError> OtaSession::push(
    std::span<const std::uint8_t> block)
{
    if (state_ != OtaState::Receiving) {
        return std::unexpected(OtaSessionError::WrongState);
    }
    if (byteSize(block.size()) > declared_ - received_) {
        return abortWith(OtaSessionError::OverrunDeclared);
    }
    if (!sink_.write(block)) {
        return abortWith(OtaSessionError::SinkFailed);
    }
    received_ = received_ + byteSize(block.size());
    return {};
}

// uses-cert: stamp GOLD 45C6-A67C-3942-B587
std::expected<void, OtaSessionError> OtaSession::finish()
{
    if (state_ != OtaState::Receiving) {
        return std::unexpected(OtaSessionError::WrongState);
    }
    if (received_ != declared_) {
        return abortWith(OtaSessionError::SizeMismatch);
    }
    if (!sink_.finish()) {
        return abortWith(OtaSessionError::SinkFailed);
    }
    state_ = OtaState::Finished;
    return {};
}

// uses-cert: stamp GOLD 4A3F-E37A-B559-419A
void OtaSession::cancel() noexcept
{
    if (state_ == OtaState::Receiving) {
        abortTransfer();
    }
}

// uses-cert: stamp GOLD 8BBA-DFF9-33B5-8260
OtaState OtaSession::state() const noexcept
{
    return state_;
}

// uses-cert: stamp GOLD 36E6-E39C-C898-A332
core::Size<core::bytes> OtaSession::received() const noexcept
{
    return received_;
}

// uses-cert: stamp GOLD 9FAD-790E-3E71-DBD0
std::expected<void, OtaSessionError> OtaSession::checkDeclaredSize(
    core::Size<core::bytes> declaredSize) const noexcept
{
    if (declaredSize == byteSize(0)) {
        return std::unexpected(OtaSessionError::SizeZero);
    }
    if (declaredSize > capacity_) {
        return std::unexpected(OtaSessionError::SizeExceedsSlot);
    }
    return {};
}

// uses-cert: stamp GOLD D1E9-B48B-C98A-A45E
std::expected<void, OtaSessionError> OtaSession::abortWith(
    OtaSessionError reason) noexcept
{
    abortTransfer();
    return std::unexpected(reason);
}

// uses-cert: stamp GOLD 3B77-1A5F-68DD-CCFF
void OtaSession::abortTransfer() noexcept
{
    sink_.abort();
    state_ = OtaState::Aborted;
}

}  // namespace boot
