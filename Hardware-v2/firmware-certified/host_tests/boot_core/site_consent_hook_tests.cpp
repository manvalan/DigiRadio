// uses-cert: stamp-file GOLD 968C-924B-A416-C8E5
/// @file
/// Host tests of the consent from the release site: asked at every step until
/// the yes, only on trial, after the hour, the checks and the network.

#include <cstddef>
#include <future>
#include <optional>
#include <thread>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/confirm_section.hpp"
#include "boot/consent_endpoint.hpp"
#include "boot/health_report.hpp"
#include "boot/self_test_report.hpp"
#include "boot_shell/esp_app_api.hpp"
#include "fake_confirmation.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "self_test_fixtures.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"
#include "site_consent_fixture.hpp"

namespace {

using site_consent_test::Network;
using site_consent_test::SiteConsentTest;
using site_consent_test::hourlyHealth;
using test_time::at;

/// A board that tells the two digests of its image apart: the ELF one of
/// the descriptor and the one appended to the binary.
// uses-cert: stamp GOLD E38D-F7B4-24C9-73DB
class TwoDigestBoard final : public boot_shell::IEspAppApi,
                             public boot::IRunningImage {
public:
    /// The ELF digest of the descriptor.
    // uses-cert: stamp GOLD 9334-953D-49AF-564E
    [[nodiscard]] core::Sha256Digest runningImageDigest() const override
    {
        std::array<std::uint8_t, core::Sha256Tag::kLength> raw{};
        raw.fill(boot_test::kElfImageByte);
        return core::Sha256Digest{raw};
    }

    /// The digest appended to the binary.
    [[nodiscard]] std::expected<core::Sha256Digest, boot::BootError>
    // uses-cert: stamp GOLD 88C9-F764-C5E6-E269
    appendedDigest() const override
    {
        return fakes::runningImage();
    }
};

/// Clock that stays at the start.
// uses-cert: stamp GOLD 8FEC-888A-C923-FF82
class StartClock final : public core::IMonotonicClock {
public:
    /// The start.
    // uses-cert: stamp GOLD 0140-8D5A-41E2-D824
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return at(core::Delay<core::ms>{0});
    }
};

/// What another thread found of the progress while the site was asked.
enum class SeenProgress { NotAsked, Free, Held };

/// Approval that, while it is asked, lets another thread take the progress,
/// as the consent route does.
// uses-cert: stamp GOLD 9D14-06BD-99D8-F3A9
class ProgressProbingApproval final : public boot::IImageApproval {
public:
    /// Probes this progress.
    // uses-cert: stamp GOLD EBC9-1541-B8B1-4575
    explicit ProgressProbingApproval(boot::ConfirmProgress& progress)
        : progress_(progress)
    {
    }

    /// Withheld, after the probe of the progress.
    // uses-cert: stamp GOLD 9F15-EE9A-7B44-8BFB
    [[nodiscard]] boot::ApprovalVerdict approvalOf(
        const core::Sha256Digest&) const override
    {
        probe();
        return boot::ApprovalVerdict::Withheld;
    }

    /// What the probe found.
    // uses-cert: stamp GOLD A7FD-116C-B937-F54A
    [[nodiscard]] SeenProgress seen() const noexcept { return seen_; }

private:
    /// Keeps the thread: it ends only once the progress is released.
    // uses-cert: stamp GOLD EFE9-FDEC-3ECA-A558
    void probe() const
    {
        taker_ = std::async(std::launch::async, [this] {
            const auto held = progress_.hold();
        });
        const auto state = taker_.wait_for(boot_test::kProgressProbeWait);
        seen_ = state == std::future_status::ready ? SeenProgress::Free
                                                   : SeenProgress::Held;
    }

    boot::ConfirmProgress& progress_;
    mutable std::future<void> taker_;
    mutable SeenProgress seen_ = SeenProgress::NotAsked;
};


}  // namespace

// uses-cert: stamp GOLD B73C-9F8B-E739-B420
TEST_F(SiteConsentTest, AValidImageIsNeverAskedAbout)
{
    board_.image.setState(boot::BootImageState::Valid);
    stepOften();
    EXPECT_EQ(board_.site.approval.reads(), 0U);
}

/// Changed by the v0.14.2 (§3.3-bis of the plan): the site was not read
/// here, so a released image showed the hour until it confirmed at five
/// minutes. It is now read to show its window, and still gives no consent.
// uses-cert: stamp GOLD 8126-7DD4-56C8-2128
TEST_F(SiteConsentTest, WithTheNetworkDownTheSiteGivesNoConsent)
{
    health_.setReport(hourlyHealth(Network::Down));
    board_.site.approval.approve();
    stepOften();
    EXPECT_EQ(board_.consent.writes(), 0U);
    EXPECT_EQ(board_.site.hook.answer(), boot::SiteAnswer::NotAsked);
}

/// Changed by the v0.14.2 (§3.3-bis of the plan): the site was not read
/// here, so a released image showed the hour until it confirmed at five
/// minutes. It is now read to show its window, and still gives no consent.
// uses-cert: stamp GOLD 497D-553E-D86A-E050
TEST_F(SiteConsentTest, BeforeTheShortWindowTheSiteGivesNoConsent)
{
    board_.progress.publish(boot::ConfirmReadiness::NotReady);
    board_.site.approval.release();
    board_.site.hook.followSite();
    EXPECT_EQ(board_.consent.writes(), 0U);
    EXPECT_EQ(board_.site.hook.answer(), boot::SiteAnswer::NotAsked);
    EXPECT_EQ(board_.site.hook.foreseenScope(), boot::ConsentScope::Release);
}

// uses-cert: stamp GOLD 20C7-358C-9141-0E7D
TEST_F(SiteConsentTest, AfterTheShortWindowTheSiteIsAsked)
{
    board_.progress.publish(boot::ConfirmReadiness::Asking);
    board_.site.hook.followSite();
    EXPECT_EQ(board_.site.approval.reads(), 1U);
}

// uses-cert: stamp GOLD 94A8-06E3-B848-AC62
TEST_F(SiteConsentTest, AReadyBoardAsksAtEveryStepWhileThereIsNoYes)
{
    stepOften();
    EXPECT_EQ(board_.site.approval.reads(), boot_test::kRaceRounds);
    EXPECT_TRUE(board_.site.approval.askedTheRunningImage());
}

// uses-cert: stamp GOLD 855B-8CA6-6465-8622
TEST_F(SiteConsentTest, TheDigestIsReadOnceForAllTheQuestions)
{
    stepOften();
    EXPECT_EQ(board_.site.image.reads(), 1U);
    EXPECT_EQ(board_.site.approval.reads(), boot_test::kRaceRounds);
}

// uses-cert: stamp GOLD FC19-740E-3AC2-CECE
TEST_F(SiteConsentTest, ALateYesIsReadAndGivesTheConsentOnce)
{
    step();
    step();
    EXPECT_EQ(board_.site.approval.reads(), 2U);
    EXPECT_EQ(board_.consent.writes(), 0U);
    EXPECT_EQ(board_.site.hook.answer(), boot::SiteAnswer::Withheld);
    board_.site.approval.approve();
    step();
    EXPECT_EQ(board_.consent.writes(), 1U);
    EXPECT_EQ(board_.site.hook.answer(), boot::SiteAnswer::Approved);
}

/// Changed by the v0.14.2: the first yes ended the questions, so a release
/// or a withdrawal during the trial was never seen. The site is now asked
/// until the confirmation, and a steady yes writes the consent once.
// uses-cert: stamp GOLD FBE6-E076-E8C9-D5F0
TEST_F(SiteConsentTest, AfterTheYesTheSiteIsAskedAndTheConsentWrittenOnce)
{
    board_.site.approval.approve();
    board_.progress.publish(boot::ConfirmReadiness::Ready);
    board_.site.hook.followSite();
    board_.site.hook.followSite();
    EXPECT_EQ(board_.site.approval.reads(), 2U);
    EXPECT_EQ(board_.consent.writes(), 1U);
}

// uses-cert: stamp GOLD C7CB-987A-ECD7-170B
TEST_F(SiteConsentTest, AnApprovalGivesTheConsentThatTheNextStepUses)
{
    board_.site.approval.approve();
    step();
    EXPECT_EQ(board_.consent.consent(), boot::ConfirmConsent::Granted);
    EXPECT_EQ(confirmations(), 0U);
    step();
    EXPECT_EQ(confirmations(), 1U);
}

// uses-cert: stamp GOLD FB65-7A1C-3DD7-EAAF
TEST_F(SiteConsentTest, AnApprovalStillNeedsTheOtherConditions)
{
    board_.site.approval.approve();
    step();
    board_.analog.powerOff();
    stepOften();
    EXPECT_EQ(confirmations(), 0U);
}

// uses-cert: stamp GOLD 4C95-522A-0F88-75BD
TEST_F(SiteConsentTest, AWithheldAnswerGivesNoConsent)
{
    stepOften();
    EXPECT_EQ(board_.consent.writes(), 0U);
    EXPECT_EQ(confirmations(), 0U);
    EXPECT_EQ(board_.site.hook.answer(), boot::SiteAnswer::Withheld);
}

// uses-cert: stamp GOLD 83C9-5925-0A1D-2A68
TEST_F(SiteConsentTest, TheOwnerCanTakeTheApprovedConsentBack)
{
    board_.site.approval.approve();
    step();
    boot::ConsentEndpoint endpoint{board_.consent, board_.progress};
    const auto answered = endpoint.handle(boot::HttpRequest{
        boot::HttpMethod::Post, boot::kConfirmConsentPath, "withheld"});
    EXPECT_EQ(answered.status, boot::HttpStatus::Ok);
    stepOften();
    EXPECT_EQ(board_.consent.consent(), boot::ConfirmConsent::Withheld);
    EXPECT_EQ(confirmations(), 0U);
    EXPECT_EQ(board_.consent.writes(), 2U);
}

// uses-cert: stamp GOLD 7946-7B1E-508C-C9C8
TEST_F(SiteConsentTest, AConsentThatCannotBeKeptReadsWithheld)
{
    board_.consent.failGrant();
    board_.site.approval.approve();
    stepOften();
    EXPECT_EQ(board_.site.hook.answer(), boot::SiteAnswer::Withheld);
    EXPECT_EQ(confirmations(), 0U);
}

// uses-cert: stamp GOLD 5F4C-D3F6-7ADD-6EBF
TEST_F(SiteConsentTest, ANewBootAsksAgain)
{
    step();
    fakes::FakeSite nextBoot{board_.consent, board_.progress};
    nextBoot.hook.followSite();
    EXPECT_EQ(nextBoot.approval.reads(), 1U);
}

// uses-cert: stamp GOLD 930B-21A3-2549-C551
TEST_F(SiteConsentTest, TheSiteIsAskedAboutTheAppendedNotTheElfDigest)
{
    const TwoDigestBoard two;
    boot::SiteConsentHook hook{boot::SiteConsentParts{
        board_.site.approval, board_.consent, board_.progress, two,
        boot::ReleaseVersion::of(boot_test::kCleanVersionText)}};
    board_.progress.publish(boot::ConfirmReadiness::Ready);
    hook.followSite();
    EXPECT_TRUE(board_.site.approval.askedTheRunningImage());
    EXPECT_NE(two.runningImageDigest(), fakes::runningImage());
}

// uses-cert: stamp GOLD 777B-1511-8E8E-38E1
TEST_F(SiteConsentTest, ADigestThatCannotBeReadGivesNoConsent)
{
    board_.site.image.failRead();
    board_.site.approval.approve();
    stepOften();
    EXPECT_EQ(board_.site.approval.reads(), 0U);
    EXPECT_EQ(board_.consent.writes(), 0U);
    EXPECT_EQ(confirmations(), 0U);
    const StartClock clock;
    const boot::ConfirmSection section{
        boot::ConfirmReadings{board_.window, board_.consent,
                              board_.stability, board_.site.hook,
                              board_.progress},
        clock};
    EXPECT_NE(section.renderValue().value().text().find(
                  "\"confirm_site\":\"withheld\""),
              std::string_view::npos);
}

// uses-cert: stamp GOLD BC46-DA61-E3FB-1565
TEST_F(SiteConsentTest, AFailedDigestReadIsNotTriedAgainInThisBoot)
{
    board_.site.image.failRead();
    board_.site.approval.approve();
    step();
    board_.site.image.healRead();
    stepOften();
    EXPECT_EQ(board_.site.approval.reads(), 0U);
    EXPECT_EQ(board_.site.hook.answer(), boot::SiteAnswer::Withheld);
}

/// The consent route and the cycle change the consent while they hold the
/// progress: so does the hook.
// uses-cert: stamp GOLD FD0F-5330-94BF-C838
TEST_F(SiteConsentTest, TheConsentWaitsForTheHeldProgress)
{
    board_.site.approval.approve();
    board_.progress.publish(boot::ConfirmReadiness::Ready);
    auto held = board_.progress.hold();
    std::jthread task{[this] { board_.site.hook.followSite(); }};
    std::this_thread::sleep_for(boot_test::kRaceWindow);
    EXPECT_EQ(board_.consent.consent(), boot::ConfirmConsent::Withheld);
    held.unlock();
    task.join();
    EXPECT_EQ(board_.consent.consent(), boot::ConfirmConsent::Granted);
}

/// A slow site must not hold the consent route: the read of the site is made
/// with the progress released.
// uses-cert: stamp GOLD 46BE-F8D8-AD7B-4546
TEST_F(SiteConsentTest, TheSiteIsAskedWithTheProgressReleased)
{
    const ProgressProbingApproval approval{board_.progress};
    boot::SiteConsentHook hook{boot::SiteConsentParts{
        approval, board_.consent, board_.progress, board_.site.image,
        boot::ReleaseVersion::of(boot_test::kCleanVersionText)}};
    boot::ConfirmCycle cycle{
        boot::ConfirmSources{
            health_, selfTest_, control_,
            boot::ConfirmConditions{board_.analog, board_.window,
                                    board_.consent, board_.progress,
                                    board_.stability, hook,
                                    board_.rejection.restart},
            board_.switchNote},
        boot::kConfirmAnalogWindow};
    static_cast<void>(cycle.step(at(boot_test::kOneHourMs)));
    EXPECT_EQ(approval.seen(), SeenProgress::Free);
}

// uses-cert: stamp GOLD B23E-3E58-F419-F836
TEST(NoImageApproval, ApprovesNothing)
{
    const boot::NoImageApproval none;
    EXPECT_EQ(none.approvalOf(fakes::runningImage()),
              boot::ApprovalVerdict::Withheld);
}

// uses-cert: stamp GOLD BDD0-4508-2606-4BCA
TEST_F(SiteConsentTest, AReleasedImageGetsTheShortWindowConsent)
{
    board_.site.approval.release();
    board_.progress.publish(boot::ConfirmReadiness::Ready);
    board_.site.hook.followSite();
    EXPECT_EQ(board_.consent.consent(), boot::ConfirmConsent::Granted);
    EXPECT_EQ(board_.consent.scope(), boot::ConsentScope::Release);
    EXPECT_EQ(board_.site.hook.answer(), boot::SiteAnswer::Released);
}

// uses-cert: stamp GOLD BEF7-F784-51E1-EDDB
TEST_F(SiteConsentTest, AnApprovedImageKeepsTheHour)
{
    board_.site.approval.approve();
    board_.progress.publish(boot::ConfirmReadiness::Ready);
    board_.site.hook.followSite();
    EXPECT_EQ(board_.consent.scope(), boot::ConsentScope::Trial);
}

// uses-cert: stamp GOLD 2F84-0BC4-FB7E-63DE
TEST_F(SiteConsentTest, ATestVersionKeepsTheHourEvenWhenReleased)
{
    board_.site.approval.release();
    boot::SiteConsentHook hook{boot::SiteConsentParts{
        board_.site.approval, board_.consent, board_.progress,
        board_.site.image,
        boot::ReleaseVersion::of(boot_test::kTestVersionText)}};
    board_.progress.publish(boot::ConfirmReadiness::Ready);
    hook.followSite();
    EXPECT_EQ(board_.consent.consent(), boot::ConfirmConsent::Granted);
    EXPECT_EQ(board_.consent.scope(), boot::ConsentScope::Trial);
    EXPECT_EQ(hook.answer(), boot::SiteAnswer::Approved);
}

// uses-cert: stamp GOLD 0C44-2F69-5489-8546
TEST_F(SiteConsentTest, AReleasedImageConfirmsAfterTenMinutes)
{
    board_.site.approval.release();
    static_cast<void>(cycle_.step(at(boot_test::kTenMinutesMs)));
    static_cast<void>(cycle_.step(at(boot_test::kTenMinutesMs)));
    EXPECT_EQ(confirmations(), 1U);
}

// uses-cert: stamp GOLD 2B06-B1B6-D633-CBB1
TEST_F(SiteConsentTest, AnApprovedImageDoesNotConfirmAfterTenMinutes)
{
    board_.site.approval.approve();
    static_cast<void>(cycle_.step(at(boot_test::kTenMinutesMs)));
    static_cast<void>(cycle_.step(at(boot_test::kTenMinutesMs)));
    EXPECT_EQ(board_.consent.consent(), boot::ConfirmConsent::Granted);
    EXPECT_EQ(confirmations(), 0U);
}
