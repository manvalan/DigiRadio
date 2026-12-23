// uses-cert: stamp-file GOLD 1456-82B7-313E-F66A
/// @file
/// Test double of the pads of U3 driven by hand: it notes every step.
#pragma once

#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#include "storage/u3_bit_bang.hpp"

namespace storage_test {

/// Records each step as one word and its value.
// uses-cert: stamp GOLD A016-FF4A-63F0-D0D0
class FakeU3BitBang final : public storage::IU3BitBang {
public:
    /// Notes the claim and answers claimResult.
    // uses-cert: stamp GOLD B593-D472-BF95-295D
    [[nodiscard]] platform::PlatformStatus claim() override
    {
        events.emplace_back("claim");
        return claimResult;
    }

    /// Notes the level of CS.
    // uses-cert: stamp GOLD 71BF-AB1C-95F6-CABC
    void setCs(core::PinLevel level) override { note("cs", level); }

    /// Notes that DO is driven.
    // uses-cert: stamp GOLD 7774-A871-1404-3DD7
    void driveMiso(core::PinLevel level) override { note("drive", level); }

    /// Notes that DO is released.
    // uses-cert: stamp GOLD CAB5-5AAB-D64B-C6F6
    void releaseMiso() override { events.emplace_back("release"); }

    /// Notes the byte in hex.
    // uses-cert: stamp GOLD EAA5-78CA-0503-16D4
    void clockOut(std::uint8_t byte) override
    {
        std::ostringstream text;
        text << "out " << std::hex << std::setw(2) << std::setfill('0')
             << static_cast<unsigned>(byte);
        events.push_back(text.str());
    }

    /// Notes the pull and keeps it for readMiso.
    // uses-cert: stamp GOLD 8B6A-C95D-7977-1103
    void pullMiso(storage::MisoPull pull) override
    {
        pulled_ = pull;
        constexpr const char* kNames[] = {"none", "down", "up"};
        events.push_back(std::string{"pull "} +
                         kNames[static_cast<int>(pull)]);
    }

    /// down or up, by the pull that is set.
    // uses-cert: stamp GOLD B860-CE4C-F0CB-410F
    [[nodiscard]] core::PinLevel readMiso() override
    {
        events.emplace_back("read");
        return pulled_ == storage::MisoPull::Down ? down : up;
    }

    /// Notes the wait.
    // uses-cert: stamp GOLD D46D-AB82-6233-E232
    void delay(core::Delay<core::us> time) override
    {
        events.push_back("wait " + std::to_string(time.value()));
    }

    /// Every step so far.
    std::vector<std::string> events;
    /// Answer of claim().
    platform::PlatformStatus claimResult{};
    /// DO under the pull-down.
    core::PinLevel down = core::PinLevel::Low;
    /// DO under the pull-up.
    core::PinLevel up = core::PinLevel::High;

private:
    // uses-cert: stamp GOLD 9A6D-00B8-2D7E-8CB9
    void note(const char* word, core::PinLevel level)
    {
        events.push_back(std::string{word} +
                         (level == core::PinLevel::High ? " 1" : " 0"));
    }

    storage::MisoPull pulled_ = storage::MisoPull::None;
};

}  // namespace storage_test
