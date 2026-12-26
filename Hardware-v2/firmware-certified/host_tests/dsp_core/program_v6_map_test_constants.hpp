// uses-cert: stamp-file GOLD E87B-AE60-B993-4DF9
/// @file
/// Values of the tests of the v6 cell maps. Values only: no function lives
/// here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "dsp/cell_map_v6_constants.hpp"
#include "dsp/cell_map_v6_inputs_constants.hpp"
#include "dsp/cell_map_v6_paths_constants.hpp"
#include "dsp/cell_map_v6_program_bus_constants.hpp"
#include "dsp/cell_map_v6_spectrum_constants.hpp"
#include "dsp/cell_map_v6_strips_constants.hpp"
#include "dsp/cell_map_v6_watch_meters_constants.hpp"

namespace dsp::test {

/// End of the name of the PARAM header of the export.
constexpr std::string_view kParamSuffix = "_PARAM.h";

/// Bytes of one parameter word.
constexpr std::size_t kWordBytes = 4;

/// 1.0 in 8.24, and the word of -80 dB: a closed input.
constexpr std::int32_t kUnityWord = 16777216;
constexpr std::int32_t kClosedWord = 0x68E;

/// SPDIF_TX_EN, from the data sheet: the export does not define it.
constexpr unsigned kSpdifTxEnableRegister = 0xF690;

/// A name of the PARAM header and the address the map gives it.
// uses-cert: stamp GOLD 0F14-7FF1-1FDD-C245
struct NamedCell {
    const char* define;
    unsigned address;
};

/// A cell and the word the download must leave in it.
// uses-cert: stamp GOLD 61F5-55AC-CFFE-4F88
struct CellDefault {
    unsigned address;
    std::int32_t word;
};

constexpr auto kSpotCells = std::to_array<NamedCell>({
    {"MOD_MASTERVOL_L_GAIN_ADDR",
        dsp::v6::kCellMasterVolLeft},
    {"MOD_MUTE_R_MUTE_ADDR",
        dsp::v6::kCellOutputMuteRight},
    {"MOD_INVOL_BT_R_GAIN_ADDR",
        dsp::addressOf(dsp::v6::kCellInVolBluetoothRight)},
    {"MOD_INPUTMIX_R_VOL_00_00_ADDR",
        dsp::addressOf(dsp::v6::kCellInputMixRight)},
    {"MOD_EQFADE_B_L_GAIN_ADDR",
        dsp::addressOf(dsp::v6::kCellEqFadeBLeft)},
    {"MOD_EQ_A_STAGE0_B2_ADDR",
        dsp::v6::kEqABase.front()},
    {"MOD_EQ_B_STAGE9_B2_ADDR",
        dsp::v6::kEqBBase.back()},
    {"MOD_OUTEQ_BT_STAGE7_B2_ADDR",
        dsp::v6::kOutEqBluetoothBase.back()},
    {"MOD_OUTMATRIX_TOS_VOL_00_00_ADDR",
        dsp::addressOf(dsp::v6::kCellOutMatrixToslink)},
    {"MOD_METER_DC_TOS_R_VALUE_ADDR",
        dsp::addressOf(dsp::v6::kCellMeterDcToslinkRight)},
    {"MOD_METER_SPEC_16000_VALUE_ADDR",
        dsp::addressOf(dsp::v6::kCellMeterSpectrum16000)},
    {"MOD_TEST_SELECT_INDEX_ADDR",
        dsp::addressOf(dsp::v6::kCellTestSelect)},
});

constexpr auto kDefaults = std::to_array<CellDefault>({
    {dsp::addressOf(dsp::v6::kCellInVolRadioLeft),
        kUnityWord},
    {dsp::addressOf(dsp::v6::kCellInVolRadioRight),
        kUnityWord},
    {dsp::addressOf(dsp::v6::kCellInVolBluetoothLeft),
        kClosedWord},
    {dsp::addressOf(dsp::v6::kCellInVolBluetoothRight),
        kClosedWord},
    {dsp::addressOf(dsp::v6::kCellInVolEsp32Left),
        kClosedWord},
    {dsp::addressOf(dsp::v6::kCellInVolEsp32Right),
        kClosedWord},
    {dsp::addressOf(dsp::v6::kCellInMuteRadioLeft),
        kUnityWord},
    {dsp::addressOf(dsp::v6::kCellInMuteRadioRight),
        kUnityWord},
    {dsp::addressOf(dsp::v6::kCellInMuteBluetoothLeft),
        kUnityWord},
    {dsp::addressOf(dsp::v6::kCellInMuteBluetoothRight),
        kUnityWord},
    {dsp::addressOf(dsp::v6::kCellInMuteEsp32Left),
        kUnityWord},
    {dsp::addressOf(dsp::v6::kCellInMuteEsp32Right),
        kUnityWord},
    {dsp::addressOf(dsp::v6::kCellBypassBass),
        0},
    {dsp::addressOf(dsp::v6::kCellBypassSpread),
        0},
    {dsp::addressOf(dsp::v6::kCellEqFadeALeft),
        kUnityWord},
    {dsp::addressOf(dsp::v6::kCellEqFadeBLeft),
        kClosedWord},
    {dsp::addressOf(dsp::v6::kCellEqFadeARight),
        kUnityWord},
    {dsp::addressOf(dsp::v6::kCellEqFadeBRight),
        kClosedWord},
    {dsp::addressOf(dsp::v6::kCellTestSelect),
        0},
});

}  // namespace dsp::test
