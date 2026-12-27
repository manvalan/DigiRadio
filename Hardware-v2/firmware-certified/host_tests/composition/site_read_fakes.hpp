// uses-cert: stamp-file GOLD 7769-BCE6-CD3C-F040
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
// uses-cert: stamp GOLD 9B3F-F891-DD20-B626
[[nodiscard]] inline core::Sha256Digest listedDigest()
{
    return api::ImageDigest::fromHex(api_test::kDigestHex)->digest();
}

/// A digest it does not list.
// uses-cert: stamp GOLD A2DB-843C-5379-E5CE
[[nodiscard]] inline core::Sha256Digest otherDigest()
{
    return api::ImageDigest::fromHex(api_test::kOtherDigestHex)->digest();
}

/// A good manifest that lists the given digest as approved.
// uses-cert: stamp GOLD 0128-F1DC-3175-4A52
[[nodiscard]] inline std::string manifestApproving(std::string_view hex)
{
    api_test::Members members = api_test::goodMembers();
    members["sha256"] = api_test::jsonText(api_test::kOtherDigestHex);
    members["approved"] = "[" + api_test::jsonText(hex) + "]";
    return api_test::bodyOf(members);
}

/// A good manifest that lists the given digest as approved and released.
// uses-cert: stamp GOLD C41A-1F44-1415-7982
[[nodiscard]] inline std::string manifestReleasing(std::string_view hex)
{
    api_test::Members members = api_test::goodMembers();
    members["sha256"] = api_test::jsonText(api_test::kOtherDigestHex);
    members["approved"] = "[" + api_test::jsonText(hex) + "]";
    members["released"] = members["approved"];
    return api_test::bodyOf(members);
}

/// The running image, whose digest may fail to be read.
// uses-cert: stamp GOLD 9E9D-890A-6C22-8BEA
class FakeImageDigest final : public boot::IRunningImage {
public:
    /// What is answered.
    std::expected<core::Sha256Digest, boot::BootError> digest =
        listedDigest();

    /// The chosen answer.
    [[nodiscard]] std::expected<core::Sha256Digest, boot::BootError>
    // uses-cert: stamp GOLD 30B4-F216-E301-36CE
    appendedDigest() const override
    {
        return digest;
    }
};

/// The site, the approval over it and the job under test.
// uses-cert: stamp GOLD 7BD1-FD94-69DD-9D4F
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
// uses-cert: stamp GOLD BC4F-5F67-3EAD-5E20
class FakeImageState final : public boot::IBootStateQuery {
public:
    /// What is answered.
    boot::BootImageState state = boot::BootImageState::PendingVerify;

    /// The chosen state.
    // uses-cert: stamp GOLD 034F-AF47-4B07-26E5
    [[nodiscard]] boot::BootImageState runningState() const noexcept override
    {
        return state;
    }
};

/// A station whose address says whether the network is up.
// uses-cert: stamp GOLD 8188-3939-0CC6-7F6B
class FakeStation final : public boot::IWifi {
public:
    /// Empty while the network is down.
    std::string address = "192.168.1.20";

    /// Joins nothing.
    // uses-cert: stamp GOLD 724A-754B-0237-E317
    [[nodiscard]] std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials& /*credentials*/) override
    {
        return {};
    }

    /// Whether there is an address.
    // uses-cert: stamp GOLD 374E-955B-DABB-AED9
    [[nodiscard]] bool isConnected() const override
    {
        return !address.empty();
    }

    /// The address.
    // uses-cert: stamp GOLD 9DBE-81DD-D7BE-1628
    [[nodiscard]] std::string ipAddress() const override { return address; }
};

/// The slot of the worker: it runs what it takes at once, unless busy.
// uses-cert: stamp GOLD F364-C2CF-B84C-D524
class FakeJobSlot final : public net_shell::IJobSlot {
public:
    /// Refuses every job while set to Busy.
    std::expected<void, api::PortFailure> answer{};

    /// Jobs taken.
    int taken = 0;

    /// Runs the job unless busy.
    // uses-cert: stamp GOLD F657-CCAE-9F86-ADFF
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
