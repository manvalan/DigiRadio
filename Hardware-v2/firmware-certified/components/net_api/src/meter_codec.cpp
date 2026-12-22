// uses-cert: stamp-file GOLD 8AB2-C13A-0501-2C43
/// @file
/// The levels and meters bodies of the app contract.
#include "api/meter_codec.hpp"

#include <string_view>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"

namespace api {
namespace {

/// The names of the two members of one pair.
// uses-cert: stamp GOLD 4AC2-7CAD-0224-A71B
struct PairNames {
    std::string_view left;
    std::string_view right;
};

/// Adds both channels of a level under their own names.
// uses-cert: stamp GOLD DDA2-00DA-7790-72A1
void addChannels(JsonBuilder& body, PairNames names, StereoLevel level)
{
    body.addNumber(names.left, {level.left.db, NumberStyle::General});
    body.addNumber(names.right, {level.right.db, NumberStyle::General});
}

/// A level of the meters, with its one decimal.
// uses-cert: stamp GOLD 142D-7E05-7B1F-243F
FormattedNumber meterNumber(FullScaleLevel level)
{
    return {level.db, NumberStyle::OneDecimal};
}

/// Adds a pair as a list of two.
// uses-cert: stamp GOLD 3123-40DD-2D77-0FDE
void addPair(JsonBuilder& body, std::string_view name, StereoLevel level)
{
    JsonArrayBuilder pair;
    pair.addNumber(meterNumber(level.left));
    pair.addNumber(meterNumber(level.right));
    body.addArray(name, pair);
}

}  // namespace

// uses-cert: stamp GOLD C600-26B9-8F0B-056D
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

// uses-cert: stamp GOLD CD0B-B281-EC31-398F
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
