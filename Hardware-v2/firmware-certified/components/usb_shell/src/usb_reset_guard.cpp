// uses-cert: stamp-file GOLD E6BF-3030-DA5B-8FBB
/// @file
/// The shutdown handler that takes the link away before esp_restart().
#include "usb_shell/usb_reset_guard.hpp"

#include "esp_system.h"

namespace usb_shell {

std::atomic<usb::LinkKeeper*> UsbResetGuard::guarded_{nullptr};

// uses-cert: stamp GOLD 9FA3-08D0-438A-B951
UsbResetGuard::UsbResetGuard(usb::LinkKeeper& keeper) noexcept
    : keeper_(keeper)
{
}

// uses-cert: stamp GOLD 342D-09C9-513C-2F45
std::expected<void, boot::BootError> UsbResetGuard::arm()
{
    guarded_.store(&keeper_, std::memory_order_release);
    if (esp_register_shutdown_handler(&UsbResetGuard::leaveBeforeRestart) !=
        ESP_OK) {
        return std::unexpected(boot::BootError::TaskStartFailed);
    }
    return {};
}

// uses-cert: stamp GOLD C91E-BA5E-4CB9-AF93
// uses-cert: external-signature[shutdown_handler_t] ESP-IDF 6.1
void UsbResetGuard::leaveBeforeRestart()
{
    usb::LinkKeeper* keeper = guarded_.load(std::memory_order_acquire);
    if (keeper != nullptr) {
        keeper->leave();
    }
}

}  // namespace usb_shell
