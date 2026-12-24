// uses-cert: stamp-file GOLD A910-93C4-38EF-3E8F
/// @file
/// Reads the identity of the tuned DAB ensemble.
#pragma once

#include "radio/radio_error.hpp"
#include "radio/scan_results.hpp"
#include "radio/tuner_link.hpp"

namespace radio {

/// DAB_GET_ENSEMBLE_INFO over the DAB link.
// uses-cert: stamp GOLD CC36-AB5C-B309-47AA
class DabEnsembleReader {
public:
    /// The way to the DAB commands.
    explicit DabEnsembleReader(const TunerLink& link) noexcept;

    /// EId and label of the ensemble; BadReply when too short.
    [[nodiscard]] RadioResult<DabEnsembleInfo> read();

private:
    TunerLink link_;
};

}  // namespace radio
