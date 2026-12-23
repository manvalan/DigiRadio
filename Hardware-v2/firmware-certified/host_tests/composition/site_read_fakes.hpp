// uses-cert: stamp-file GOLD 88CD-B33F-0813-269A
/// @file
/// Fakes of the tests of the read of the release site: the digest of the
/// image, its state, the station, the slot and a clock moved by hand.
#pragma once

#include <expected>
#include <string>

#include "api/release_constants.hpp"
#include "api/site_approval.hpp"
#include "boot/boot_state_query.hpp"
#include "boot/running_image.hpp"
#include "boot/wifi.hpp"
#include "composition/site_read_job.hpp"
#include "fake_site_fetch.hpp"
#include "manifest_text.hpp"
#include "net_shell/background_job.hpp"
#include "release_test_constants.hpp"

namespace composition_test {

/// The digest the manifest of the tests approves.
// uses-cert: stamp GOLD FAC4-999C-064B-57A0
[[nodiscard]] inline core::Sha256Digest listedDigest()
{
    return api::ImageDigest::fromHex(api_test::kDigestHex)->digest();
}

/// A digest it does not list.
// uses-cert: stamp GOLD B1AE-816F-FBF4-7064
[[nodiscard]] inline core::Sha256Digest otherDigest()
{
    return api::ImageDigest::fromHex(api_test::kOtherDigestHex)->digest();
}

/// A good manifest that lists the given digest as approved.
// uses-cert: stamp GOLD 6062-94FD-E9BB-EF31
[[nodiscard]] inline std::string manifestApproving(std::string_view hex)
{
    api_test::Members members = api_test::goodMembers();
    members["sha256"] = api_test::jsonText(api_test::kOtherDigestHex);
    members["approved"] = "[" + api_test::jsonText(hex) + "]";
    return api_test::bodyOf(members);
}

/// The running image, whose digest may fail to be read.
// uses-cert: stamp GOLD 894C-1035-383F-CB7E
class FakeImageDigest final : public boot::IRunningImage {
public:
    /// What is answered.
    std::expected<core::Sha256Digest, boot::BootError> digest =
        listedDigest();

    /// The chosen answer.
    [[nodiscard]] std::expected<core::Sha256Digest, boot::BootError>
    // uses-cert: stamp GOLD 3503-97CF-B563-D74C
    appendedDigest() const override
    {
        return digest;
    }
};

/// The site, the approval over it and the job under test.
// uses-cert: stamp GOLD 0957-2190-318F-F858
struct JobRig {
    /// The release site.
    api_test::FakeSiteFetch site;
    /// The running image.
    FakeImageDigest image;
    /// The verdict of the manifest.
    api::SiteApproval approval{
        site, {api::BoardModel::DigiRadioV2,
               *api::ProjectName::make(api::kReleaseProjectName)}};
    /// The job under test.
    composition::SiteReadJob job{approval, image};
};

/// The state of the running image.
// uses-cert: stamp GOLD 71A2-2343-17CB-3CC8
class FakeImageState final : public boot::IBootStateQuery {
public:
    /// What is answered.
    boot::BootImageState state = boot::BootImageState::PendingVerify;

    /// The chosen state.
    // uses-cert: stamp GOLD 28F9-D1DA-B5C6-67C0
    [[nodiscard]] boot::BootImageState runningState() const noexcept override
    {
        return state;
    }
};

/// A station whose address says whether the network is up.
// uses-cert: stamp GOLD 5A1F-75C8-3A48-E19D
class FakeStation final : public boot::IWifi {
public:
    /// Empty while the network is down.
    std::string address = "192.168.1.20";

    /// Joins nothing.
    // uses-cert: stamp GOLD B304-268C-5FD8-3882
    [[nodiscard]] std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials& /*credentials*/) override
    {
        return {};
    }

    /// Whether there is an address.
    // uses-cert: stamp GOLD 6A3C-42A4-346F-8264
    [[nodiscard]] bool isConnected() const override
    {
        return !address.empty();
    }

    /// The address.
    // uses-cert: stamp GOLD 14BB-9A9F-481A-3D75
    [[nodiscard]] std::string ipAddress() const override { return address; }
};

/// The slot of the worker: it runs what it takes at once, unless busy.
// uses-cert: stamp GOLD 20FD-6388-AF77-691F
class FakeJobSlot final : public net_shell::IJobSlot {
public:
    /// Refuses every job while set to Busy.
    std::expected<void, api::PortFailure> answer{};

    /// Jobs taken.
    int taken = 0;

    /// Runs the job unless busy.
    // uses-cert: stamp GOLD 05CB-FA04-D218-2D7C
    [[nodiscard]] std::expected<void, api::PortFailure> submitJob(
        net_shell::IBackgroundJob& job) override
    {
        if (answer) {
            ++taken;
            job.run();
        }
        return answer;
    }
};

}  // namespace composition_test
