// uses-cert: stamp-file GOLD 6A5A-4AB0-E2CA-CEAE
/// @file
/// The claim around one upload.

#include "recovery_shell/claiming_ota_sink.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD A355-9946-DFDE-22AA
ClaimingOtaSink::ClaimingOtaSink(boot::IOtaSink& inner,
                                 SlotClaim& claim) noexcept
    : inner_(inner), claim_(claim)
{
}

// uses-cert: stamp GOLD D0BC-1777-1E4C-512A
std::expected<void, boot::SinkError> ClaimingOtaSink::begin(
    boot::SlotNumber slot, core::Size<core::bytes> size)
{
    if (!claim_.claim(FlashUser::Upload)) {
        return std::unexpected(boot::SinkError::Rejected);
    }
    auto begun = inner_.begin(slot, size);
    if (!begun) {
        claim_.release(FlashUser::Upload);
    }
    return begun;
}

// uses-cert: stamp GOLD 520D-E92D-5442-F807
std::expected<void, boot::SinkError> ClaimingOtaSink::write(
    std::span<const std::uint8_t> block)
{
    return inner_.write(block);
}

// uses-cert: stamp GOLD 8A2D-4F49-DD00-4E76
std::expected<void, boot::SinkError> ClaimingOtaSink::finish()
{
    auto finished = inner_.finish();
    claim_.release(FlashUser::Upload);
    return finished;
}

// uses-cert: stamp GOLD 1FA3-5917-3D81-ABF2
void ClaimingOtaSink::abort() noexcept
{
    inner_.abort();
    claim_.release(FlashUser::Upload);
}

}  // namespace recovery_shell
