// uses-cert: stamp-file GOLD 5685-161D-12E1-EDCA
/// @file
/// Host tests of the consent in NVS, tied to the fingerprint of the image.

#include <array>
#include <cstdint>

#include <gtest/gtest.h>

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
// uses-cert: stamp GOLD 92B3-D4AB-5C0C-C5DB
class NvsConfirmConsentTest : public ::testing::Test {
protected:
    /// Consent of a keeper built and loaded now, as after a restart.
    // uses-cert: stamp GOLD 8BA2-6652-3BBF-55E3
    ConfirmConsent consentAfterRestart()
    {
        boot_shell::NvsConfirmConsent keeper{app_, blobs_};
        keeper.load();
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

// uses-cert: stamp GOLD AE1E-C940-3D51-8168
TEST_F(NvsConfirmConsentTest, AGivenConsentSurvivesARestart)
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

// uses-cert: stamp GOLD 2F84-06E7-E032-9093
TEST_F(NvsConfirmConsentTest, ReadingWritesNothing)
{
    consent_.load();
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
