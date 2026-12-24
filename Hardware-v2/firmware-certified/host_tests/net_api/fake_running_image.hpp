// uses-cert: stamp-file GOLD 35E6-4CA2-C363-105A
/// @file
/// The running image and the station address the version tests answer with.
#pragma once

#include <optional>

#include "api/running_image.hpp"
#include "api/safe_ap_name.hpp"
#include "api/safe_network_status.hpp"
#include "api/site_approval_status.hpp"
#include "api/station_address.hpp"
#include "api/trial_progress.hpp"
#include "boot/boot_constants.hpp"
#include "api_test_constants.hpp"
#include "fake_diag_source.hpp"
#include "release_test_constants.hpp"

namespace api_test {

/// A production image in ota_0, confirmed.
// uses-cert: stamp GOLD A912-D31A-C16A-81C4
inline api::RunningImageView productionImage()
{
    return {api::BoardModel::DigiRadioV2,
            *api::ProjectName::make("digiradio_certified"),
            *api::ImageVersion::make("1.2.0"),
            *api::ImageDigest::fromHex(kDigestHex),
            api::BootSlot::Ota0,
            api::TrialState::Confirmed,
            core::Sha256Digest{kElfBytes}};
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

/// The radio's own access point name, from a chosen MAC.
// uses-cert: stamp GOLD 7F04-A33B-5B3F-E6A8
class FakeSafeApName final : public api::ISafeAccessPointName {
public:
    /// What the port answers.
    std::expected<api::SafeApName, api::PortFailure> answer =
        api::SafeApName::ofSoftApMac(core::MacAddress{kSoftApMac});
    /// The reads made so far.
    mutable DiagRuns reads;

    /// The scripted name.
    [[nodiscard]] std::expected<api::SafeApName, api::PortFailure>
    // uses-cert: stamp GOLD 057D-424C-1A10-E47E
    name() const override
    {
        reads.note();
        return answer;
    }
};

/// Answers the outcome the test chose.
// uses-cert: stamp GOLD 88CD-E1A6-3F8B-3429
class FakeSiteApprovalStatus final : public api::ISiteApprovalStatus {
public:
    /// What the port answers.
    api::SiteApprovalOutcome answer = api::SiteApprovalOutcome::NotChecked;

    /// The scripted outcome.
    // uses-cert: stamp GOLD DFFC-EC6C-7055-5AE9
    [[nodiscard]] api::SiteApprovalOutcome outcome() const noexcept override
    {
        return answer;
    }
};

/// Answers the state of the copy the test chose.
// uses-cert: stamp GOLD 7462-866A-4C8D-615F
class FakeSafeNetworkStatus final : public api::ISafeNetworkStatus {
public:
    /// What the port answers.
    api::SafeNetworkState answer = api::SafeNetworkState::NotTried;

    /// The scripted state.
    // uses-cert: stamp GOLD 880E-DCA2-1361-4204
    [[nodiscard]] api::SafeNetworkState state() const noexcept override
    {
        return answer;
    }
};

/// A trial five minutes in, with two checks still waited for.
// uses-cert: stamp GOLD 99CE-6F12-BD54-BD8F
inline api::TrialProgressView startedTrial()
{
    return {kTrialAudio,
            boot::kConfirmAnalogWindow,
            {*api::CheckName::make("tuner"), *api::CheckName::make("wifi")},
            boot::TrialWaiting::Listening};
}

/// Answers what the test chose.
// uses-cert: stamp GOLD 97A4-D9BF-5C18-46F1
class FakeTrialProgress final : public api::ITrialProgress {
public:
    /// What the port answers.
    std::expected<api::TrialProgressView, api::PortFailure> answer =
        startedTrial();
    /// The reads made so far.
    mutable DiagRuns reads;

    /// The scripted progress.
    [[nodiscard]] std::expected<api::TrialProgressView, api::PortFailure>
    // uses-cert: stamp GOLD 4A90-6247-6E18-A70B
    progress() const override
    {
        reads.note();
        return answer;
    }
};

}  // namespace api_test
