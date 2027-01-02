// uses-cert: stamp-file GOLD 6CEB-260B-4CE8-256B
/// @file
/// The link over esp_tinyusb 3.0.1, at high speed only.
#include "usb_shell/tiny_usb_link.hpp"

#include "cdc_callbacks.hpp"
#include "sdkconfig.h"
#include "tinyusb.h"
#include "tinyusb_cdc_acm.h"
#include "usb/usb_constants.hpp"
#include "usb_shell/usb_shell_constants.hpp"

// The configuration the build must have: what board 2 proved, never
// full speed (usb-otg.md, section 7; usb_config_tests pins the defaults).
static_assert(CFG_TUD_MAX_SPEED == OPT_MODE_HIGH_SPEED,
              "the device asks for high speed only");
static_assert(TUD_OPT_HIGH_SPEED, "TinyUSB is built for high speed");
static_assert(usb::kAskedSpeed == usb::UsbSpeed::High,
              "the core asks for high speed too");
static_assert(CFG_TUD_CDC == usb::kCdcPorts, "one serial port");
static_assert(CFG_TUD_CDC_EP_BUFSIZE == usb::kHighSpeedBulkBytes,
              "the bulk endpoint takes a high-speed packet");
static_assert(CFG_TUD_CDC_RX_BUFSIZE == usb::kCdcFifoBytes &&
                  CFG_TUD_CDC_TX_BUFSIZE == usb::kCdcFifoBytes,
              "the FIFOs of board 2");
static_assert(TINYUSB_ESPRESSIF_VID == usb::kEspressifVid,
              "the VID of Espressif");
static_assert(CFG_TUSB_DEBUG == usb::kTinyUsbLogLevel, "no TinyUSB log");
#if CONFIG_PM_ENABLE
#error "the CPU must stay at its full clock while the USB runs (N6 c)"
#endif

namespace usb_shell {

namespace {

/// The configuration of TINYUSB_DEFAULT_CONFIG on the ESP32-S31, as image
/// a39c4db3 used it: the only OTG port (high speed), the PHY set up by
/// esp_tinyusb, no VBUS pin, the default descriptors of the menuconfig
/// (high-speed configuration and device qualifier included), no event
/// callback. Our task values are the defaults of esp_tinyusb. The PHY
/// clock gate (PCGCCTL) needs no restore: usb_new_phy() of IDF 6.1
/// resets the whole OTG 2.0 controller (_usb_utmi_ll_reset_register),
/// which clears it (lesson N6 a).
// uses-cert: stamp GOLD 1E3E-58C1-656E-9DAE
tinyusb_config_t configOf() noexcept
{
    tinyusb_config_t config{};
    config.port = TINYUSB_PORT_FULL_SPEED_0;
    config.phy.self_powered = false;
    config.phy.vbus_monitor_io = kNoVbusMonitorPin;
    config.task.size = kTinyUsbTaskStackBytes;
    config.task.priority = kTinyUsbTaskPriority;
    config.task.xCoreID = kTinyUsbTaskCore;
    return config;
}

/// The serial port and the two callbacks the session needs.
// uses-cert: stamp GOLD EAE4-DD2E-F461-66CD
tinyusb_config_cdcacm_t serialOf() noexcept
{
    tinyusb_config_cdcacm_t serial{};
    serial.cdc_port = TINYUSB_CDC_ACM_0;
    serial.callback_rx = &CdcCallbacks::onReceive;
    serial.callback_line_state_changed = &CdcCallbacks::onLines;
    return serial;
}

}  // namespace

// uses-cert: stamp GOLD 6A37-B363-7AD9-AF49
TinyUsbLink::TinyUsbLink(const CdcBinding& binding) noexcept
    : binding_(binding)
{
}

// uses-cert: stamp GOLD 50F4-B980-2141-796B
usb::InstallResult TinyUsbLink::install()
{
    CdcCallbacks::bind(binding_);
    const tinyusb_config_t config = configOf();
    if (tinyusb_driver_install(&config) != ESP_OK) {
        return usb::InstallResult::Failed;
    }
    const tinyusb_config_cdcacm_t serial = serialOf();
    if (tinyusb_cdcacm_init(&serial) != ESP_OK) {
        static_cast<void>(tinyusb_driver_uninstall());
        return usb::InstallResult::Failed;
    }
    return usb::InstallResult::Installed;
}

// uses-cert: stamp GOLD 5EBC-BBC4-C25D-F17D
void TinyUsbLink::connect()
{
    static_cast<void>(tud_connect());
}

// uses-cert: stamp GOLD EA76-1645-9437-1D03
void TinyUsbLink::disconnect()
{
    static_cast<void>(tud_disconnect());
}

// uses-cert: stamp GOLD E6B9-343B-73A3-3497
void TinyUsbLink::uninstall()
{
    static_cast<void>(tinyusb_cdcacm_deinit(TINYUSB_CDC_ACM_0));
    static_cast<void>(tinyusb_driver_uninstall());
}

// uses-cert: stamp GOLD D39F-C2ED-F392-DA77
bool TinyUsbLink::mounted() const
{
    return tud_mounted();
}

// uses-cert: stamp GOLD B127-3CB4-35E3-C224
usb::UsbSpeed TinyUsbLink::speed() const
{
    return tud_speed_get() == TUSB_SPEED_HIGH ? usb::UsbSpeed::High
                                              : usb::UsbSpeed::Full;
}

}  // namespace usb_shell
