// uses-cert: stamp-file GOLD 1F29-EBA9-5D37-5EC4
/// @file
/// How far the confirmation of the running image has gone, shared by the
/// confirm cycle and the consent route.
#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>

#include "boot/boot_state_query.hpp"

namespace boot {

/// Whether the hour is matured and every check is passed, as last judged.
enum class ConfirmReadiness : std::uint8_t { NotReady, Ready };

/// What the consent route may do at this moment.
enum class ConfirmStage : std::uint8_t { NotReady, Ready, Confirmed };

/// The cycle publishes the readiness it judged; the consent route and the
/// site hook read the stage. Whoever changes the consent or confirms holds
/// the progress, so that the consent cannot change between the reading of it
/// and the confirmation of the image.
// uses-cert: stamp GOLD 4F1F-1B20-AE07-5958
class ConfirmProgress {
public:
    /// Reads the image state through the query, which must outlive it.
    explicit ConfirmProgress(const IBootStateQuery& image) noexcept;

    /// Holds the progress until the returned lock is released.
    [[nodiscard]] std::unique_lock<std::mutex> hold();

    /// Takes the readiness judged now; it is NotReady until the first one.
    void publish(ConfirmReadiness readiness) noexcept;

    /// Confirmed once the running image is Valid, else the readiness.
    [[nodiscard]] ConfirmStage stage() const noexcept;

private:
    const IBootStateQuery& image_;
    std::mutex mutex_;
    std::atomic<ConfirmReadiness> readiness_ = ConfirmReadiness::NotReady;
};

}  // namespace boot
