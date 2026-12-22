// uses-cert: stamp-file GOLD C912-05EF-F092-2DEA
/// @file
/// The RDS of the fake band: the channels that send a name.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <span>
#include <string_view>

#include "rds_station.hpp"

namespace radio_test {

/// Answers FM_RDS_STATUS on the named channels with one synchronised group
/// of the name, a segment after the other.
// uses-cert: stamp GOLD 10CD-7D6F-BE74-F685
class FakeBandRds {
public:
    /// The channel of these chip units sends this eight-character name.
    // uses-cert: stamp GOLD 9085-62E4-CABC-2863
    void tell(std::uint16_t units, std::string_view name)
    {
        names_[units] = name;
    }

    /// Whether the channel sends a name.
    // uses-cert: stamp GOLD 2CCD-9FC0-2CBE-032B
    [[nodiscard]] bool isNamed(std::uint16_t units) const
    {
        return names_.contains(units);
    }

    /// Writes the next group of a named channel.
    // uses-cert: stamp GOLD 8BF3-428F-A4BF-0500
    void answer(std::uint16_t units, std::span<std::uint8_t> in)
    {
        const RdsFrame frame =
            frameOf(names_.at(units), sent_ % kPsSegmentCount);
        // A short read only asks for CTS: the group stays for the next one.
        if (in.size() >= kRdsReplyLength) {
            ++sent_;
        }
        const auto reply = rdsReply(frame, 1, kFlagSync);
        std::ranges::copy_n(reply.begin(),
                            std::min(reply.size(), in.size()), in.begin());
    }

private:
    /// The 0B group of one segment of the name.
    // uses-cert: stamp GOLD 249C-2D78-7AED-57D4
    [[nodiscard]] static RdsFrame frameOf(std::string_view name,
                                          std::size_t segment)
    {
        return {{kPi, static_cast<std::uint16_t>(kType0B + segment), kPi,
                 pairOf(name, segment * 2)},
                0};
    }

    std::map<std::uint16_t, std::string_view> names_;
    std::size_t sent_ = 0;
};

}  // namespace radio_test
