// uses-cert: stamp-file GOLD 9B61-C8DB-B8CF-38A4
/// @file
/// How far the confirmation of the running image has gone, shared by the
/// confirm cycle and the consent route.
#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <vector>

#include "boot/boot_state_query.hpp"
#include "boot/self_test_report.hpp"

namespace boot {

/// Whether the hour is matured and every check is passed, as last judged.
enum class ConfirmReadiness : std::uint8_t { NotReady, Ready };

/// What the consent route may do at this moment.
enum class ConfirmStage : std::uint8_t { NotReady, Ready, Confirmed };

/// The cycle publishes the readiness it judged and the checks it read; the
/// consent route and the site hook read the stage, the version route the
/// pending checks. Whoever changes the consent or confirms holds the
/// progress, so that the consent cannot change between the reading of it and
/// the confirmation of the image.
// uses-cert: stamp GOLD E6AD-3CE3-1440-B22C
class ConfirmProgress {
public:
    /// Reads the image state through the query, which must outlive it.
    explicit ConfirmProgress(const IBootStateQuery& image) noexcept;

    /// Holds the progress until the returned lock is released.
    [[nodiscard]] std::unique_lock<std::mutex> hold();

    /// Takes the readiness judged now; it is NotReady until the first one.
    void publish(ConfirmReadiness readiness) noexcept;

    /// Takes the checks read now; a check never published has not passed.
    void publishChecks(const SelfTestReport& report) noexcept;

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
};

}  // namespace boot
