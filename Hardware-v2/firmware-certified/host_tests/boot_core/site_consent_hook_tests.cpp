// uses-cert: stamp-file GOLD 0C8C-9C85-1A23-8C06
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

namespace {

using test_time::at;

/// State of the network of the fake board.
enum class Network { Down, Up };

/// Health of a working board at one hour, over the given network.
// uses-cert: stamp GOLD 8B5D-B635-B374-E3AE
boot::HealthReport hourlyHealth(Network network)
{
    boot::HealthReport report{};
    report.snapshot = boot::HealthSnapshot{
        at(boot_test::kOneHourMs), network == Network::Up, true, false,
        boot::HistoryHealth::Ok};
    return report;
}

/// A board that tells the two digests of its image apart: the ELF one of
/// the descriptor and the one appended to the binary.
// uses-cert: stamp GOLD 0B91-8694-6ABC-D600
class TwoDigestBoard final : public boot_shell::IEspAppApi,
                             public boot::IRunningImage {
public:
    /// The ELF digest of the descriptor.
    // uses-cert: stamp GOLD 69C1-160C-B189-6FB9
    [[nodiscard]] core::Sha256Digest runningImageDigest() const override
    {
        std::array<std::uint8_t, core::Sha256Tag::kLength> raw{};
        raw.fill(boot_test::kElfImageByte);
        return core::Sha256Digest{raw};
    }

    /// The digest appended to the binary.
    [[nodiscard]] std::expected<core::Sha256Digest, boot::BootError>
    // uses-cert: stamp GOLD 0A46-88C1-B158-49DC
    appendedDigest() const override
    {
        return fakes::runningImage();
    }
};

/// Clock that stays at the start.
// uses-cert: stamp GOLD 23B5-A3B3-F30E-7A79
class StartClock final : public core::IMonotonicClock {
public:
    /// The start.
    // uses-cert: stamp GOLD 6984-0024-A976-2AD5
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return at(core::Delay<core::ms>{0});
    }
};

/// What another thread found of the progress while the site was asked.
enum class SeenProgress { NotAsked, Free, Held };

/// Approval that, while it is asked, lets another thread take the progress,
/// as the consent route does.
// uses-cert: stamp GOLD 2134-1697-D894-3F2A
class ProgressProbingApproval final : public boot::IImageApproval {
public:
    /// Probes this progress.
    // uses-cert: stamp GOLD ED02-7291-4FCE-7A68
    explicit ProgressProbingApproval(boot::ConfirmProgress& progress)
        : progress_(progress)
    {
    }

    /// Withheld, after the probe of the progress.
    // uses-cert: stamp GOLD BC24-18FD-AB44-BC15
    [[nodiscard]] boot::ApprovalVerdict approvalOf(
        const core::Sha256Digest&) const override
    {
        probe();
        return boot::ApprovalVerdict::Withheld;
    }

    /// What the probe found.
    // uses-cert: stamp GOLD 6514-BFAB-7547-4213
    [[nodiscard]] SeenProgress seen() const noexcept { return seen_; }

private:
    /// Keeps the thread: it ends only once the progress is released.
    // uses-cert: stamp GOLD 5938-4207-CFA8-9D43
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

/// Fixture: the real cycle over a healthy board on trial, with the analog
/// domain on since the boot and no consent.
// uses-cert: stamp GOLD DC5E-AD02-D752-8776
class SiteConsentTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 7008-D319-0567-DB4B
    SiteConsentTest()
    {
        health_.setReport(hourlyHealth(Network::Up));
        selfTest_.setReport(fixtures::passedReport());
        board_.stability.record(boot::StableWrite::Recorded);
        board_.analog.powerOn();
        board_.window.observe(boot::sampleOf(board_.analog),
                              at(core::Delay<core::ms>{0}));
    }

    /// One step of the cycle at one hour.
    // uses-cert: stamp GOLD 21B0-E93E-BC01-A6BF
    void step()
    {
        static_cast<void>(cycle_.step(at(boot_test::kOneHourMs)));
    }

    /// Many steps at one hour.
    // uses-cert: stamp GOLD 995B-80EE-8DF5-048A
    void stepOften()
    {
        for (std::size_t tick = 0; tick < boot_test::kRaceRounds; ++tick) {
            step();
        }
    }

    /// Confirmations asked of the boot control.
    // uses-cert: stamp GOLD B202-30FD-BA30-BCF8
    [[nodiscard]] std::size_t confirmations() const
    {
        return log_.countOf("control.confirm");
    }

    fakes::CallLog log_;
    fakes::FakeHealthSource health_;
    fakes::FakeSelfTestSource selfTest_;
    fakes::FakeBootControl control_{log_};
    fakes::FakeConfirmation board_;
    boot::ConfirmCycle cycle_{
        boot::ConfirmSources{health_, selfTest_, control_,
                             board_.conditions()},
        boot::kConfirmAnalogWindow};
};

}  // namespace

// uses-cert: stamp GOLD 99E9-D563-29D5-D951
TEST_F(SiteConsentTest, AValidImageIsNeverAskedAbout)
{
    board_.image.setState(boot::BootImageState::Valid);
    stepOften();
    EXPECT_EQ(board_.site.approval.reads(), 0U);
}

// uses-cert: stamp GOLD 4538-BC61-C599-530C
TEST_F(SiteConsentTest, WithTheNetworkDownTheSiteIsNotAsked)
{
    health_.setReport(hourlyHealth(Network::Down));
    stepOften();
    EXPECT_EQ(board_.site.approval.reads(), 0U);
    EXPECT_EQ(board_.site.hook.answer(), boot::SiteAnswer::NotAsked);
}

// uses-cert: stamp GOLD 5E57-FC60-7C5E-0A75
TEST_F(SiteConsentTest, BeforeTheShortWindowTheSiteIsNotAsked)
{
    board_.progress.publish(boot::ConfirmReadiness::NotReady);
    board_.site.hook.askUntilApproved();
    EXPECT_EQ(board_.site.approval.reads(), 0U);
}

// uses-cert: stamp GOLD 41A1-7873-0AE1-4605
TEST_F(SiteConsentTest, AfterTheShortWindowTheSiteIsAsked)
{
    board_.progress.publish(boot::ConfirmReadiness::Asking);
    board_.site.hook.askUntilApproved();
    EXPECT_EQ(board_.site.approval.reads(), 1U);
}

// uses-cert: stamp GOLD 9DCB-59F5-B958-FAFC
TEST_F(SiteConsentTest, AReadyBoardAsksAtEveryStepWhileThereIsNoYes)
{
    stepOften();
    EXPECT_EQ(board_.site.approval.reads(), boot_test::kRaceRounds);
    EXPECT_TRUE(board_.site.approval.askedTheRunningImage());
}

// uses-cert: stamp GOLD 656A-2ABB-5F83-D955
TEST_F(SiteConsentTest, TheDigestIsReadOnceForAllTheQuestions)
{
    stepOften();
    EXPECT_EQ(board_.site.image.reads(), 1U);
    EXPECT_EQ(board_.site.approval.reads(), boot_test::kRaceRounds);
}

// uses-cert: stamp GOLD F03E-EFF5-5B4A-F94A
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

// uses-cert: stamp GOLD 4327-1D1D-C391-76FB
TEST_F(SiteConsentTest, AfterTheYesTheSiteIsNotAskedAgain)
{
    board_.site.approval.approve();
    board_.progress.publish(boot::ConfirmReadiness::Ready);
    board_.site.hook.askUntilApproved();
    board_.site.hook.askUntilApproved();
    EXPECT_EQ(board_.site.approval.reads(), 1U);
    EXPECT_EQ(board_.consent.writes(), 1U);
}

// uses-cert: stamp GOLD 7E71-7671-3C46-F751
TEST_F(SiteConsentTest, AnApprovalGivesTheConsentThatTheNextStepUses)
{
    board_.site.approval.approve();
    step();
    EXPECT_EQ(board_.consent.consent(), boot::ConfirmConsent::Granted);
    EXPECT_EQ(confirmations(), 0U);
    step();
    EXPECT_EQ(confirmations(), 1U);
}

// uses-cert: stamp GOLD D750-6B58-E200-FF9E
TEST_F(SiteConsentTest, AnApprovalStillNeedsTheOtherConditions)
{
    board_.site.approval.approve();
    step();
    board_.analog.powerOff();
    stepOften();
    EXPECT_EQ(confirmations(), 0U);
}

// uses-cert: stamp GOLD F5CE-0CA7-B26B-B5DC
TEST_F(SiteConsentTest, AWithheldAnswerGivesNoConsent)
{
    stepOften();
    EXPECT_EQ(board_.consent.writes(), 0U);
    EXPECT_EQ(confirmations(), 0U);
    EXPECT_EQ(board_.site.hook.answer(), boot::SiteAnswer::Withheld);
}

// uses-cert: stamp GOLD 07D6-03F9-3B0C-FBBC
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
    EXPECT_EQ(board_.site.approval.reads(), 1U);
}

// uses-cert: stamp GOLD C4A6-E765-9191-8FA2
TEST_F(SiteConsentTest, AConsentThatCannotBeKeptReadsWithheld)
{
    board_.consent.failGrant();
    board_.site.approval.approve();
    stepOften();
    EXPECT_EQ(board_.site.hook.answer(), boot::SiteAnswer::Withheld);
    EXPECT_EQ(board_.site.approval.reads(), 1U);
}

// uses-cert: stamp GOLD EEEE-B763-1F63-8279
TEST_F(SiteConsentTest, ANewBootAsksAgain)
{
    step();
    fakes::FakeSite nextBoot{board_.consent, board_.progress};
    nextBoot.hook.askUntilApproved();
    EXPECT_EQ(nextBoot.approval.reads(), 1U);
}

// uses-cert: stamp GOLD 0C77-6904-E072-3525
TEST_F(SiteConsentTest, TheSiteIsAskedAboutTheAppendedNotTheElfDigest)
{
    const TwoDigestBoard two;
    boot::SiteConsentHook hook{boot::SiteConsentParts{
        board_.site.approval, board_.consent, board_.progress, two,
        boot::ReleaseVersion::of(boot_test::kCleanVersionText)}};
    board_.progress.publish(boot::ConfirmReadiness::Ready);
    hook.askUntilApproved();
    EXPECT_TRUE(board_.site.approval.askedTheRunningImage());
    EXPECT_NE(two.runningImageDigest(), fakes::runningImage());
}

// uses-cert: stamp GOLD 1FE9-239D-13BD-C63B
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

// uses-cert: stamp GOLD A3CA-58A5-270A-7B7E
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
// uses-cert: stamp GOLD 93F4-D025-160F-DEB0
TEST_F(SiteConsentTest, TheConsentWaitsForTheHeldProgress)
{
    board_.site.approval.approve();
    board_.progress.publish(boot::ConfirmReadiness::Ready);
    auto held = board_.progress.hold();
    std::jthread task{[this] { board_.site.hook.askUntilApproved(); }};
    std::this_thread::sleep_for(boot_test::kRaceWindow);
    EXPECT_EQ(board_.consent.consent(), boot::ConfirmConsent::Withheld);
    held.unlock();
    task.join();
    EXPECT_EQ(board_.consent.consent(), boot::ConfirmConsent::Granted);
}

/// A slow site must not hold the consent route: the read of the site is made
/// with the progress released.
// uses-cert: stamp GOLD A6D4-D376-3470-B713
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
                                    board_.rejection.restart}},
        boot::kConfirmAnalogWindow};
    static_cast<void>(cycle.step(at(boot_test::kOneHourMs)));
    EXPECT_EQ(approval.seen(), SeenProgress::Free);
}

// uses-cert: stamp GOLD 9508-4A38-269E-32C1
TEST(NoImageApproval, ApprovesNothing)
{
    const boot::NoImageApproval none;
    EXPECT_EQ(none.approvalOf(fakes::runningImage()),
              boot::ApprovalVerdict::Withheld);
}

// uses-cert: stamp GOLD 6109-28FF-D2A5-1D49
TEST_F(SiteConsentTest, AReleasedImageGetsTheShortWindowConsent)
{
    board_.site.approval.release();
    board_.progress.publish(boot::ConfirmReadiness::Ready);
    board_.site.hook.askUntilApproved();
    EXPECT_EQ(board_.consent.consent(), boot::ConfirmConsent::Granted);
    EXPECT_EQ(board_.consent.scope(), boot::ConsentScope::Release);
    EXPECT_EQ(board_.site.hook.answer(), boot::SiteAnswer::Released);
}

// uses-cert: stamp GOLD 33D9-58DB-2457-BB39
TEST_F(SiteConsentTest, AnApprovedImageKeepsTheHour)
{
    board_.site.approval.approve();
    board_.progress.publish(boot::ConfirmReadiness::Ready);
    board_.site.hook.askUntilApproved();
    EXPECT_EQ(board_.consent.scope(), boot::ConsentScope::Trial);
}

// uses-cert: stamp GOLD 8DD8-7CCA-87E3-915E
TEST_F(SiteConsentTest, ATestVersionKeepsTheHourEvenWhenReleased)
{
    board_.site.approval.release();
    boot::SiteConsentHook hook{boot::SiteConsentParts{
        board_.site.approval, board_.consent, board_.progress,
        board_.site.image,
        boot::ReleaseVersion::of(boot_test::kTestVersionText)}};
    board_.progress.publish(boot::ConfirmReadiness::Ready);
    hook.askUntilApproved();
    EXPECT_EQ(board_.consent.consent(), boot::ConfirmConsent::Granted);
    EXPECT_EQ(board_.consent.scope(), boot::ConsentScope::Trial);
    EXPECT_EQ(hook.answer(), boot::SiteAnswer::Approved);
}

// uses-cert: stamp GOLD 1BA9-4C5A-170E-EC10
TEST_F(SiteConsentTest, AReleasedImageConfirmsAfterTenMinutes)
{
    board_.site.approval.release();
    static_cast<void>(cycle_.step(at(boot_test::kTenMinutesMs)));
    static_cast<void>(cycle_.step(at(boot_test::kTenMinutesMs)));
    EXPECT_EQ(confirmations(), 1U);
}

// uses-cert: stamp GOLD E206-41B9-561A-2708
TEST_F(SiteConsentTest, AnApprovedImageDoesNotConfirmAfterTenMinutes)
{
    board_.site.approval.approve();
    static_cast<void>(cycle_.step(at(boot_test::kTenMinutesMs)));
    static_cast<void>(cycle_.step(at(boot_test::kTenMinutesMs)));
    EXPECT_EQ(board_.consent.consent(), boot::ConfirmConsent::Granted);
    EXPECT_EQ(confirmations(), 0U);
}
