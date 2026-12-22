// uses-cert: stamp-file GOLD FBDF-980E-1023-F629
/// @file
/// Supervision of a core that was proven running: when it is read again and
/// when it counts as lost.
#pragma once

#include <cstdint>
#include <optional>

#include "dsp/boot_instant.hpp"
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
// uses-cert: stamp GOLD 7999-7E07-C13E-9973
struct CoreView {
    /// How much to trust the core.
    CoreSeen seen = CoreSeen::Unknown;
    /// The word read, only while Running.
    std::optional<CoreStatusWord> value{};
};

/// Reads the core every kCoreCheckPeriod and, after a bad read, at each
/// next look until it is good again or the core is lost. It uses the probe,
/// so it belongs to the task that owns the bus.
// uses-cert: stamp GOLD 2120-6959-61EB-8467
class CoreWatch {
public:
    /// Uses the probe, which must outlive this object.
    // uses-cert: stamp GOLD 8BA3-7024-8EED-639A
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
    [[nodiscard]] bool lost() const;

    const ICoreProbe& probe_;
    std::optional<BootInstant> due_{};
    std::uint8_t strikes_ = 0;
    std::optional<CoreStatusWord> word_{};
};

}  // namespace dsp
