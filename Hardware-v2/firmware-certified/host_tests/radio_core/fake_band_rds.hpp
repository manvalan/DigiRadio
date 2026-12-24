// uses-cert: stamp-file GOLD DB21-4BB6-E23D-CBF7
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
// uses-cert: stamp GOLD 79C1-A465-473F-E121
class FakeBandRds {
public:
    /// The channel of these chip units sends this eight-character name.
    // uses-cert: stamp GOLD 33EC-6D5B-1238-4058
    void tell(std::uint16_t units, std::string_view name)
    {
        names_[units] = name;
    }

    /// The channel of these chip units sends this PI and, in 0A groups,
    /// this pair of AF codes.
    // uses-cert: stamp GOLD 8402-8489-5CC4-AE04
    void identify(std::uint16_t units, std::uint16_t pi, std::uint16_t codes)
    {
        ids_[units] = {pi, codes};
    }

    /// Whether the channel sends RDS.
    // uses-cert: stamp GOLD 055C-09E7-EE31-58FD
    [[nodiscard]] bool isNamed(std::uint16_t units) const
    {
        return names_.contains(units) || ids_.contains(units);
    }

    /// Writes the next group of a named channel.
    // uses-cert: stamp GOLD A284-1678-C619-D0FD
    void answer(std::uint16_t units, std::span<std::uint8_t> in)
    {
        const RdsFrame frame = frameFor(units);
        // A short read only asks for CTS: the group stays for the next one.
        if (in.size() >= kRdsReplyLength) {
            ++sent_;
        }
        const auto reply = rdsReply(frame, 1, kFlagSync);
        std::ranges::copy_n(reply.begin(),
                            std::min(reply.size(), in.size()), in.begin());
    }

private:
    /// PI and AF codes of a channel.
    // uses-cert: stamp GOLD 7C88-A4CF-0744-41C9
    struct Identity {
        std::uint16_t pi;
        std::uint16_t codes;
    };

    /// The next group of a channel.
    // uses-cert: stamp GOLD DA83-70C8-13C6-70A5
    [[nodiscard]] RdsFrame frameFor(std::uint16_t units) const
    {
        const auto found = ids_.find(units);
        if (found != ids_.end()) {
            return {{found->second.pi, kType0A, found->second.codes, 0}, 0};
        }
        return frameOf(names_.at(units), sent_ % kPsSegmentCount);
    }

    /// The 0B group of one segment of the name.
    // uses-cert: stamp GOLD F1F4-12CF-8F20-3046
    [[nodiscard]] static RdsFrame frameOf(std::string_view name,
                                          std::size_t segment)
    {
        return {{kPi, static_cast<std::uint16_t>(kType0B + segment), kPi,
                 pairOf(name, segment * 2)},
                0};
    }

    std::map<std::uint16_t, std::string_view> names_;
    std::map<std::uint16_t, Identity> ids_;
    std::size_t sent_ = 0;
};

}  // namespace radio_test
