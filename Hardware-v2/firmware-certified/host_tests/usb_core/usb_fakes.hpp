// uses-cert: stamp-file GOLD BFF6-EAC3-F7C1-12A4
/// @file
/// Fakes of the ports of the USB side, for the host tests. Each one
/// writes what it was asked into one shared journal, so that a test can
/// read the order of the calls.
#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "boot/delay.hpp"
#include "boot/reject_restart.hpp"
#include "usb/i_download_gate.hpp"
#include "usb/i_download_reboot.hpp"
#include "usb/i_serial_out.hpp"
#include "usb/i_usb_link.hpp"

namespace usb_test {

/// The calls made, in their order.
using Journal = std::vector<std::string>;

/// A link that notes the calls and answers what the test sets.
// uses-cert: stamp GOLD 3FCA-024A-5212-5786
class FakeLink final : public usb::IUsbLink {
public:
    /// Writes into the journal, which must outlive the fake.
    // uses-cert: stamp GOLD DD69-78B3-CB32-F8D2
    explicit FakeLink(Journal& journal) noexcept : journal_(journal) {}

    /// Notes the call and answers result.
    // uses-cert: stamp GOLD D2B6-63C4-FB14-FEED
    [[nodiscard]] usb::InstallResult install() override
    {
        journal_.emplace_back("install");
        return result;
    }

    /// Notes the call.
    // uses-cert: stamp GOLD FBC7-0CD8-9557-1EB0
    void connect() override { journal_.emplace_back("connect"); }

    /// Notes the call.
    // uses-cert: stamp GOLD A767-BF37-8644-53FA
    void disconnect() override { journal_.emplace_back("disconnect"); }

    /// Notes the call.
    // uses-cert: stamp GOLD 3617-5E09-5B52-AA8F
    void uninstall() override { journal_.emplace_back("uninstall"); }

    /// What the test set.
    // uses-cert: stamp GOLD 0227-AB72-3830-F751
    [[nodiscard]] bool mounted() const override { return isMounted; }

    /// What the test set.
    // uses-cert: stamp GOLD A465-B91B-54DC-78C2
    [[nodiscard]] usb::UsbSpeed speed() const override { return negotiated; }

    /// What install() gives.
    usb::InstallResult result{usb::InstallResult::Installed};
    /// What mounted() gives.
    bool isMounted{false};
    /// What speed() gives.
    usb::UsbSpeed negotiated{usb::UsbSpeed::High};

private:
    Journal& journal_;
};

/// A delay that notes how long it was asked to wait.
// uses-cert: stamp GOLD 6C99-4CF5-C416-03B1
class FakeDelay final : public boot::IDelay {
public:
    /// Writes into the journal, which must outlive the fake.
    // uses-cert: stamp GOLD 59B4-C565-0C33-E2DD
    explicit FakeDelay(Journal& journal) noexcept : journal_(journal) {}

    /// Notes the wait, in milliseconds.
    // uses-cert: stamp GOLD 0295-5F4B-96B2-3DCC
    void wait(core::Delay<core::ms> duration) override
    {
        journal_.push_back("wait " + std::to_string(duration.value()));
    }

private:
    Journal& journal_;
};

/// A quiet that notes the mute and the analog off.
// uses-cert: stamp GOLD 18DC-F07F-5E17-21A6
class FakeQuiet final : public boot::IRestartQuiet {
public:
    /// Writes into the journal, which must outlive the fake.
    // uses-cert: stamp GOLD 55C3-021A-241B-EB78
    explicit FakeQuiet(Journal& journal) noexcept : journal_(journal) {}

    /// Notes the call.
    // uses-cert: stamp GOLD 4A4F-DF64-4200-A030
    void mute() override { journal_.emplace_back("mute"); }

    /// Notes the call.
    // uses-cert: stamp GOLD F984-5ED5-4B02-E042
    void analogOff() override { journal_.emplace_back("analog off"); }

private:
    Journal& journal_;
};

/// A restart into the ROM download that notes it was asked.
// uses-cert: stamp GOLD A85E-F5DE-D97A-050E
class FakeRom final : public usb::IDownloadReboot {
public:
    /// Writes into the journal, which must outlive the fake.
    // uses-cert: stamp GOLD 42AA-7B44-330B-16A5
    explicit FakeRom(Journal& journal) noexcept : journal_(journal) {}

    /// Notes the call; the real one does not come back.
    // uses-cert: stamp GOLD 5528-3EA8-C09A-DECD
    void enter() override { journal_.emplace_back("rom"); }

private:
    Journal& journal_;
};

/// A gate that answers what the test sets.
// uses-cert: stamp GOLD 0211-CC1A-DCF5-7AF0
class OpenGate final : public usb::IDownloadGate {
public:
    /// What the test set.
    // uses-cert: stamp GOLD 459A-3AF8-A466-A5CA
    [[nodiscard]] bool mayEnter() const override { return open; }

    /// Whether the download may start: false during an OTA.
    bool open{true};
};

/// A serial port that keeps the lines written.
// uses-cert: stamp GOLD 9B13-5AAE-6745-FF06
class SerialLines final : public usb::ISerialOut {
public:
    /// Keeps the line.
    // uses-cert: stamp GOLD ABA1-CAD1-B245-0D98
    void writeLine(std::string_view line) override
    {
        written.emplace_back(line);
    }

    /// The lines written, in their order.
    std::vector<std::string> written;
};

}  // namespace usb_test
