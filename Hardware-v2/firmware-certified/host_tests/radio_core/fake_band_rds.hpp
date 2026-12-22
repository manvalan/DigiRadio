// uses-cert: stamp-file GOLD BC78-3BFF-6D83-FAB1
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
// uses-cert: stamp GOLD 21C8-0C23-F999-5A55
class FakeBandRds {
public:
    /// The channel of these chip units sends this eight-character name.
    // uses-cert: stamp GOLD 9085-62E4-CABC-2863
    void tell(std::uint16_t units, std::string_view name)
    {
        names_[units] = name;
    }

    /// The channel of these chip units sends this PI and, in 0A groups,
    /// this pair of AF codes.
    // uses-cert: stamp GOLD 1741-0DEC-1E67-0CB1
    void identify(std::uint16_t units, std::uint16_t pi, std::uint16_t codes)
    {
        ids_[units] = {pi, codes};
    }

    /// Whether the channel sends RDS.
    // uses-cert: stamp GOLD 300A-A5A0-5F81-4DBF
    [[nodiscard]] bool isNamed(std::uint16_t units) const
    {
        return names_.contains(units) || ids_.contains(units);
    }

    /// Writes the next group of a named channel.
    // uses-cert: stamp GOLD 9070-C115-B1E1-0D7A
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
    // uses-cert: stamp GOLD 2084-A619-A680-1AC3
    struct Identity {
        std::uint16_t pi;
        std::uint16_t codes;
    };

    /// The next group of a channel.
    // uses-cert: stamp GOLD 820D-B322-2914-87BF
    [[nodiscard]] RdsFrame frameFor(std::uint16_t units) const
    {
        const auto found = ids_.find(units);
        if (found != ids_.end()) {
            return {{found->second.pi, kType0A, found->second.codes, 0}, 0};
        }
        return frameOf(names_.at(units), sent_ % kPsSegmentCount);
    }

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
    std::map<std::uint16_t, Identity> ids_;
    std::size_t sent_ = 0;
};

}  // namespace radio_test
