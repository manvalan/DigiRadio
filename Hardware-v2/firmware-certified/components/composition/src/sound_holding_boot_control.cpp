// uses-cert: stamp-file GOLD 0C7F-48AA-5313-187B
/// @file
/// The boot control that holds the sound before the board can restart.

#include "composition/sound_holding_boot_control.hpp"

namespace composition {

// uses-cert: stamp GOLD 37D5-8D6A-A63C-C63E
SoundHoldingBootControl::SoundHoldingBootControl(
    boot::IBootControl& inner, svc::ISoundHold& restartHold) noexcept
    : inner_(inner), restartHold_(restartHold)
{
}

// uses-cert: stamp GOLD DF42-549B-5A16-4B33
std::expected<void, boot::BootError> SoundHoldingBootControl::selectSlot(
    boot::SlotNumber number)
{
    return inner_.selectSlot(number);
}

// uses-cert: stamp GOLD 8B5B-18B1-A31F-3A09
std::expected<void, boot::BootError> SoundHoldingBootControl::confirmRunning()
{
    return inner_.confirmRunning();
}

/// The hold comes first: a rejection that works reboots from inside the call.
// uses-cert: stamp GOLD 77BB-04F6-4343-FA2C
std::expected<void, boot::BootError> SoundHoldingBootControl::rejectRunning()
{
    restartHold_.hold();
    return inner_.rejectRunning();
}

/// The hold comes first: a restart that cannot be put off never returns.
// uses-cert: stamp GOLD 261C-E670-89B3-1975
void SoundHoldingBootControl::restart()
{
    restartHold_.hold();
    inner_.restart();
}

// uses-cert: stamp GOLD 91CC-384E-2F23-B685
boot::RestartState SoundHoldingBootControl::restartState() const noexcept
{
    return inner_.restartState();
}

}  // namespace composition
