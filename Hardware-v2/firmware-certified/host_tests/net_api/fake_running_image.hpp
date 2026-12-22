// uses-cert: stamp-file GOLD 4197-E402-D715-48A0
/// @file
/// The running image and the station address the version tests answer with.
#pragma once

#include <optional>

#include "api/running_image.hpp"
#include "api/station_address.hpp"
#include "fake_diag_source.hpp"
#include "release_test_constants.hpp"

namespace api_test {

/// A production image in ota_0, confirmed.
// uses-cert: stamp GOLD 03F3-0EA8-7BFE-E804
inline api::RunningImageView productionImage()
{
    return {api::BoardModel::DigiRadioV2,
            *api::ProjectName::make("digiradio_certified"),
            *api::ImageVersion::make("1.2.0"),
            *api::ImageDigest::fromHex(kDigestHex),
            api::BootSlot::Ota0,
            api::TrialState::Confirmed};
}

/// Answers what the test chose.
// uses-cert: stamp GOLD 51C7-7DD3-BF76-C410
class FakeRunningImage final : public api::IRunningImage {
public:
    /// What the port answers.
    std::expected<api::RunningImageView, api::PortFailure> answer =
        productionImage();
    /// The reads made so far.
    mutable DiagRuns reads;

    /// The scripted image.
    [[nodiscard]] std::expected<api::RunningImageView, api::PortFailure>
    // uses-cert: stamp GOLD 090E-5686-3974-613B
    current() const override
    {
        reads.note();
        return answer;
    }
};

/// Answers what the test chose.
// uses-cert: stamp GOLD C60A-F214-FCDF-5719
class FakeStationAddress final : public api::IStationAddress {
public:
    /// What the port answers.
    std::expected<std::optional<core::Ipv4Address>, api::PortFailure>
        answer = std::optional(core::Ipv4Address{kStationBytes});
    /// The reads made so far.
    mutable DiagRuns reads;

    /// The scripted address.
    [[nodiscard]] std::expected<std::optional<core::Ipv4Address>,
                                api::PortFailure>
    // uses-cert: stamp GOLD 4068-323B-EC2F-FD8D
    address() const override
    {
        reads.note();
        return answer;
    }
};

}  // namespace api_test
