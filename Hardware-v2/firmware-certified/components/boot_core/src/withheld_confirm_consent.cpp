// uses-cert: stamp-file GOLD FD3F-6A14-E51A-5F04
/// @file
/// The consent of the trial image, which is never given.

#include "boot/withheld_confirm_consent.hpp"

namespace boot {

// uses-cert: stamp GOLD 0886-1B4B-0FE5-B1F0
ConfirmConsent WithheldConfirmConsent::consent() const
{
    return ConfirmConsent::Withheld;
}

// uses-cert: stamp GOLD 476D-F9DA-56CB-98E9
ConsentSource WithheldConfirmConsent::source() const
{
    return ConsentSource::None;
}

// uses-cert: stamp GOLD 709F-5B8D-3566-0105
ConsentScope WithheldConfirmConsent::scope() const
{
    return ConsentScope::Trial;
}

// uses-cert: stamp GOLD E604-DD8B-3170-48B1
bool WithheldConfirmConsent::refusedByOwner() const
{
    return false;
}

// uses-cert: stamp GOLD 2B71-E5F3-DE73-35A6
std::expected<void, ConsentError> WithheldConfirmConsent::grant()
{
    return std::unexpected(ConsentError::StoreFailed);
}

// uses-cert: stamp GOLD 07F1-F118-535B-0DCD
std::expected<void, ConsentError> WithheldConfirmConsent::followSite(
    std::optional<ConsentScope> scope)
{
    if (scope) {
        return std::unexpected(ConsentError::StoreFailed);
    }
    return {};
}

// uses-cert: stamp GOLD C553-0AB3-5620-23AC
std::expected<void, ConsentError> WithheldConfirmConsent::withdraw()
{
    return {};
}

}  // namespace boot
