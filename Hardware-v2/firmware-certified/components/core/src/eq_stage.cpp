// uses-cert: stamp-file GOLD EE01-8FBA-E83E-AC5C
/// @file
/// Checks of the quality factor.

#include "core/eq_stage.hpp"

#include <cmath>

namespace core {

// uses-cert: stamp GOLD C072-89FC-BB83-477F
std::expected<QFactor, RangeError> QFactor::make(
    Ratio<percent> hundredths) noexcept
{
    if (hundredths < QFactorRange::kMin) {
        return std::unexpected(RangeError::BelowMin);
    }
    if (QFactorRange::kMax < hundredths) {
        return std::unexpected(RangeError::AboveMax);
    }
    return QFactor(hundredths);
}

// uses-cert: stamp GOLD BC7D-452C-72D8-435B
std::expected<QFactor, RangeError> QFactor::make(double factor) noexcept
{
    const double steps = std::round(factor * kQStepsPerUnit);
    // Written so that a factor that is not a number is refused too, before
    // the cast that would be undefined for it.
    if (!(steps >= QFactorRange::kMin.value())) {
        return std::unexpected(RangeError::BelowMin);
    }
    if (steps > QFactorRange::kMax.value()) {
        return std::unexpected(RangeError::AboveMax);
    }
    return QFactor(Ratio<percent>(static_cast<percent::Rep>(steps)));
}

}  // namespace core
