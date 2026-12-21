// uses-cert: stamp-file GOLD 6E3D-17F6-9052-B5FE
/// @file
/// Transfer of one firmware image into an OTA slot.

#include "boot/ota_session.hpp"

namespace boot {

// uses-cert: stamp GOLD CA6B-A71E-DE30-DFF4
OtaSession::OtaSession(IOtaSink& sink, std::size_t slotCapacity) noexcept
    : sink_(sink),
      capacity_(slotCapacity),
      state_(OtaState::Idle),
      declared_(0),
      received_(0)
{
}

// uses-cert: stamp GOLD 3880-367D-C569-617B
std::expected<void, OtaSessionError> OtaSession::start(
    std::uint8_t slot, std::size_t declaredSize)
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
    received_ = 0;
    state_ = OtaState::Receiving;
    return {};
}

// uses-cert: stamp GOLD B16B-2431-7E06-C3FB
std::expected<void, OtaSessionError> OtaSession::push(
    std::span<const std::uint8_t> block)
{
    if (state_ != OtaState::Receiving) {
        return std::unexpected(OtaSessionError::WrongState);
    }
    if (block.size() > declared_ - received_) {
        return abortWith(OtaSessionError::OverrunDeclared);
    }
    if (!sink_.write(block)) {
        return abortWith(OtaSessionError::SinkFailed);
    }
    received_ += block.size();
    return {};
}

// uses-cert: stamp GOLD 5A63-7971-5325-4741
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

// uses-cert: stamp GOLD 8F02-77A0-101A-4C77
void OtaSession::cancel() noexcept
{
    if (state_ == OtaState::Receiving) {
        abortTransfer();
    }
}

// uses-cert: stamp GOLD 469E-4878-D60B-552D
OtaState OtaSession::state() const noexcept
{
    return state_;
}

// uses-cert: stamp GOLD A685-0F2B-24B2-6851
std::size_t OtaSession::received() const noexcept
{
    return received_;
}

// uses-cert: stamp GOLD 2C3B-0809-24DC-5FA6
std::expected<void, OtaSessionError> OtaSession::checkDeclaredSize(
    std::size_t declaredSize) const noexcept
{
    if (declaredSize == 0) {
        return std::unexpected(OtaSessionError::SizeZero);
    }
    if (declaredSize > capacity_) {
        return std::unexpected(OtaSessionError::SizeExceedsSlot);
    }
    return {};
}

// uses-cert: stamp GOLD C54A-2175-6E11-2D6F
std::expected<void, OtaSessionError> OtaSession::abortWith(
    OtaSessionError reason) noexcept
{
    abortTransfer();
    return std::unexpected(reason);
}

// uses-cert: stamp GOLD 1E8C-5AAE-22E2-4A40
void OtaSession::abortTransfer() noexcept
{
    sink_.abort();
    state_ = OtaState::Aborted;
}

}  // namespace boot
