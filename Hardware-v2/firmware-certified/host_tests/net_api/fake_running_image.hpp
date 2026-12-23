// uses-cert: stamp-file GOLD 5762-BEFF-EB11-9E17
/// @file
/// The running image and the station address the version tests answer with.
#pragma once

#include <array>
#include <optional>

#include "api/running_image.hpp"
#include "api/safe_ap_name.hpp"
#include "api/safe_network_status.hpp"
#include "api/site_approval_status.hpp"
#include "api/station_address.hpp"
#include "api/trial_progress.hpp"
#include "api/version_endpoint.hpp"
#include "boot/original_image.hpp"
#include "boot/slot_states.hpp"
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
// uses-cert: stamp GOLD 08B4-A32C-F57B-8769
inline api::TrialProgressView startedTrial()
{
    return {kTrialAudio,
            {*api::CheckName::make("tuner"), *api::CheckName::make("wifi")}};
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

/// Two confirmed slots, booting the first; each answer can be changed.
// uses-cert: stamp GOLD FEBF-0F5D-96D8-7DE2
class FakeSlotStates final : public boot::ISlotStates {
public:
    /// State of each slot; empty when its read fails.
    std::array<std::optional<boot::SlotState>, boot::kOtaSlotCount> states{
        boot::SlotState::Valid, boot::SlotState::Valid};
    /// The boot slot; empty when it cannot be read.
    std::optional<core::SlotIndex> boot =
        core::SlotIndex::fixed(core::Id<core::SlotTag>{0});

    /// The scripted state.
    // uses-cert: stamp GOLD 066C-D33E-B3B7-E995
    [[nodiscard]] std::optional<boot::SlotState> stateOf(
        core::SlotIndex slot) const override
    {
        return states.at(slot.value().value());
    }

    /// The scripted boot slot.
    // uses-cert: stamp GOLD 20CA-7B71-1F0F-ECE3
    [[nodiscard]] std::optional<core::SlotIndex> bootSlot() const override
    {
        return boot;
    }
};

/// What is known of the original image: nothing until the test says.
// uses-cert: stamp GOLD FB10-593D-7770-2EBD
class FakeOriginalImage final : public boot::IOriginalImage {
public:
    /// What the port answers.
    boot::OriginalImage answer{};

    /// The scripted knowledge.
    // uses-cert: stamp GOLD DBEF-2EBB-E0DF-905B
    [[nodiscard]] boot::OriginalImage known() const override
    {
        return answer;
    }
};

/// The fakes of what is read about the images of the flash.
// uses-cert: stamp GOLD 0B73-0B5E-C7E2-333B
struct FlashFakes {
    /// The running image.
    FakeRunningImage image;
    /// What the OTA data says.
    FakeSlotStates states;
    /// What is known of the original.
    FakeOriginalImage original;

    /// The three as the version route takes them.
    // uses-cert: stamp GOLD DA6F-F0BB-0A16-E1F1
    [[nodiscard]] api::ImagePorts ports()
    {
        return {image, states, original};
    }
};

}  // namespace api_test
