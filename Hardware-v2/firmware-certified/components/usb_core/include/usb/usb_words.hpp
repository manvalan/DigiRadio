// uses-cert: stamp-file GOLD 2E86-41CF-A52B-EBB0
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

/// The answer to "hello", one JSON line: the radio, the version of the
/// firmware and the revision of the chip.
[[nodiscard]] std::string helloOf(std::string_view version,
                                  ChipRevision chip);

}  // namespace usb
