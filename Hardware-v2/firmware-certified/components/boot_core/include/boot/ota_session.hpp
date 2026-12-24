// uses-cert: stamp-file GOLD 0C14-0F9F-6F00-569E
/// @file
/// Session that streams one firmware image into an OTA slot.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "boot/ota_sink.hpp"

namespace boot {

/// Phases of one transfer.
enum class OtaState { Idle, Receiving, Finished, Aborted };

/// Reasons why a session call is refused.
enum class OtaSessionError {
    WrongState,
    SizeZero,
    SizeExceedsSlot,
    OverrunDeclared,
    SinkFailed,
    SizeMismatch,
    RecoveryInstalling
};

/// Receives one image of a declared size, block by block.
///
/// Any error that ends the transfer aborts the sink and leaves the session
/// Aborted: no further bytes reach the sink. A session is used once; a new
/// transfer needs a new session.
// uses-cert: stamp GOLD 7155-1A9C-7B3E-8846
class OtaSession {
public:
    /// Binds the session to the sink and to the size of the target slot.
    OtaSession(IOtaSink& sink, core::Size<core::bytes> slotCapacity) noexcept;

    /// Starts a transfer of declaredSize into the given slot.
    [[nodiscard]] std::expected<void, OtaSessionError> start(
        SlotNumber slot, core::Size<core::bytes> declaredSize);

    /// Stores the next block; it must not go past the declared size.
    [[nodiscard]] std::expected<void, OtaSessionError> push(
        std::span<const std::uint8_t> block);

    /// Ends the transfer; every declared byte must have been pushed.
    [[nodiscard]] std::expected<void, OtaSessionError> finish();

    /// Gives up a transfer in progress. Does nothing in any other state.
    void cancel() noexcept;

    /// Current phase of the transfer.
    [[nodiscard]] OtaState state() const noexcept;

    /// Bytes pushed so far.
    [[nodiscard]] core::Size<core::bytes> received() const noexcept;

private:
    [[nodiscard]] std::expected<void, OtaSessionError> checkDeclaredSize(
        core::Size<core::bytes> declaredSize) const noexcept;
    [[nodiscard]] std::expected<void, OtaSessionError> beginSink(
        SlotNumber slot, core::Size<core::bytes> size);
    [[nodiscard]] std::expected<void, OtaSessionError> abortWith(
        OtaSessionError reason) noexcept;
    void abortTransfer() noexcept;

    IOtaSink& sink_;
    core::Size<core::bytes> capacity_;
    OtaState state_;
    core::Size<core::bytes> declared_;
    core::Size<core::bytes> received_;
};

}  // namespace boot
