// uses-cert: stamp-file GOLD AE98-0BB1-BEBD-42A2
/// @file
/// RDS of the fake band: a name per channel, after some looks.
#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string_view>

#include "fake_band.hpp"
#include "radio/station_identity.hpp"

namespace radio_test {

/// The RDS of one programmed channel.
// uses-cert: stamp GOLD 65A0-1A23-E4D2-1155
struct BandRds {
    /// Its PS.
    std::string_view name;
    /// Looks before the PS is complete.
    std::size_t looks = 0;
    /// Its PI.
    std::optional<radio::RdsProgramId> programId{};
};

/// Without a programmed channel it is never synchronised.
// uses-cert: stamp GOLD 9311-13E8-E46A-2914
class FakeIdentity final : public radio::IStationIdentity {
public:
    /// Reads the channel this band is tuned to.
    // uses-cert: stamp GOLD D316-597E-B7BF-C398
    void useBand(const FakeBand& band) noexcept { band_ = &band; }

    /// Programs the RDS of a channel.
    // uses-cert: stamp GOLD 65B6-1879-340E-7F0A
    void tell(std::uint16_t units, const BandRds& rds) { rds_[units] = rds; }

    /// Counts a look.
    // uses-cert: stamp GOLD 27CD-99CB-2E07-2EAF
    [[nodiscard]] radio::RadioStatus pollRds() override
    {
        const std::uint16_t now = band_ == nullptr ? 0 : band_->tuned();
        looks_ = now == channel_ ? looks_ + 1 : 0;
        channel_ = now;
        return {};
    }

    /// Synced on a programmed channel.
    // uses-cert: stamp GOLD 38F8-5904-8E93-435A
    [[nodiscard]] radio::RdsPresence presence() const override
    {
        return rds_.contains(channel_) ? radio::RdsPresence::Synced
                                       : radio::RdsPresence::None;
    }

    /// The PI programmed.
    // uses-cert: stamp GOLD 2617-72AB-0D76-17CD
    [[nodiscard]] std::optional<radio::RdsProgramId> programId()
        const override
    {
        const auto found = rds_.find(channel_);
        return found == rds_.end() ? std::nullopt : found->second.programId;
    }

    /// The PS, once enough looks were made.
    // uses-cert: stamp GOLD 93A9-79F4-21B5-79B8
    [[nodiscard]] std::optional<radio::StationText> name() const override
    {
        const auto found = rds_.find(channel_);
        if (found == rds_.end() || looks_ < found->second.looks) {
            return std::nullopt;
        }
        return radio::StationText::fitted(found->second.name);
    }

private:
    const FakeBand* band_ = nullptr;
    std::map<std::uint16_t, BandRds> rds_;
    std::uint16_t channel_ = 0;
    std::size_t looks_ = 0;
};

}  // namespace radio_test
