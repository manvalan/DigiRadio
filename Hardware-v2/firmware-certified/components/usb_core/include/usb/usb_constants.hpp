// uses-cert: stamp-file GOLD A46C-6E70-7AF2-5B08
/// @file
/// Limits and words of the USB on OTG. This file holds values only, so
/// that every number has one name.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "boot/health_section_constants.hpp"
#include "core/quantity.hpp"
#include "usb/usb_types.hpp"

namespace usb {

/// The speed the device asks for: high speed (480 Mbit/s) only, never
/// full speed (usb-otg.md, section 7). esp_tinyusb forces it on the
/// ESP32-S31; usb_shell checks it at compile time.
constexpr UsbSpeed kAskedSpeed = UsbSpeed::High;

/// Serial ports (CDC ACM) the device shows: one.
constexpr std::size_t kCdcPorts = 1;

/// Bytes of a bulk packet at high speed: the endpoint buffer of the
/// serial port.
constexpr std::size_t kHighSpeedBulkBytes = 512;

/// Bytes of the receive FIFO and of the transmit FIFO of the serial
/// port, as in the image that enumerated at 480 Mbit/s on board 2.
constexpr std::size_t kCdcFifoBytes = 512;

/// Vendor ID of Espressif, with the PID that Espressif gives TinyUSB CDC
/// devices (303a:4001, as the image of board 2).
constexpr std::uint16_t kEspressifVid = 0x303A;

/// Manufacturer, product and serial interface, as the host shows them.
constexpr std::string_view kUsbDeviceName = "DigiRadio";

/// TinyUSB writes no log: the certified firmware has none of its own.
constexpr int kTinyUsbLogLevel = 0;

/// Longest command line the serial port holds, without its end. The
/// longest command, "download", takes eight.
constexpr std::size_t kMaxLineBytes = 32;

/// Ends a line (LF).
constexpr char kLineFeed = '\n';

/// Ends a line too (CR): screen, minicom and picocom send it alone.
constexpr char kCarriageReturn = '\r';

/// The command that asks who the radio is.
constexpr std::string_view kHelloWord = "hello";

/// The command that restarts into the ROM download.
constexpr std::string_view kDownloadWord = "download";

// A line cut at the limit is longer than any command: never read as one.
static_assert(kHelloWord.size() < kMaxLineBytes &&
                  kDownloadWord.size() < kMaxLineBytes,
              "a cut line must never spell a command");

/// ClassicReset of esptool as the host sends it, one change at a time
/// (esptool v5.1.0, esptool/reset.py, class ClassicReset, tag commit
/// 70afbaab): setDTR(False) and setRTS(True), chip in reset; after
/// enter_boot_delay (0.1 s) setDTR(True), then setRTS(False), chip out of
/// reset with IO0 low; after reset_delay (0.05 s, or 0.55 s on its later
/// attempts) setDTR(False). Repeated states, as the RTS writes repeat
/// the DTR one, are no change. A terminal that opens the port raises
/// both lines, or DTR only, never RTS alone first.
constexpr auto kClassicResetSteps = std::to_array<LineState>({
    {false, true},
    {true, true},
    {true, false},
    {false, false},
});

/// Longest time from the first step of the sequence to the last: 0.65 s
/// at the longest wait of esptool, plus the USB and the scheduling of
/// the host. A person toggling the lines from a terminal is slower.
constexpr core::Delay<core::ms> kResetSequenceLimit{1500};

/// How long the device stays disconnected before the chip resets: the
/// host must see it leave, or it keeps a ghost device. 60 ms was too
/// short for the S31 projects that tried it; 1.5 s works (lesson N6 d).
constexpr core::Delay<core::ms> kUsbDetachBeforeReset{1500};

/// The answer to "download" when the restart into the ROM download comes.
constexpr std::string_view kDownloadAnswer = "ok download";

/// The answer to "download" during an OTA or a write of the flash.
constexpr std::string_view kBusyAnswer = "busy";

/// The answer to any other line.
constexpr std::string_view kUnknownAnswer = "unknown";

/// Member of the answer to "hello": the name of the radio.
constexpr char kHelloRadioField[] = "radio";

/// Member of the answer to "hello": the version of the firmware.
constexpr char kHelloVersionField[] = "version";

/// Name of the section of the health card.
constexpr char kUsbSectionName[] = "usb";

/// Member of the section: the cable.
constexpr char kCableField[] = "cable";

/// Member of the section: the link.
constexpr char kLinkField[] = "link";

/// Member of the section: the speed.
constexpr char kSpeedField[] = "speed";

/// Member of the section: the revision of the chip.
constexpr char kChipField[] = "chip";

/// Member of the section: the last request of the ROM download.
constexpr char kDownloadField[] = "download";

/// Before the revision of the chip: "v0.1".
constexpr std::string_view kChipPrefix = "v";

/// Between the major and the minor revision.
constexpr std::string_view kChipSeparator = ".";

/// Words of CableState, in its order.
constexpr auto kCableWords = std::to_array<std::string_view>(
    {"unknown", "absent", "present"});

/// Words of LinkState, in its order.
constexpr auto kLinkWords = std::to_array<std::string_view>(
    {"off", "installed", "connected", "mounted", "failed"});

/// Words of UsbSpeed, in its order.
constexpr auto kSpeedWords = std::to_array<std::string_view>(
    {"full", "high"});

/// Words of DownloadOutcome, in its order; a refusal says "busy", as the
/// serial port answers it.
constexpr auto kDownloadWords = std::to_array<std::string_view>(
    {"none", "entered", "busy"});

/// Share of the section "usb": its longest value, every word at its
/// longest and the chip v255.255, is 92 bytes.
constexpr std::size_t kUsbSectionBytes = 96;

static_assert(kUsbSectionBytes <= boot::kMaxHealthSectionBytes,
              "the section usb fits the limit of every section");

}  // namespace usb
