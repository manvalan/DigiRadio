// uses-cert: stamp-file GOLD 7308-79BB-547F-75E8
/// @file
/// The source of POWER_UP of the trial image: factory values with the
/// trial ones over them, and one fallback to the factory.
#pragma once

#include <mutex>

#include "radio/power_up_fallback.hpp"
#include "radio/power_up_source.hpp"
#include "radio/power_up_trial.hpp"

namespace radio {

/// Decorates the factory source. Nothing is stored: a restart, clear()
/// or a failed boot bring the factory values back. Safe for any task.
// uses-cert: stamp GOLD 8323-D3DB-8AA5-6F85
class TrialPowerUp final : public IPowerUpSource, public IPowerUpFallback {
public:
    /// The factory source must outlive the trial.
    explicit TrialPowerUp(const IPowerUpSource& factory) noexcept;

    /// The next boot of the chip uses these values; forgets any fallback.
    void adopt(const PowerUpTrial& trial) noexcept;

    /// Back to the factory values; forgets any fallback.
    void clear() noexcept;

    /// The pending trial and the last fallback.
    [[nodiscard]] PowerUpTrialState state() const noexcept;

    /// The values of the factory source, without the trial.
    [[nodiscard]] PowerUpParams factory() const noexcept;

    /// The values of the next boot.
    [[nodiscard]] PowerUpParams powerUp() const noexcept override;

    /// Drops a pending trial and records why: true when there was one, so
    /// that the boot runs once more with the factory values.
    [[nodiscard]] bool fallBack(RadioError error) noexcept override;

private:
    const IPowerUpSource& factory_;
    PowerUpTrialState state_;
    mutable std::mutex mutex_;
};

}  // namespace radio
