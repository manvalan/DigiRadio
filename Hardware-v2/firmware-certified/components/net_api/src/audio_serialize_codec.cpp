// uses-cert: stamp-file GOLD 3957-FA87-BB6A-153F
/// @file
/// The JSON of the audio profile, member by member in the legacy order.

#include "api/audio_codec.hpp"

#include <algorithm>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "audio_sources.hpp"

namespace api {

namespace {

/// The token of a source. One without a token, as Esp32, is written "radio":
/// the app fails to decode any other value.
// uses-cert: stamp GOLD 2583-D3C3-8B36-BDBB
std::string_view sourceToken(AudioSource source)
{
    const auto found = std::ranges::find(kAudioSources, source,
                                         &AudioSourceToken::source);
    return found == kAudioSources.end() ? tokens::kSourceRadio
                                        : found->token;
}

/// The object of the master volume.
// uses-cert: stamp GOLD D978-219A-F0BB-F605
JsonBuilder masterObject(const MasterView &master)
{
    JsonBuilder object;
    object.addDecimal(keys::kLeftDb, master.leftDb);
    object.addDecimal(keys::kRightDb, master.rightDb);
    return object;
}

/// The object of one band.
// uses-cert: stamp GOLD CDA8-749C-6485-2BBB
JsonBuilder bandObject(const EqBandView &band)
{
    JsonBuilder object;
    object.addDecimal(keys::kGainDb, band.gainDb);
    object.addUnsigned(keys::kCenterHz, band.centerHz);
    object.addFineDecimal(keys::kQ, band.q);
    object.addBool(keys::kLocked, JsonBool{band.locked});
    return object;
}

/// The object of the enhancements.
// uses-cert: stamp GOLD FAF8-1567-7F7E-C8D1
JsonBuilder enhancementsObject(const EnhancementsView &levels)
{
    JsonBuilder object;
    object.addUnsigned(keys::kStereoLevel, levels.stereoLevel);
    object.addUnsigned(keys::kBassLevel, levels.bassLevel);
    return object;
}

}  // namespace

// uses-cert: stamp GOLD D698-7DBB-BC18-7E10
std::string serializeAudioProfile(const AudioProfileView &profile)
{
    JsonArrayBuilder eq;
    for (const EqBandView &band : profile.eq) {
        eq.addObject(bandObject(band));
    }
    JsonBuilder body;
    body.addText(keys::kActiveSource, sourceToken(profile.source));
    body.addObject(keys::kMaster, masterObject(profile.master));
    body.addArray(keys::kEq, eq);
    body.addObject(keys::kEnhancements,
                   enhancementsObject(profile.enhancements));
    return body.str();
}

}  // namespace api
