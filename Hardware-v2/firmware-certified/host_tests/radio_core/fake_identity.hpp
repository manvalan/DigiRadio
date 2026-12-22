// uses-cert: stamp-file GOLD D245-F450-94C6-4CE1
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
// uses-cert: stamp GOLD 9F24-5CF1-83CB-A4FC
struct BandRds {
    /// Its PS.
    std::string_view name;
    /// Looks before the PS is complete.
    std::size_t looks = 0;
    /// Its PI.
    std::optional<radio::RdsProgramId> programId{};
};

/// Without a programmed channel it is never synchronised.
// uses-cert: stamp GOLD 954C-71DD-516C-B826
class FakeIdentity final : public radio::IStationIdentity {
public:
    /// Reads the channel this band is tuned to.
    // uses-cert: stamp GOLD 04D2-983F-5FC4-BBEE
    void useBand(const FakeBand& band) noexcept { band_ = &band; }

    /// Programs the RDS of a channel.
    // uses-cert: stamp GOLD 9C30-CCED-3ED5-7B92
    void tell(std::uint16_t units, const BandRds& rds) { rds_[units] = rds; }

    /// Counts a look.
    // uses-cert: stamp GOLD 333E-9307-20D3-6117
    [[nodiscard]] radio::RadioStatus pollRds() override
    {
        const std::uint16_t now = band_ == nullptr ? 0 : band_->tuned();
        looks_ = now == channel_ ? looks_ + 1 : 0;
        channel_ = now;
        return {};
    }

    /// Synced on a programmed channel.
    // uses-cert: stamp GOLD 3816-7998-AE66-CC9B
    [[nodiscard]] radio::RdsPresence presence() const override
    {
        return rds_.contains(channel_) ? radio::RdsPresence::Synced
                                       : radio::RdsPresence::None;
    }

    /// The PI programmed.
    // uses-cert: stamp GOLD 0C15-B6E8-51BD-D1EB
    [[nodiscard]] std::optional<radio::RdsProgramId> programId()
        const override
    {
        const auto found = rds_.find(channel_);
        return found == rds_.end() ? std::nullopt : found->second.programId;
    }

    /// The PS, once enough looks were made.
    // uses-cert: stamp GOLD BFF3-AF38-4EF2-0171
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
