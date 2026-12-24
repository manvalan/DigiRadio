// uses-cert: stamp-file GOLD CA77-067B-DF6C-F3FB
/// @file
/// The levels and meters bodies of the app contract.
#include "api/meter_codec.hpp"

#include <string_view>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"

namespace api {
namespace {

/// The names of the two members of one pair.
// uses-cert: stamp GOLD 1A88-89A2-FD59-C066
struct PairNames {
    std::string_view left;
    std::string_view right;
};

/// Adds both channels of a level under their own names.
// uses-cert: stamp GOLD E0AE-4385-FB3C-3F1A
void addChannels(JsonBuilder& body, PairNames names, StereoLevel level)
{
    body.addNumber(names.left, {level.left.db, NumberStyle::General});
    body.addNumber(names.right, {level.right.db, NumberStyle::General});
}

/// A level of the meters, with its one decimal.
// uses-cert: stamp GOLD 3C67-CDE1-194E-FEA4
FormattedNumber meterNumber(FullScaleLevel level)
{
    return {level.db, NumberStyle::OneDecimal};
}

/// Adds a pair as a list of two.
// uses-cert: stamp GOLD 16A7-71E4-597C-410A
void addPair(JsonBuilder& body, std::string_view name, StereoLevel level)
{
    JsonArrayBuilder pair;
    pair.addNumber(meterNumber(level.left));
    pair.addNumber(meterNumber(level.right));
    body.addArray(name, pair);
}

}  // namespace

// uses-cert: stamp GOLD C018-AB35-AAE3-4DCE
std::string serializeLevels(const AudioLevelsView& levels)
{
    JsonBuilder body;
    addChannels(body, {keys::kRadioInLeftDb, keys::kRadioInRightDb},
                levels.radio);
    addChannels(body,
                {keys::kBluetoothInLeftDb, keys::kBluetoothInRightDb},
                levels.bluetooth);
    addChannels(body, {keys::kOutputLeftDb, keys::kOutputRightDb},
                levels.output);
    return body.str();
}

// uses-cert: stamp GOLD 67F5-5AB6-FE4D-7236
std::string serializeVu(const DspVuView& vu)
{
    JsonBuilder body;
    addPair(body, keys::kRadio, vu.radio);
    addPair(body, keys::kBt, vu.bluetooth);
    addPair(body, keys::kEsp32, vu.esp32);
    addPair(body, keys::kOutBt, vu.outBluetooth);
    addPair(body, keys::kOutLine, vu.outLine);
    JsonArrayBuilder bands;
    for (const FullScaleLevel band : vu.bands) {
        bands.addNumber(meterNumber(band));
    }
    body.addArray(keys::kBands, bands);
    return body.str();
}

}  // namespace api
