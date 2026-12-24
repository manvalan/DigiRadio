// uses-cert: stamp-file GOLD 780C-0802-A03A-8889
/// @file
/// The claim around one upload.

#include "recovery_shell/claiming_ota_sink.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD FE8B-4A58-8BFB-BCE9
ClaimingOtaSink::ClaimingOtaSink(boot::IOtaSink& inner,
                                 SlotClaim& claim) noexcept
    : inner_(inner), claim_(claim)
{
}

// uses-cert: stamp GOLD AA14-B312-50CC-6D17
std::expected<void, boot::SinkError> ClaimingOtaSink::ready() const
{
    if (claim_.installing()) {
        return std::unexpected(boot::SinkError::RecoveryInstalling);
    }
    return {};
}

// uses-cert: stamp GOLD 8F4F-ED7E-88BB-B062
std::expected<void, boot::SinkError> ClaimingOtaSink::begin(
    boot::SlotNumber slot, core::Size<core::bytes> size)
{
    if (claim_.installing() || !claim_.claim(FlashUser::Upload)) {
        return std::unexpected(refusal());
    }
    auto begun = inner_.begin(slot, size);
    if (!begun) {
        claim_.release(FlashUser::Upload);
    }
    return begun;
}

// uses-cert: stamp GOLD 3B58-3504-EBE0-0F2E
std::expected<void, boot::SinkError> ClaimingOtaSink::write(
    std::span<const std::uint8_t> block)
{
    return inner_.write(block);
}

// uses-cert: stamp GOLD EFDF-DD95-AD98-6854
std::expected<void, boot::SinkError> ClaimingOtaSink::finish()
{
    auto finished = inner_.finish();
    claim_.release(FlashUser::Upload);
    return finished;
}

// uses-cert: stamp GOLD 48B3-CCE8-378F-95CD
void ClaimingOtaSink::abort() noexcept
{
    inner_.abort();
    claim_.release(FlashUser::Upload);
}

/// Another upload holds the slot, unless the installer is at work.
// uses-cert: stamp GOLD 5D2B-4806-CFDD-FFF2
boot::SinkError ClaimingOtaSink::refusal() const noexcept
{
    return claim_.installing() ? boot::SinkError::RecoveryInstalling
                               : boot::SinkError::Rejected;
}

}  // namespace recovery_shell
