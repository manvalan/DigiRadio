// uses-cert: stamp-file GOLD 9AA2-A567-7723-079D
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
// uses-cert: stamp GOLD AE86-4D48-CB92-5611
class FakeU3BitBang final : public storage::IU3ReadPins {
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

    /// Notes a byte read and answers the next of replies, 00 when none.
    // uses-cert: stamp GOLD C300-4033-93D5-69B2
    [[nodiscard]] std::uint8_t clockIn() override
    {
        events.emplace_back("in");
        if (replies.empty()) {
            return 0;
        }
        const std::uint8_t next = replies.front();
        replies.erase(replies.begin());
        return next;
    }

    /// Notes that the pads are let go.
    // uses-cert: stamp GOLD C52D-E8DA-1635-9FC6
    void park() override { events.emplace_back("park"); }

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

    /// Bytes that U3 answers, first to last.
    std::vector<std::uint8_t> replies;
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
