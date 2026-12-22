// uses-cert: stamp-file GOLD 8924-0339-3EC2-BB90
/// @file
/// The published programme, safe between tasks.
#pragma once

#include <mutex>

#include "radio/programme_metadata.hpp"

namespace radio {

/// Holds the copy that the radio task publishes and the others read.
// uses-cert: stamp GOLD 52EC-5724-BD7D-0286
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
