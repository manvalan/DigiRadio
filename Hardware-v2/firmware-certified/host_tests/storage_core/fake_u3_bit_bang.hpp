// uses-cert: stamp-file GOLD 5177-C8E2-1D50-4DFE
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
// uses-cert: stamp GOLD 41F7-76E7-6B9F-D834
class FakeU3BitBang final : public storage::IU3ReadPins {
public:
    /// Notes the claim and answers claimResult.
    // uses-cert: stamp GOLD 2498-03FD-3C42-8560
    [[nodiscard]] platform::PlatformStatus claim() override
    {
        events.emplace_back("claim");
        return claimResult;
    }

    /// Notes the level of CS.
    // uses-cert: stamp GOLD AE47-CA4B-C3A9-7E19
    void setCs(core::PinLevel level) override { note("cs", level); }

    /// Notes that DO is driven.
    // uses-cert: stamp GOLD E920-CF5A-5912-FDC4
    void driveMiso(core::PinLevel level) override { note("drive", level); }

    /// Notes that DO is released.
    // uses-cert: stamp GOLD 9AA8-0869-8CAC-7927
    void releaseMiso() override { events.emplace_back("release"); }

    /// Notes the byte in hex.
    // uses-cert: stamp GOLD C344-3CE6-0C0F-F42F
    void clockOut(std::uint8_t byte) override
    {
        std::ostringstream text;
        text << "out " << std::hex << std::setw(2) << std::setfill('0')
             << static_cast<unsigned>(byte);
        events.push_back(text.str());
    }

    /// Notes a byte read and answers the next of replies, 00 when none.
    // uses-cert: stamp GOLD 4C41-4F79-3ADD-80AA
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
    // uses-cert: stamp GOLD A5EB-32B8-FC2E-909E
    void park() override { events.emplace_back("park"); }

    /// Notes the pull and keeps it for readMiso.
    // uses-cert: stamp GOLD 0ADA-8F85-095C-12EE
    void pullMiso(storage::MisoPull pull) override
    {
        pulled_ = pull;
        constexpr const char* kNames[] = {"none", "down", "up"};
        events.push_back(std::string{"pull "} +
                         kNames[static_cast<int>(pull)]);
    }

    /// down or up, by the pull that is set.
    // uses-cert: stamp GOLD 3E8C-4AF9-373B-D27C
    [[nodiscard]] core::PinLevel readMiso() override
    {
        events.emplace_back("read");
        return pulled_ == storage::MisoPull::Down ? down : up;
    }

    /// Notes the wait.
    // uses-cert: stamp GOLD 9BE1-8EDA-0E53-8560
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
    // uses-cert: stamp GOLD 9C46-5484-F282-1E1E
    void note(const char* word, core::PinLevel level)
    {
        events.push_back(std::string{word} +
                         (level == core::PinLevel::High ? " 1" : " 0"));
    }

    storage::MisoPull pulled_ = storage::MisoPull::None;
};

}  // namespace storage_test
