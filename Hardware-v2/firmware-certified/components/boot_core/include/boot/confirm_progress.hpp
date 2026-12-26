// uses-cert: stamp-file GOLD 73C2-5952-2F42-AF98
/// @file
/// How far the confirmation of the running image has gone, shared by the
/// confirm cycle and the consent route.
#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string_view>
#include <vector>

#include "boot/boot_constants.hpp"
#include "boot/boot_state_query.hpp"
#include "boot/confirm_consent.hpp"
#include "boot/self_test_report.hpp"

namespace boot {

/// What is matured, with every check passed, as last judged. Asking: the
/// short window, the site may be asked. Ready: the hour, the owner may give
/// the consent too.
enum class ConfirmReadiness : std::uint8_t { NotReady, Asking, Ready };

/// What the consent route and the site hook may do at this moment.
enum class ConfirmStage : std::uint8_t { NotReady, Asking, Ready, Confirmed };

/// What is wrong with the confirmation, as the health card tells it.
/// MissingRequired: a Required check was not registered, or its registration
/// was refused. RejectFailed: the rejection of the image was tried and failed,
/// so the cycle neither confirms nor rejects any more in this boot.
enum class ConfirmFault : std::uint8_t { None, MissingRequired, RejectFailed };

/// The cycle publishes the readiness it judged and the checks it read; the
/// consent route and the site hook read the stage, the version route the
/// pending checks. Whoever changes the consent or confirms holds the
/// progress, so that the consent cannot change between the reading of it and
/// the confirmation of the image.
// uses-cert: stamp GOLD A408-9AFB-FBDF-C502
class ConfirmProgress {
public:
    /// Reads the image state through the query, which must outlive it.
    explicit ConfirmProgress(const IBootStateQuery& image) noexcept;

    /// Holds the progress until the returned lock is released.
    [[nodiscard]] std::unique_lock<std::mutex> hold();

    /// Takes the readiness judged now; it is NotReady until the first one.
    void publish(ConfirmReadiness readiness) noexcept;

    /// Takes the checks read now; a check never published has not passed.
    /// A Failed Peripherals check means a Required check is missing: a
    /// broken peripheral is told as NotRun.
    void publishChecks(const SelfTestReport& report) noexcept;

    /// Takes the failure of the rejection; it holds for the whole boot.
    void publishRejectFailure() noexcept;

    /// Takes the scope of the consent in force, which the guard reads, and
    /// the analog-on time shown for the trial: the one the last answer of
    /// the site leads to. Neither changes the decision of the cycle.
    void publishWindow(ConsentScope scope,
                       core::Delay<core::s> window) noexcept;

    /// The scope of the consent in force, as last published; Trial before.
    [[nodiscard]] ConsentScope scope() const noexcept;

    /// The analog-on time shown for the trial: five minutes once the site
    /// answers Released for a Clean version, else the hour. Only shown.
    [[nodiscard]] core::Delay<core::s> window() const noexcept;

    /// None until a fault is published; a failed rejection wins over a
    /// missing check.
    [[nodiscard]] ConfirmFault fault() const noexcept;

    /// Checks that had not passed when last published, in CheckId order.
    [[nodiscard]] std::vector<CheckId> pendingChecks() const;

    /// Confirmed once the running image is Valid, else the readiness.
    [[nodiscard]] ConfirmStage stage() const noexcept;

private:
    const IBootStateQuery& image_;
    std::mutex mutex_;
    std::atomic<ConfirmReadiness> readiness_ = ConfirmReadiness::NotReady;
    /// One bit for each CheckId that had passed.
    std::atomic<std::uint32_t> passed_ = 0;
    /// The two faults, one bit each.
    enum class FaultBit : std::uint8_t {
        RejectFailed = 1,
        RequiredMissing = 2
    };
    [[nodiscard]] bool has(FaultBit bit) const noexcept;

    /// The bits of FaultBit that hold.
    std::atomic<std::uint8_t> faults_ = 0;
    std::atomic<core::Delay<core::s>> window_ = kConfirmAnalogWindow;
    std::atomic<ConsentScope> scope_ = ConsentScope::Trial;
};

/// Name of the fault in JSON.
[[nodiscard]] std::string_view confirmFaultName(ConfirmFault fault) noexcept;

}  // namespace boot
