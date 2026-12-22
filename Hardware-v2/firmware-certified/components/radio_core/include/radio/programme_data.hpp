// uses-cert: stamp-file GOLD ADCC-9E3E-9352-89CD
/// @file
/// The data of the programme on air.
#pragma once

#include <cstddef>
#include <optional>
#include <span>

#include "radio/dynamic_label_state.hpp"
#include "radio/listening.hpp"
#include "radio/metadata_box.hpp"
#include "radio/programme_metadata.hpp"
#include "radio/service_data_sink.hpp"

namespace radio {

/// Gives each block of the service on air to its consumer and publishes the
/// result. Only for the radio task. The MOT blocks join it with the
/// slideshow; until then they are read and dropped.
// uses-cert: stamp GOLD B83F-894C-33AB-6672
class ProgrammeData final : public IServiceDataSink {
public:
    /// The box must outlive the data.
    explicit ProgrammeData(MetadataBox& box) noexcept;

    /// Takes note of what plays: another service, or none, clears the
    /// label.
    void follow(const Listening& now);

    void accept(const ServiceDataBlock& block) override;
    void note(DataLoss loss) override;

private:
    /// Whether the block is a whole, sound one of the service on air.
    [[nodiscard]] bool isWanted(const ServiceDataBlock& block) const;

    /// Takes one block of the dynamic label.
    void takeLabel(std::span<const std::byte> payload);

    void publish();

    DynamicLabelState label_;
    MetadataBox& box_;
    std::optional<DabServiceRef> onAir_;
    DataCounters counters_{};
};

}  // namespace radio
