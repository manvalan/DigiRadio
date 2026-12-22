// uses-cert: stamp-file GOLD EC0B-7203-421C-0A0F
/// @file
/// Consent in RAM: nothing is read from or written to storage.

#include "boot/ram_confirm_consent.hpp"

namespace boot {

// uses-cert: stamp GOLD 92D9-BB80-076D-F884
ConfirmConsent RamConfirmConsent::consent() const
{
    return consent_;
}

// uses-cert: stamp GOLD 2C7D-E272-65C1-E881
std::expected<void, ConsentError> RamConfirmConsent::grant()
{
    consent_ = ConfirmConsent::Granted;
    return {};
}

// uses-cert: stamp GOLD 4F17-6EA3-C988-E162
std::expected<void, ConsentError> RamConfirmConsent::withdraw()
{
    consent_ = ConfirmConsent::Withheld;
    return {};
}

}  // namespace boot
