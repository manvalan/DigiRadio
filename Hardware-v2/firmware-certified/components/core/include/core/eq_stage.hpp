// uses-cert: stamp-file GOLD 2D44-2500-BA70-BCF8
/// @file
/// One stage of the equalizer: left as in the program, or a band of its own.
#pragma once

#include <cstdint>
#include <expected>
#include <variant>

#include "core/bounded.hpp"
#include "core/profile_ranges.hpp"
#include "core/quantity.hpp"

namespace core {

/// Number of a stage of the equalizer.
using EqStageIndex = Bounded<std::uint8_t, EqStageRange>;

/// Centre of a band.
using EqFrequency = Bounded<Frequency<Hz>, EqFrequencyRange>;

/// Gain of a band.
using EqGain = Bounded<Level<ddB>, EqGainRange>;

/// Quality factor of a band, kept in hundredths.
// uses-cert: stamp GOLD 51B5-A854-EEAB-3633
class QFactor {
public:
    /// The factor of that many hundredths, or the side it falls out of.
    [[nodiscard]] static std::expected<QFactor, RangeError> make(
        Ratio<percent> hundredths) noexcept;

    /// The factor nearest to the number, to the hundredth: for parsers. What
    /// is not a number is refused.
    [[nodiscard]] static std::expected<QFactor, RangeError> make(
        double factor) noexcept;

    /// The hundredths held.
    // uses-cert: stamp GOLD C043-E532-031E-1E99
    [[nodiscard]] Ratio<percent> value() const noexcept { return value_; }

    /// Same factor.
    [[nodiscard]] bool operator==(const QFactor&) const noexcept = default;

private:
    // uses-cert: stamp GOLD 6352-1710-BC92-4632
    explicit QFactor(Ratio<percent> value) noexcept : value_(value) {}

    Ratio<percent> value_;
};

/// A band that replaces what the program has in a stage.
// uses-cert: stamp GOLD 0EF3-8C7C-FFD9-1F21
struct EqBand {
    /// Centre of the band.
    EqFrequency frequency;
    /// How narrow it is.
    QFactor quality;
    /// How much it raises or cuts.
    EqGain gain;

    /// Same band.
    [[nodiscard]] bool operator==(const EqBand&) const noexcept = default;
};

/// The stage as the program of the DSP has it.
// uses-cert: stamp GOLD F4F0-E0E7-D00E-91AA
struct FactoryStage {
    /// One factory stage is like another.
    [[nodiscard]] bool operator==(const FactoryStage&) const noexcept =
        default;
};

/// What one stage holds.
using EqStage = std::variant<FactoryStage, EqBand>;

}  // namespace core
