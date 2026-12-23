// uses-cert: stamp-file GOLD A815-950A-7BA6-B5CB
/// @file
/// Diagnosis: port to single cells of the DSP, given by the owner of the DSP.
#pragma once

#include <expected>

#include "api/port_failure.hpp"
#include "dsp/cell_address.hpp"
#include "dsp/param_word.hpp"

namespace api {

/// The cells by address. It never powers the analog section.
// uses-cert: stamp GOLD F4DF-9634-BB59-19D6
class ICellPort {
public:
    /// Lets the concrete port release its resources.
    virtual ~ICellPort() = default;

    /// Writes one cell, live only.
    [[nodiscard]] virtual std::expected<void, PortFailure> write(
        dsp::CellAddress cell, dsp::ParamWord word) = 0;

    /// The word the cell holds.
    [[nodiscard]] virtual std::expected<dsp::ParamWord, PortFailure> read(
        dsp::CellAddress cell) = 0;
};

}  // namespace api
