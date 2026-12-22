// uses-cert: stamp-file GOLD A9F6-0198-B3DB-DE6F
/// @file
/// Port to the DSP features, given by the owner of the DSP.
#pragma once

#include <expected>

#include "api/dsp_feature_types.hpp"
#include "api/port_failure.hpp"

namespace api {

/// Reads and changes the features. Every call answers within
/// kPortReplyTimeoutMs and never powers the analog section.
// uses-cert: stamp GOLD 730F-9C68-98E7-24FA
class IDspFeatures {
public:
    /// Lets the concrete port release its resources.
    virtual ~IDspFeatures() = default;

    /// Settings and state, without a bus transfer.
    [[nodiscard]] virtual std::expected<DspFeaturesView, PortFailure>
    features() const = 0;

    /// Applies the whole change and keeps it.
    [[nodiscard]] virtual std::expected<void, PortFailure> apply(
        const DspFeatureChange& change) = 0;
};

}  // namespace api
