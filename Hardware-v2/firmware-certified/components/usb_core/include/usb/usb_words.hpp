// uses-cert: stamp-file GOLD 06EB-6C1D-BEBB-B7E9
/// @file
/// The words the health card says for the USB.
#pragma once

#include <string>
#include <string_view>

#include "usb/usb_types.hpp"

namespace usb {

/// The word of the cable, from kCableWords.
[[nodiscard]] std::string_view wordOf(CableState cable) noexcept;

/// The word of the link, from kLinkWords.
[[nodiscard]] std::string_view wordOf(LinkState link) noexcept;

/// The word of the speed, from kSpeedWords.
[[nodiscard]] std::string_view wordOf(UsbSpeed speed) noexcept;

/// The word of the outcome, from kDownloadWords.
[[nodiscard]] std::string_view wordOf(DownloadOutcome outcome) noexcept;

/// The revision as the card writes it: "v0.1".
[[nodiscard]] std::string textOf(ChipRevision chip);

}  // namespace usb
