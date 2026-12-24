// uses-cert: stamp-file GOLD FB05-AD05-D846-A3F5
/// @file
/// Port to the DSP parameters by name, given by the owner of the DSP.
#pragma once

#include <expected>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "api/api_error.hpp"
#include "api/port_failure.hpp"
#include "api/sound_constants.hpp"
#include "core/bounded.hpp"
#include "dsp/adau_address.hpp"

namespace api {

/// The name of a parameter cell: 1 to kMaxDspParamNameBytes of plain ASCII.
// uses-cert: stamp GOLD 3514-28E5-ADAC-1DB6
class DspParamName {
public:
    /// The name, or OutOfRange.
    [[nodiscard]] static std::expected<DspParamName, ApiError> make(
        std::string_view text);

    /// Its text.
    // uses-cert: stamp GOLD F539-2873-9D98-C758
    [[nodiscard]] const std::string& text() const noexcept { return text_; }

private:
    // uses-cert: stamp GOLD 0F82-8758-E889-07ED
    explicit DspParamName(std::string text) : text_(std::move(text)) {}

    std::string text_;
};

/// A value written to a cell, inside the 8.24 fixed point format.
using DspParamValue = core::Bounded<double, DspParamRange>;

/// One named cell.
// uses-cert: stamp GOLD D53D-9720-AC0F-4617
struct DspParamView {
    /// Its name.
    DspParamName name;
    /// Its address.
    dsp::AdauAddress address;
};

/// The cells of the program by name. Every call answers within
/// kPortReplyTimeoutMs and never powers the analog section.
// uses-cert: stamp GOLD 67D1-9B0C-68A6-0E0D
class IDspParamAccess {
public:
    /// Lets the concrete port release its resources.
    virtual ~IDspParamAccess() = default;

    /// The named cells, from the table of the program: no bus transfer. The
    /// program of the S31 has no named table, so the list is empty.
    [[nodiscard]] virtual std::expected<std::vector<DspParamView>,
                                        PortFailure>
    list() const = 0;

    /// Writes one cell, live only. NotFound for a name that is not there.
    [[nodiscard]] virtual std::expected<void, PortFailure> write(
        const DspParamName& name, DspParamValue value) = 0;
};

}  // namespace api
