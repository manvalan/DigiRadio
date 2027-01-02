// uses-cert: stamp-file GOLD AF36-640B-6ABD-04EA
/// @file
/// The answers of the serial port.
#include "usb/serial_session.hpp"

#include "usb/usb_constants.hpp"

namespace usb {

namespace {

/// The answer to "download" for what the request gave.
// uses-cert: stamp GOLD 5B07-2BB4-C8A8-00B9
std::string_view answerOf(DownloadOutcome outcome) noexcept
{
    return outcome == DownloadOutcome::Entered ? kDownloadAnswer
                                               : kBusyAnswer;
}

}  // namespace

// uses-cert: stamp GOLD 5914-4A8D-C2C8-2B37
SerialSession::SerialSession(const SerialParts& parts) noexcept
    : out_(parts.out), hello_(parts.hello), request_(parts.gate, parts.reboot)
{
}

// uses-cert: stamp GOLD B417-638E-B4EC-6513
void SerialSession::receive(std::span<const char> bytes)
{
    const std::lock_guard lock{mutex_};
    for (const char byte : bytes) {
        reader_.push(byte);
        if (const auto command = reader_.ended()) {
            answer(*command);
        }
    }
}

// uses-cert: stamp GOLD 45A9-F813-8C24-E314
void SerialSession::lines(LineState lines, core::Instant<core::ms> at)
{
    const std::lock_guard lock{mutex_};
    request_.onLineState(lines, at);
}

// uses-cert: stamp GOLD 7476-5203-21F2-CDAB
DownloadOutcome SerialSession::lastDownload() const
{
    const std::lock_guard lock{mutex_};
    return request_.last();
}

// uses-cert: stamp GOLD A29B-8C22-A7AD-1A0A
void SerialSession::answer(LineCommand command)
{
    switch (command) {
    case LineCommand::Hello:
        out_.writeLine(hello_);
        break;
    case LineCommand::Download:
        request_.onCommand(command);
        out_.writeLine(answerOf(request_.answer()));
        break;
    case LineCommand::Unknown:
        out_.writeLine(kUnknownAnswer);
        break;
    }
}

}  // namespace usb
