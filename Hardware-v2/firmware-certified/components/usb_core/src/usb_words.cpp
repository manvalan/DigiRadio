// uses-cert: stamp-file GOLD 6EFF-E94D-3B34-6BB7
/// @file
/// Words of the USB.
#include "usb/usb_words.hpp"

#include <cstddef>

#include "boot/json_writer.hpp"
#include "usb/usb_constants.hpp"

namespace usb {

// uses-cert: stamp GOLD C8E4-07A6-37BB-058F
std::string_view wordOf(CableState cable) noexcept
{
    return kCableWords[static_cast<std::size_t>(cable)];
}

// uses-cert: stamp GOLD 8CA0-007B-3015-FDD1
std::string_view wordOf(LinkState link) noexcept
{
    return kLinkWords[static_cast<std::size_t>(link)];
}

// uses-cert: stamp GOLD 8E23-4AB3-F41B-BD43
std::string_view wordOf(UsbSpeed speed) noexcept
{
    return kSpeedWords[static_cast<std::size_t>(speed)];
}

// uses-cert: stamp GOLD 3686-A9D9-C81C-7B84
std::string_view wordOf(DownloadOutcome outcome) noexcept
{
    return kDownloadWords[static_cast<std::size_t>(outcome)];
}

// uses-cert: stamp GOLD 29BD-5726-9BC8-48F4
std::string textOf(ChipRevision chip)
{
    std::string text{kChipPrefix};
    text += std::to_string(chip.major);
    text += kChipSeparator;
    text += std::to_string(chip.minor);
    return text;
}

// uses-cert: stamp GOLD 7B77-2827-C163-6794
std::string helloOf(std::string_view version, ChipRevision chip)
{
    boot::JsonObjectBuilder json;
    json.addText(kHelloRadioField, kUsbDeviceName);
    json.addText(kHelloVersionField, version);
    json.addText(kChipField, textOf(chip));
    return json.str();
}

}  // namespace usb
