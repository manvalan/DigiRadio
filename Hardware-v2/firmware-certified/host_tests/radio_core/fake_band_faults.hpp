// uses-cert: stamp-file GOLD C9EC-8514-6601-EF14
/// @file
/// Commands of the fake FM band that the chip refuses, as the Si4684 does
/// with ERR_CMD: one refusal for each fault, on a channel.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "radio/radio_constants.hpp"

namespace radio_test {

/// A command refused once on a channel.
// uses-cert: stamp GOLD 0979-358C-7AD0-864C
struct BandFault {
    /// Opcode of the command.
    std::uint8_t opcode = 0;
    /// The channel, in chip units of 10 kHz.
    std::uint16_t units = 0;
};

/// Refuses each programmed command once, when it is written on its channel:
/// the status that follows has CTS and ERR_CMD.
// uses-cert: stamp GOLD 4E8B-4E4C-9F10-8BAE
class FakeBandFaults {
public:
    /// The next command of this opcode written on this channel is refused.
    // uses-cert: stamp GOLD AC64-4CB1-B599-973F
    void refuseOnce(std::uint8_t opcode, std::uint16_t units)
    {
        due_.push_back({opcode, units});
    }

    /// Takes the command written while the band is on this channel.
    // uses-cert: stamp GOLD 9CCC-C2EF-92AB-41ED
    void note(std::span<const std::uint8_t> out, std::uint16_t tuned)
    {
        const auto found = std::ranges::find_if(
            due_, [&](const BandFault& each) {
                return each.opcode == out.front() && each.units == tuned;
            });
        refusing_ = found != due_.end();
        if (refusing_) {
            due_.erase(found);
        }
    }

    /// Whether the command written last is refused and the reply is long
    /// enough to say so.
    // uses-cert: stamp GOLD 67D5-379F-8BFB-9378
    [[nodiscard]] bool isRefusing(std::span<const std::uint8_t> in) const
    {
        return refusing_ && in.size() > 1;
    }

    /// Writes the refusal into the reply: CTS and ERR_CMD, nothing else.
    // uses-cert: stamp GOLD 6586-8720-9B0E-3FF1
    void refuse(std::span<std::uint8_t> in)
    {
        std::ranges::fill(in.subspan(1), std::uint8_t{0});
        in[1] = radio::kStatusCts | radio::kStatusErrCmd;
        refusing_ = false;
        ++given_;
    }

    /// The refusals given so far.
    // uses-cert: stamp GOLD 21E2-757F-F175-B1AA
    [[nodiscard]] std::size_t given() const noexcept { return given_; }

private:
    std::vector<BandFault> due_;
    bool refusing_ = false;
    std::size_t given_ = 0;
};

}  // namespace radio_test
