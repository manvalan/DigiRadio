// uses-cert: stamp-file GOLD 7B76-AEA9-FE49-C39C
/// @file
/// The "band" words of the app contract, both ways.
#pragma once

#include <optional>
#include <string_view>

#include "api/json_keys.hpp"
#include "api/tuner_views.hpp"

namespace api {

/// The word of a band.
// uses-cert: stamp GOLD BD54-F473-1FCD-8497
inline std::string_view tokenOfBand(TunerBand band)
{
    return band == TunerBand::Dab ? tokens::kBandDab : tokens::kBandFm;
}

/// The band a word names.
// uses-cert: stamp GOLD 0DE9-018E-B0B2-FA53
inline std::optional<TunerBand> bandOfToken(std::string_view token)
{
    if (token == tokens::kBandFm) {
        return TunerBand::Fm;
    }
    if (token == tokens::kBandDab) {
        return TunerBand::Dab;
    }
    return std::nullopt;
}

}  // namespace api
