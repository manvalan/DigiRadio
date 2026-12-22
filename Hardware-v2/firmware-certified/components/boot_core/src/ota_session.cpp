// uses-cert: stamp-file GOLD BA6F-69B8-B67B-31C4
/// @file
/// Transfer of one firmware image into an OTA slot.

#include "boot/ota_session.hpp"

#include "boot/byte_size.hpp"

namespace boot {

// uses-cert: stamp GOLD DF4C-F9CD-93F6-B528
OtaSession::OtaSession(IOtaSink& sink,
                       core::Size<core::bytes> slotCapacity) noexcept
    : sink_(sink),
      capacity_(slotCapacity),
      state_(OtaState::Idle),
      declared_(byteSize(0)),
      received_(byteSize(0))
{
}

// uses-cert: stamp GOLD 560D-6D40-7AC3-FBDC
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
    if (!sink_.begin(slot, declaredSize)) {
        return abortWith(OtaSessionError::SinkFailed);
    }
    declared_ = declaredSize;
    received_ = byteSize(0);
    state_ = OtaState::Receiving;
    return {};
}

// uses-cert: stamp GOLD 3399-30E5-A0CB-3045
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

// uses-cert: stamp GOLD 1F88-2DEF-5A97-6623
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

// uses-cert: stamp GOLD 05BD-C0C0-5765-B65A
void OtaSession::cancel() noexcept
{
    if (state_ == OtaState::Receiving) {
        abortTransfer();
    }
}

// uses-cert: stamp GOLD 6F2C-1FDB-9CCE-22D4
OtaState OtaSession::state() const noexcept
{
    return state_;
}

// uses-cert: stamp GOLD 28BF-0FCD-B8CA-3C0D
core::Size<core::bytes> OtaSession::received() const noexcept
{
    return received_;
}

// uses-cert: stamp GOLD CC97-F82D-429B-F08E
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

// uses-cert: stamp GOLD 0A3B-C53B-8892-C950
std::expected<void, OtaSessionError> OtaSession::abortWith(
    OtaSessionError reason) noexcept
{
    abortTransfer();
    return std::unexpected(reason);
}

// uses-cert: stamp GOLD 0B4B-BE1F-57EA-3788
void OtaSession::abortTransfer() noexcept
{
    sink_.abort();
    state_ = OtaState::Aborted;
}

}  // namespace boot
