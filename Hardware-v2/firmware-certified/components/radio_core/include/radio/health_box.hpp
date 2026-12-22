// uses-cert: stamp-file GOLD 8997-7CB7-F4F0-4D8A
/// @file
/// The health of the radio as last published, safe to read from any task.
#pragma once

#include <mutex>
#include <optional>

#include "radio/radio_brief.hpp"
#include "radio/radio_error.hpp"
#include "radio/radio_health.hpp"
#include "radio/radio_health_source.hpp"
#include "radio/store_report.hpp"

namespace radio {

/// Whether a boot of the chip is under way.
enum class BootActivity : std::uint8_t {
    /// None.
    Idle,
    /// One is under way.
    Booting,
};

/// Keeps the store report and the last failure, and hands out copies of
/// the health. Only the radio task writes; any task may read health().
// uses-cert: stamp GOLD 812F-603C-3407-7DBC
class HealthBox final : public IRadioHealthSource {
public:
    /// Until the first publish only the store is known.
    explicit HealthBox(const StoreReport& store);

    /// The outcome of a command: a success forgets the last failure. So
    /// does AnalogOff, which is a state of the board and not a failure.
    void record(const RadioStatus& outcome) noexcept;

    /// Like record, but a success keeps the last failure.
    void noteFailure(const RadioStatus& outcome) noexcept;

    /// Publishes these readings with the store and the last failure, and
    /// ends the boot that was announced.
    void publish(RadioHealth readings);

    /// Says that a boot starts, so that other tasks see it until the next
    /// publish: the owner of the chip cannot publish while it boots.
    void noteBooting();

    /// The letter of the radio: Booting during a boot, otherwise that of
    /// the last published health.
    [[nodiscard]] RadioBrief brief() const;

    /// The last published health.
    [[nodiscard]] RadioHealth health() const override;

    /// What the image store held when it was inspected.
    [[nodiscard]] const StoreReport& storeReport() const noexcept;

private:
    const StoreReport store_;
    std::optional<RadioError> lastError_;
    mutable std::mutex mutex_;
    RadioHealth published_;
    BootActivity activity_ = BootActivity::Idle;
};

}  // namespace radio
