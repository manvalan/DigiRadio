// uses-cert: stamp-file GOLD 5414-D205-B3EA-05D6
/// @file
/// Diagnosis: read or write any one parameter cell of the running program.
#pragma once

#include <atomic>
#include <cstdint>
#include <optional>
#include <variant>

#include "dsp/cell_address.hpp"
#include "dsp/param_word.hpp"

namespace dsp {

/// The cell with this number, or nothing outside the data memories DM0 and
/// DM1, where every parameter is.
[[nodiscard]] std::optional<CellAddress> parameterCell(std::int64_t number);

/// Safeload one cell.
// uses-cert: stamp GOLD 9A19-3299-5153-2DA5
struct WriteCell {
    /// Where.
    CellAddress cell;
    /// What.
    ParamWord word;
};

/// The word of the last read, left by the DSP task for the asking task. It
/// must outlive every command that names it.
// uses-cert: stamp GOLD B81F-7577-DD45-15FE
class CellReading {
public:
    /// Keeps the word.
    // uses-cert: stamp GOLD EBE9-0F11-2647-A4C6
    void keep(ParamWord word) noexcept { word_.store(word.value()); }

    /// The word last kept.
    // uses-cert: stamp GOLD FBEC-1590-EA0E-4450
    [[nodiscard]] ParamWord last() const noexcept
    {
        return ParamWord{word_.load()};
    }

private:
    std::atomic<std::int32_t> word_{0};
};

/// Read one cell.
// uses-cert: stamp GOLD F26A-11AD-43AB-62EF
struct ReadCell {
    /// Where.
    CellAddress cell;
    /// Where the word goes.
    CellReading* into;
};

/// One access to a cell.
using CellCommand = std::variant<WriteCell, ReadCell>;

}  // namespace dsp
