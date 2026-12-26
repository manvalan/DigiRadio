// uses-cert: stamp-file GOLD 37F6-7A79-4E7D-FA95
/// @file
/// The filters of the bands of a curve.

#include "dsp/eq_designer.hpp"

#include <cmath>
#include <cstddef>
#include <numbers>

#include "dsp/dsp_constants.hpp"
#include "dsp/eq_constants.hpp"
#include "dsp/eq_curve_constants.hpp"

namespace dsp {

namespace {

/// A band as the cookbook's formulas take it.
// uses-cert: stamp GOLD 9EFC-8206-8A77-A70E
struct Prototype {
    double cosine;
    double alpha;
    double amplitude;
};

/// The terms of the cookbook, before normalising.
// uses-cert: stamp GOLD 6955-BCAD-1E6A-D849
struct Terms {
    double b0;
    double b1;
    double b2;
    double a0;
    double a1;
    double a2;
};

/// The gain of the band in dB.
// uses-cert: stamp GOLD ED2A-398E-434A-F336
double decibels(const CurveBand& band)
{
    return static_cast<double>(band.gain.value().value()) /
           core::ddB::Scale::den;
}

/// The quality factor of the band.
// uses-cert: stamp GOLD 2990-8CA7-D253-57F2
double factor(const CurveBand& band)
{
    return band.quality.value().value() / core::kQStepsPerUnit;
}

/// The band at that sample rate.
// uses-cert: stamp GOLD 6A2E-D4C4-B74E-580E
Prototype prototype(const CurveBand& band, core::Frequency<core::Hz> rate)
{
    const double omega = 2 * std::numbers::pi *
                         band.frequency.value().value() / rate.value();
    return {std::cos(omega), std::sin(omega) / (2 * factor(band)),
            std::pow(kDbBase, decibels(band) / kEqPeakingDbDivisor)};
}

/// By a0, with the feedback terms added as the program does.
// uses-cert: stamp GOLD 06A4-1864-AEED-628F
Biquad programForm(const Terms& terms)
{
    return {terms.b0 / terms.a0, terms.b1 / terms.a0, terms.b2 / terms.a0,
            -terms.a1 / terms.a0, -terms.a2 / terms.a0};
}

/// A high shape is the low one reflected about a quarter of the sample rate:
/// built on the opposite cosine, then with the odd terms negated.
// uses-cert: stamp GOLD D010-10A7-D054-2255
Prototype reflected(const Prototype& low)
{
    return {-low.cosine, low.alpha, low.amplitude};
}

/// The second half of the reflection.
// uses-cert: stamp GOLD AC87-2CCC-DF2C-B5FC
Biquad reflected(const Biquad& low)
{
    return {low.b0, -low.b1, low.b2, -low.a1, low.a2};
}

/// Terms of the low shelf.
// uses-cert: stamp GOLD 6EB7-7ECB-E2F1-B74A
Terms lowShelf(const Prototype& from)
{
    const double amp = from.amplitude;
    const double slope = 2 * std::sqrt(amp) * from.alpha;
    const double sum = amp + 1;
    const double tilt = (amp - 1) * from.cosine;
    const double cross = (amp - 1) - sum * from.cosine;
    const double pole = (amp - 1) + sum * from.cosine;
    return {amp * (sum - tilt + slope), 2 * amp * cross,
            amp * (sum - tilt - slope), sum + tilt + slope,
            -2 * pole,                  sum + tilt - slope};
}

/// Terms of the low-pass.
// uses-cert: stamp GOLD 00DA-C9BC-1AF2-81E0
Terms lowPass(const Prototype& from)
{
    const double rest = 1 - from.cosine;
    return {rest / 2,        rest,             rest / 2,
            1 + from.alpha, -2 * from.cosine, 1 - from.alpha};
}

/// Terms of the notch.
// uses-cert: stamp GOLD EAEB-543D-7676-B116
Terms notch(const Prototype& from)
{
    return {1,              -2 * from.cosine, 1,
            1 + from.alpha, -2 * from.cosine, 1 - from.alpha};
}

/// The peak, by the design the parametric EQ already has.
// uses-cert: stamp GOLD 3625-5A5A-4A7E-C12F
Biquad peakOf(const CurveBand& band, core::Frequency<core::Hz> rate)
{
    return peaking(rate.value(), band.frequency.value().value(),
                   factor(band), decibels(band));
}

/// The filter of each stage of the curve.
template <std::size_t... Stage>
// uses-cert: stamp GOLD FA91-64F5-23C8-C01C
CurveFilters filtersOf(const CurveBands& bands,
                       std::index_sequence<Stage...> /*stages*/)
{
    return {designBand(bands[Stage], kCurveSampleRate)...};
}

}  // namespace

// uses-cert: stamp GOLD 4A94-A8F2-E840-A3EB
Biquad designBand(const CurveBand& band, core::Frequency<core::Hz> sampleRate)
{
    const Prototype from = prototype(band, sampleRate);
    switch (band.type) {
        case CurveBandType::LowShelf:
            return programForm(lowShelf(from));
        case CurveBandType::HighShelf:
            return reflected(programForm(lowShelf(reflected(from))));
        case CurveBandType::LowPass:
            return programForm(lowPass(from));
        case CurveBandType::HighPass:
            return reflected(programForm(lowPass(reflected(from))));
        case CurveBandType::Notch:
            return programForm(notch(from));
        case CurveBandType::Peak:
            break;
    }
    return peakOf(band, sampleRate);
}

// uses-cert: stamp GOLD B83F-9047-101F-ADC6
CurveFilters designCurve(const EqCurve& curve)
{
    return filtersOf(curve.bands(),
                     std::make_index_sequence<core::kEqStageCount>{});
}

}  // namespace dsp
