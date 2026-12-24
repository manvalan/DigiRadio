// uses-cert: stamp-file GOLD D19C-0E9F-3309-3022
/// @file
/// The "band" words of the app contract, both ways.
#pragma once

#include <optional>
#include <string_view>

#include "api/json_keys.hpp"
#include "api/tuner_views.hpp"

namespace api {

/// The word of a band.
// uses-cert: stamp GOLD 99ED-7D59-4F8A-254B
inline std::string_view tokenOfBand(TunerBand band)
{
    return band == TunerBand::Dab ? tokens::kBandDab : tokens::kBandFm;
}

/// The band a word names.
// uses-cert: stamp GOLD 05CC-C8D7-88C7-8410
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
