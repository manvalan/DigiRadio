// uses-cert: stamp-file GOLD F679-3CD8-DF2B-4F77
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
    SizeMismatch
};

/// Receives one image of a declared size, block by block.
///
/// Any error that ends the transfer aborts the sink and leaves the session
/// Aborted: no further bytes reach the sink. A session is used once; a new
/// transfer needs a new session.
// uses-cert: stamp GOLD F159-E7CF-7E5F-6CF2
class OtaSession {
public:
    /// Binds the session to the sink and to the size of the target slot.
    OtaSession(IOtaSink& sink, std::size_t slotCapacity) noexcept;

    /// Starts a transfer of declaredSize bytes into the given slot.
    [[nodiscard]] std::expected<void, OtaSessionError> start(
        std::uint8_t slot, std::size_t declaredSize);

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
    [[nodiscard]] std::size_t received() const noexcept;

private:
    [[nodiscard]] std::expected<void, OtaSessionError> checkDeclaredSize(
        std::size_t declaredSize) const noexcept;
    [[nodiscard]] std::expected<void, OtaSessionError> abortWith(
        OtaSessionError reason) noexcept;
    void abortTransfer() noexcept;

    IOtaSink& sink_;
    std::size_t capacity_;
    OtaState state_;
    std::size_t declared_;
    std::size_t received_;
};

}  // namespace boot
