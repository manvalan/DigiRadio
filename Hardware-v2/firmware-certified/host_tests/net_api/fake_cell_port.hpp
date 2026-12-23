// uses-cert: stamp-file GOLD 9F59-295C-67D8-C650
/// @file
/// A cell port that keeps the last word written.
#pragma once

#include "api/cell_port.hpp"

namespace api_test {

/// A port that keeps the last word written.
// uses-cert: stamp GOLD 65A0-F6DB-1B0B-6C12
class FakeCells final : public api::ICellPort {
public:
    /// Writes taken so far.
    int writes = 0;
    /// The word held.
    dsp::ParamWord held{0};

    // uses-cert: stamp GOLD FE23-1F72-C153-248D
    std::expected<void, api::PortFailure> write(
        dsp::CellAddress /*cell*/, dsp::ParamWord word) override
    {
        ++writes;
        held = word;
        return {};
    }

    // uses-cert: stamp GOLD 29C0-B0DA-688B-1183
    std::expected<dsp::ParamWord, api::PortFailure> read(
        dsp::CellAddress /*cell*/) override
    {
        return held;
    }
};

}  // namespace api_test
