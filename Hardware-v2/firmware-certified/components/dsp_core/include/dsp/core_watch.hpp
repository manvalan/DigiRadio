// uses-cert: stamp-file GOLD 817F-0190-5DC3-3F0F
/// @file
/// Supervision of a core that was proven running: when it is read again and
/// when it counts as lost.
#pragma once

#include <cstdint>
#include <optional>

#include "dsp/boot_instant.hpp"
#include "dsp/chip_words.hpp"
#include "dsp/core_probe_port.hpp"

namespace dsp {

/// What is known of the core.
enum class CoreSeen : std::uint8_t {
    /// Nothing: there was no start, or the chip is off.
    Unknown,
    /// The last read said running.
    Running,
    /// A read did not say running; it is checked again.
    Suspect,
    /// kCoreCheckStrikes reads in a row did not say running.
    Lost,
};

/// The knowledge of the core at one moment.
// uses-cert: stamp GOLD 5A85-A2B4-C4AC-9C39
struct CoreView {
    /// How much to trust the core.
    CoreSeen seen = CoreSeen::Unknown;
    /// The word read, only while Running.
    std::optional<CoreStatusWord> value{};
    /// What the chip last answered, for diagnosis only.
    ChipWords words{};
};

/// Reads the core every kCoreCheckPeriod and, after a bad read, at each
/// next look until it is good again or the core is lost. It uses the probe,
/// so it belongs to the task that owns the bus.
// uses-cert: stamp GOLD 2C10-6191-16FA-AEE7
class CoreWatch {
public:
    /// Uses the probe, which must outlive this object.
    // uses-cert: stamp GOLD 7407-2D14-DB8C-18D4
    explicit CoreWatch(const ICoreProbe& probe) noexcept : probe_(probe) {}

    /// The start has just proven the core running. The first period begins
    /// at the next look, so that the time of the start does not count.
    void restart();

    /// Nothing is known of the core any more.
    void forget();

    /// Looks at the time and reads the chip when a read is due. A lost core
    /// is not read again.
    void observe(BootInstant now);

    /// What is known.
    [[nodiscard]] CoreView view() const;

private:
    void readAt(BootInstant now);
    [[nodiscard]] CoreView judged() const;
    [[nodiscard]] bool lost() const;

    const ICoreProbe& probe_;
    std::optional<BootInstant> due_{};
    std::uint8_t strikes_ = 0;
    std::optional<CoreStatusWord> word_{};
};

}  // namespace dsp
