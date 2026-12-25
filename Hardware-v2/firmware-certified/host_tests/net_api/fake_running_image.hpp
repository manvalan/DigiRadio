// uses-cert: stamp-file GOLD E45D-8C02-9700-294B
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
// uses-cert: stamp GOLD 2767-FCD4-7675-DBE0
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
// uses-cert: stamp GOLD 5F41-A410-50D3-558A
class FakeRunningImage final : public api::IRunningImage {
public:
    /// What the port answers.
    std::expected<api::RunningImageView, api::PortFailure> answer =
        productionImage();
    /// The reads made so far.
    mutable DiagRuns reads;

    /// The scripted image.
    [[nodiscard]] std::expected<api::RunningImageView, api::PortFailure>
    // uses-cert: stamp GOLD C06F-0542-93E4-2968
    current() const override
    {
        reads.note();
        return answer;
    }
};

/// Answers what the test chose.
// uses-cert: stamp GOLD 68B0-34FA-0791-5E2A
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
    // uses-cert: stamp GOLD CF57-5057-2744-9D95
    address() const override
    {
        reads.note();
        return answer;
    }
};

/// The radio's own access point name, from a chosen MAC.
// uses-cert: stamp GOLD 1F30-2C8B-25C4-CF04
class FakeSafeApName final : public api::ISafeAccessPointName {
public:
    /// What the port answers.
    std::expected<api::SafeApName, api::PortFailure> answer =
        api::SafeApName::ofSoftApMac(core::MacAddress{kSoftApMac});
    /// The reads made so far.
    mutable DiagRuns reads;

    /// The scripted name.
    [[nodiscard]] std::expected<api::SafeApName, api::PortFailure>
    // uses-cert: stamp GOLD 76A0-8F72-70D5-7084
    name() const override
    {
        reads.note();
        return answer;
    }
};

/// Answers the outcome the test chose.
// uses-cert: stamp GOLD 215C-3ED5-416D-9DED
class FakeSiteApprovalStatus final : public api::ISiteApprovalStatus {
public:
    /// What the port answers.
    api::SiteApprovalOutcome answer = api::SiteApprovalOutcome::NotChecked;

    /// The scripted outcome.
    // uses-cert: stamp GOLD 28DC-F139-1A19-B15F
    [[nodiscard]] api::SiteApprovalOutcome outcome() const noexcept override
    {
        return answer;
    }
};

/// Answers the state of the copy the test chose.
// uses-cert: stamp GOLD A5FF-1795-5F98-419F
class FakeSafeNetworkStatus final : public api::ISafeNetworkStatus {
public:
    /// What the port answers.
    api::SafeNetworkState answer = api::SafeNetworkState::NotTried;

    /// The scripted state.
    // uses-cert: stamp GOLD 29C2-F250-E05D-6057
    [[nodiscard]] api::SafeNetworkState state() const noexcept override
    {
        return answer;
    }
};

/// A trial five minutes in, with two checks still waited for.
// uses-cert: stamp GOLD 3B5B-6BFA-D43C-E098
inline api::TrialProgressView startedTrial()
{
    return {kTrialAudio,
            boot::kConfirmAnalogWindow,
            {*api::CheckName::make("tuner"), *api::CheckName::make("wifi")},
            boot::TrialWaiting::Listening};
}

/// Answers what the test chose.
// uses-cert: stamp GOLD F123-6F91-43DF-ACD6
class FakeTrialProgress final : public api::ITrialProgress {
public:
    /// What the port answers.
    std::expected<api::TrialProgressView, api::PortFailure> answer =
        startedTrial();
    /// The reads made so far.
    mutable DiagRuns reads;

    /// The scripted progress.
    [[nodiscard]] std::expected<api::TrialProgressView, api::PortFailure>
    // uses-cert: stamp GOLD 497E-32E2-47DF-DDCA
    progress() const override
    {
        reads.note();
        return answer;
    }
};

}  // namespace api_test
