// uses-cert: stamp-file GOLD 4E96-8CCC-EA65-7A56
/// @file
/// Transfer of one firmware image into an OTA slot.

#include "boot/ota_session.hpp"

#include "boot/byte_size.hpp"

namespace boot {

// uses-cert: stamp GOLD 6E72-6F1F-B85F-A67D
OtaSession::OtaSession(IOtaSink& sink,
                       core::Size<core::bytes> slotCapacity) noexcept
    : sink_(sink),
      capacity_(slotCapacity),
      state_(OtaState::Idle),
      declared_(byteSize(0)),
      received_(byteSize(0))
{
}

// uses-cert: stamp GOLD 5638-78F7-07D1-02D5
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

// uses-cert: stamp GOLD 7432-F3D0-48E5-B7DF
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

// uses-cert: stamp GOLD B62F-8E5D-2222-90EB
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

// uses-cert: stamp GOLD E2C0-B41C-5652-3AFF
void OtaSession::cancel() noexcept
{
    if (state_ == OtaState::Receiving) {
        abortTransfer();
    }
}

// uses-cert: stamp GOLD 5BDA-EC57-4A64-F199
OtaState OtaSession::state() const noexcept
{
    return state_;
}

// uses-cert: stamp GOLD 4C2D-98C6-91BB-6617
core::Size<core::bytes> OtaSession::received() const noexcept
{
    return received_;
}

// uses-cert: stamp GOLD 07F5-C1BA-EB83-A0CA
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

// uses-cert: stamp GOLD 1957-680F-34DE-A918
std::expected<void, OtaSessionError> OtaSession::abortWith(
    OtaSessionError reason) noexcept
{
    abortTransfer();
    return std::unexpected(reason);
}

// uses-cert: stamp GOLD DB94-80DA-356D-5B16
void OtaSession::abortTransfer() noexcept
{
    sink_.abort();
    state_ = OtaState::Aborted;
}

}  // namespace boot
