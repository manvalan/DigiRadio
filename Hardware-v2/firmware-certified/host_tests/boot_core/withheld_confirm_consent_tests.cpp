// uses-cert: stamp-file GOLD 02BA-DC2B-CD4D-3F02
/// @file
/// Tests of the consent of the trial image: whatever is asked, it stays
/// Withheld, so the confirm cycle never confirms the image.

#include <optional>

#include <gtest/gtest.h>

#include "boot/confirm_consent.hpp"
#include "boot/withheld_confirm_consent.hpp"

using boot::ConfirmConsent;
using boot::ConsentError;
using boot::ConsentScope;

// uses-cert: stamp GOLD 97C7-E3A7-CFD1-E9F2
TEST(WithheldConfirmConsent, ItIsWithheldByNobodyForTrial)
{
    const boot::WithheldConfirmConsent consent;

    EXPECT_EQ(consent.consent(), ConfirmConsent::Withheld);
    EXPECT_EQ(consent.source(), boot::ConsentSource::None);
    EXPECT_EQ(consent.scope(), ConsentScope::Trial);
    EXPECT_FALSE(consent.refusedByOwner());
}

// uses-cert: stamp GOLD CCF4-49F9-8DE0-8595
TEST(WithheldConfirmConsent, TheOwnerCannotGiveIt)
{
    boot::WithheldConfirmConsent consent;

    const auto given = consent.grant();

    ASSERT_FALSE(given.has_value());
    EXPECT_EQ(given.error(), ConsentError::StoreFailed);
    EXPECT_EQ(consent.consent(), ConfirmConsent::Withheld);
}

// uses-cert: stamp GOLD AF4B-24F9-CB89-2414
TEST(WithheldConfirmConsent, TheSiteCannotGiveIt)
{
    boot::WithheldConfirmConsent consent;

    for (const ConsentScope scope :
         {ConsentScope::Trial, ConsentScope::Release}) {
        const auto given = consent.followSite(scope);
        ASSERT_FALSE(given.has_value());
        EXPECT_EQ(given.error(), ConsentError::StoreFailed);
    }
    EXPECT_EQ(consent.consent(), ConfirmConsent::Withheld);
}

// uses-cert: stamp GOLD 4165-E199-3D4F-1937
TEST(WithheldConfirmConsent, NoYesAndATakingBackAreAccepted)
{
    boot::WithheldConfirmConsent consent;

    EXPECT_TRUE(consent.followSite(std::nullopt).has_value());
    EXPECT_TRUE(consent.withdraw().has_value());
    EXPECT_EQ(consent.consent(), ConfirmConsent::Withheld);
}
