// uses-cert: stamp-file GOLD 9402-E75B-8013-B259
/// @file
/// The serial port of the radio: its command lines and its DTR and RTS.
#pragma once

#include <mutex>
#include <span>
#include <string_view>

#include "core/point.hpp"
#include "usb/download_request.hpp"
#include "usb/i_serial_out.hpp"
#include "usb/line_reader.hpp"

namespace usb {

/// What the session works with. All of it outlives the session.
// uses-cert: stamp GOLD AB6F-074C-1435-161B
struct SerialParts {
    /// Whether the download may start now.
    const IDownloadGate& gate;
    /// The restart into the ROM download.
    IDownloadReboot& reboot;
    /// Where the answers go.
    ISerialOut& out;
    /// The answer to "hello", one JSON line (helloOf).
    std::string_view hello;
};

/// Answers each command line ("hello", "download", anything else is
/// "unknown") and watches DTR and RTS for the reset of esptool. receive()
/// and lines() run in the TinyUSB task, lastDownload() in the USB task:
/// every call holds the lock.
// uses-cert: stamp GOLD A91E-B71E-3A70-E88C
class SerialSession {
public:
    /// Takes the parts without touching them.
    explicit SerialSession(const SerialParts& parts) noexcept;

    /// Takes the bytes the host sent, and answers every line they end.
    void receive(std::span<const char> bytes);

    /// Takes DTR and RTS as the host set them at this instant. The reset
    /// of esptool asks for the download and is not answered.
    void lines(LineState lines, core::Instant<core::ms> at);

    /// What the last request of the download gave.
    [[nodiscard]] DownloadOutcome lastDownload() const;

private:
    /// Answers one command, under the lock already held.
    void answer(LineCommand command);

    mutable std::mutex mutex_;
    ISerialOut& out_;
    std::string_view hello_;
    LineReader reader_;
    DownloadRequest request_;
};

}  // namespace usb
