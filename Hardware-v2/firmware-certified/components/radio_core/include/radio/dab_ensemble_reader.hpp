// uses-cert: stamp-file GOLD 10A8-715C-788C-A2C2
/// @file
/// Reads the identity of the tuned DAB ensemble.
#pragma once

#include "radio/radio_error.hpp"
#include "radio/scan_results.hpp"
#include "radio/tuner_link.hpp"

namespace radio {

/// DAB_GET_ENSEMBLE_INFO over the DAB link.
// uses-cert: stamp GOLD 4C6F-BDD3-20E6-AAB6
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
