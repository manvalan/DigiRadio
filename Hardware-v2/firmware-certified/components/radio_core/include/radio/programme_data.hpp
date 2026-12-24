// uses-cert: stamp-file GOLD DB19-F1C7-375E-F9D1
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
#include "radio/slide_intake.hpp"

namespace radio {

/// Gives each block of the service on air to its consumer and publishes the
/// result: the label here, the slideshow to its intake. Only for the radio
/// task.
// uses-cert: stamp GOLD DF0D-9E3C-BE24-85E7
class ProgrammeData final : public IServiceDataSink {
public:
    /// The box and the intake must outlive the data.
    ProgrammeData(MetadataBox& box, SlideIntake& slides) noexcept;

    /// Takes note of what plays: another service, or none, clears the
    /// label and the pictures.
    void follow(const Listening& now);

    /// Counts the block and gives it to its consumer.
    void accept(const ServiceDataBlock& block) override;
    /// Counts what was lost.
    void note(DataLoss loss) override;

private:
    /// Whether the block is a whole, sound one of the service on air.
    [[nodiscard]] bool isWanted(const ServiceDataBlock& block) const;

    /// Gives the block to the label or to the slideshow.
    void take(const ServiceDataBlock& block);

    /// Takes one block of the dynamic label.
    void takeLabel(std::span<const std::byte> payload);

    void publish();

    DynamicLabelState label_;
    MetadataBox& box_;
    SlideIntake& slides_;
    std::optional<DabServiceRef> onAir_;
    DataCounters counters_{};
};

}  // namespace radio
