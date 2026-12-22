// uses-cert: stamp-file GOLD 67DB-D9F5-3496-D033
/// @file
/// Host tests of the consent in NVS, tied to the fingerprint of the image.

#include <array>
#include <cstdint>

#include <gtest/gtest.h>

#include "../boot_core/fakes.hpp"
#include "../boot_core/fakes_io.hpp"
#include "../boot_core/self_test_fixtures.hpp"
#include "../boot_core/test_constants.hpp"
#include "../instant_at.hpp"
#include "boot/boot_constants.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/consent_endpoint.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/nvs_confirm_consent.hpp"
#include "boot_shell/nvs_namespaces.hpp"
#include "core/id_constants.hpp"
#include "fake_esp_nvs_api.hpp"

namespace {

using boot::ConfirmConsent;
using boot_shell_test::FakeEspNvsApi;

/// Fingerprint made of one repeated byte.
// uses-cert: stamp GOLD E6CE-990C-9C0D-1615
core::Sha256Digest digestOf(std::uint8_t fill)
{
    std::array<std::uint8_t, core::kSha256DigestLength> raw{};
    raw.fill(fill);
    return core::Sha256Digest{raw};
}

/// Running image whose fingerprint the test chooses.
// uses-cert: stamp GOLD A92D-3D18-0F2B-3F7C
class FakeApp final : public boot_shell::IEspAppApi {
public:
    /// Installs another image.
    // uses-cert: stamp GOLD 28A8-2E56-77E0-3014
    void install(std::uint8_t fill) noexcept { fill_ = fill; }

    /// Fingerprint of the installed image.
    // uses-cert: stamp GOLD CBB2-7D06-58C4-003B
    [[nodiscard]] core::Sha256Digest runningImageDigest() const override
    {
        return digestOf(fill_);
    }

private:
    std::uint8_t fill_ = 1;
};

/// Fixture: the keeper over the fake NVS and a fake image.
// uses-cert: stamp GOLD AB32-6279-A925-CD57
class NvsConfirmConsentTest : public ::testing::Test {
protected:
    /// Consent of a keeper built and loaded now, as after a restart of an
    /// image in the given state.
    // uses-cert: stamp GOLD 44CC-5EB2-6522-9D53
    ConfirmConsent consentAfterRestart(
        boot::BootImageState running = boot::BootImageState::Valid)
    {
        boot_shell::NvsConfirmConsent keeper{app_, blobs_};
        keeper.load(running);
        return keeper.consent();
    }

    FakeEspNvsApi nvs_;
    FakeApp app_;
    boot_shell::NvsBlobStore blobs_{nvs_, boot_shell::kPlatformNamespace};
    boot_shell::NvsConfirmConsent consent_{app_, blobs_};
};

}  // namespace

// uses-cert: stamp GOLD C9CC-3499-1EE1-9427
TEST_F(NvsConfirmConsentTest, TheDefaultIsWithheld)
{
    EXPECT_EQ(consent_.consent(), ConfirmConsent::Withheld);
    EXPECT_EQ(consentAfterRestart(), ConfirmConsent::Withheld);
}

// uses-cert: stamp GOLD C5D6-31C3-59EE-5E0E
TEST_F(NvsConfirmConsentTest, AConfirmedImageReadsItsConsentAfterARestart)
{
    ASSERT_TRUE(consent_.grant().has_value());
    EXPECT_EQ(consent_.consent(), ConfirmConsent::Granted);
    EXPECT_EQ(consentAfterRestart(), ConfirmConsent::Granted);
}

// uses-cert: stamp GOLD 51CB-22C7-9B09-7DB6
TEST_F(NvsConfirmConsentTest, AnotherImageIsWithheld)
{
    ASSERT_TRUE(consent_.grant().has_value());
    app_.install(2);
    EXPECT_EQ(consentAfterRestart(), ConfirmConsent::Withheld);
}

// uses-cert: stamp GOLD 4812-1D7E-8729-47C0
TEST_F(NvsConfirmConsentTest, ReadingWritesNothing)
{
    consent_.load(boot::BootImageState::Valid);
    static_cast<void>(consent_.consent());
    EXPECT_EQ(nvs_.state.counts.writes, 0);
}

// uses-cert: stamp GOLD 3CE4-F914-59A3-B2E9
TEST_F(NvsConfirmConsentTest, AFailedCommitGivesNoConsent)
{
    nvs_.state.faults.commit = boot_shell::kEspFail;
    const auto given = consent_.grant();
    ASSERT_FALSE(given.has_value());
    EXPECT_EQ(given.error(), boot::ConsentError::StoreFailed);
    EXPECT_EQ(consent_.consent(), ConfirmConsent::Withheld);
}

// uses-cert: stamp GOLD CBEF-354E-DAB3-F7CC
TEST_F(NvsConfirmConsentTest, AShortStoredValueIsWithheld)
{
    const std::array<std::uint8_t, 2> junk{1, 1};
    ASSERT_TRUE(blobs_.write("confirm_sha", junk).has_value());
    EXPECT_EQ(consentAfterRestart(), ConfirmConsent::Withheld);
}

// uses-cert: stamp GOLD 58B8-29AE-D54D-E3E3
TEST_F(NvsConfirmConsentTest, AWithdrawnConsentStaysWithheld)
{
    ASSERT_TRUE(consent_.grant().has_value());
    ASSERT_TRUE(consent_.withdraw().has_value());
    EXPECT_EQ(consent_.consent(), ConfirmConsent::Withheld);
    EXPECT_EQ(consentAfterRestart(), ConfirmConsent::Withheld);
}

// uses-cert: stamp GOLD 2040-A966-AA54-9281
TEST_F(NvsConfirmConsentTest, AFailedWithdrawalStillWithholds)
{
    ASSERT_TRUE(consent_.grant().has_value());
    nvs_.state.faults.commit = boot_shell::kEspFail;
    const auto taken = consent_.withdraw();
    ASSERT_FALSE(taken.has_value());
    EXPECT_EQ(taken.error(), boot::ConsentError::StoreFailed);
    EXPECT_EQ(consent_.consent(), ConfirmConsent::Withheld);
}

/// An image on trial never gets back the consent of an earlier boot, even
/// after a rollback and a new upload of the same binary.
// uses-cert: stamp GOLD F751-84DF-790F-6FCA
TEST_F(NvsConfirmConsentTest, AnImageNotConfirmedStartsWithheld)
{
    ASSERT_TRUE(consent_.grant().has_value());
    EXPECT_EQ(consentAfterRestart(boot::BootImageState::PendingVerify),
              ConfirmConsent::Withheld);
    EXPECT_EQ(consentAfterRestart(boot::BootImageState::Other),
              ConfirmConsent::Withheld);
}

namespace {

/// A second boot of an image on trial, after a consent given in the first:
/// the real keeper under the real cycle and route.
// uses-cert: stamp GOLD 1B2B-A3E9-81F6-6E78
class SecondBootTest : public NvsConfirmConsentTest {
protected:
    /// Gives the consent in the first boot, restarts, and matures the hour
    /// with every check passed.
    // uses-cert: stamp GOLD E313-D2CC-66A0-F799
    SecondBootTest()
    {
        static_cast<void>(consent_.grant());
        rebooted_.load(boot::BootImageState::PendingVerify);
        boot::HealthReport report{};
        report.snapshot = boot::HealthSnapshot{
            test_time::at(boot_test::kOneHourMs), true, true, false,
            boot::HistoryHealth::Ok};
        health_.setReport(report);
        selfTest_.setReport(fixtures::passedReport());
        board_.stability.record(boot::StableWrite::Recorded);
        board_.analog.powerOn();
        board_.window.observe(boot::sampleOf(board_.analog),
                              test_time::at(core::Delay<core::ms>{0}));
    }

    /// One cycle step at the matured hour.
    // uses-cert: stamp GOLD E665-5CE9-D1CC-641F
    void stepAtTheHour()
    {
        static_cast<void>(
            cycle_.step(test_time::at(boot_test::kOneHourMs)));
    }

    boot_shell::NvsConfirmConsent rebooted_{app_, blobs_};
    fakes::CallLog log_;
    fakes::FakeHealthSource health_;
    fakes::FakeSelfTestSource selfTest_;
    fakes::FakeBootControl control_{log_};
    fakes::FakeConfirmation board_;
    boot::ConfirmCycle cycle_{
        boot::ConfirmSources{
            health_, selfTest_, control_,
            boot::ConfirmConditions{board_.analog, board_.window, rebooted_,
                                    board_.progress, board_.stability}},
        boot::kConfirmAnalogWindow};
};

}  // namespace

// uses-cert: stamp GOLD 7CFB-978C-F8EB-F21A
TEST_F(SecondBootTest, TheEarlierConsentConfirmsNothing)
{
    stepAtTheHour();
    stepAtTheHour();
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
}

// uses-cert: stamp GOLD E695-3D2F-02E0-33FD
TEST_F(SecondBootTest, ANewConsentAtTheMaturedHourConfirms)
{
    stepAtTheHour();
    boot::ConsentEndpoint endpoint{rebooted_, board_.progress};
    const boot::HttpRequest post{boot::HttpMethod::Post,
                                 boot::kConfirmConsentPath, ""};
    EXPECT_EQ(endpoint.handle(post).status, boot::HttpStatus::Ok);
    stepAtTheHour();
    EXPECT_EQ(log_.countOf("control.confirm"), 1U);
}

