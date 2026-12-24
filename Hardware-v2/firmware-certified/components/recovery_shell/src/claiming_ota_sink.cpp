// uses-cert: stamp-file GOLD 2EFD-8A22-CE1E-7D55
/// @file
/// The claim around one upload.

#include "recovery_shell/claiming_ota_sink.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD 5C83-4B54-681F-CECC
ClaimingOtaSink::ClaimingOtaSink(boot::IOtaSink& inner,
                                 SlotClaim& claim) noexcept
    : inner_(inner), claim_(claim)
{
}

// uses-cert: stamp GOLD 7DD9-ACDF-98DE-017E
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

// uses-cert: stamp GOLD 38BB-0987-3CE0-697C
std::expected<void, boot::SinkError> ClaimingOtaSink::write(
    std::span<const std::uint8_t> block)
{
    return inner_.write(block);
}

// uses-cert: stamp GOLD CBA1-3420-1DD4-9969
std::expected<void, boot::SinkError> ClaimingOtaSink::finish()
{
    auto finished = inner_.finish();
    claim_.release(FlashUser::Upload);
    return finished;
}

// uses-cert: stamp GOLD 8150-6733-459E-61B1
void ClaimingOtaSink::abort() noexcept
{
    inner_.abort();
    claim_.release(FlashUser::Upload);
}

}  // namespace recovery_shell
