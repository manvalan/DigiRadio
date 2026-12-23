// uses-cert: stamp-file GOLD F74B-2473-EB42-2F27
/// @file
/// The bodies and the query of /api/dsp/cell.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "api/api_error.hpp"
#include "dsp/cell_command.hpp"

namespace api {

/// A write asked for. A read answers in the same shape.
// uses-cert: stamp GOLD D258-E38B-59BA-68D9
struct CellValue {
    /// Where.
    dsp::CellAddress cell;
    /// What.
    dsp::ParamWord word;
};

/// {"address":N,"word":W}: N a parameter cell, W a signed 32 bit number.
[[nodiscard]] std::expected<CellValue, ApiError> parseCellWrite(
    std::string_view body);

/// The cell of the query "address=N".
[[nodiscard]] std::expected<dsp::CellAddress, ApiError> parseCellQuery(
    std::string_view query);

/// {"address":N,"word":W}.
[[nodiscard]] std::string serializeCell(const CellValue& value);

/// {"status":"ok","address":N,"word":W}.
[[nodiscard]] std::string serializeWrittenCell(const CellValue& value);

}  // namespace api
