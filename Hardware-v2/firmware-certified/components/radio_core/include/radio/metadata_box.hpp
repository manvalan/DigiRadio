// uses-cert: stamp-file GOLD 2B72-6CFD-E5F8-8D14
/// @file
/// The published programme, safe between tasks.
#pragma once

#include <mutex>

#include "radio/programme_metadata.hpp"

namespace radio {

/// Holds the copy that the radio task publishes and the others read.
// uses-cert: stamp GOLD D15C-0981-C7A2-A553
class MetadataBox final : public IProgrammeMetadataSource {
public:
    /// Replaces the copy.
    void publish(const ProgrammeMetadata& value);

    [[nodiscard]] ProgrammeMetadata metadata() const override;

private:
    mutable std::mutex mutex_;
    ProgrammeMetadata value_{};
};

}  // namespace radio
