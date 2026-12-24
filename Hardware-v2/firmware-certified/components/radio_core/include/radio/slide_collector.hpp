// uses-cert: stamp-file GOLD 3E02-C402-1D88-D5DE
/// @file
/// From the data groups of the slideshow to the pictures on show.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "radio/msc_group.hpp"
#include "radio/radio_error.hpp"
#include "radio/slide_assembler.hpp"
#include "radio/slide_intake.hpp"
#include "radio/slide_presenter.hpp"
#include "radio/slide_shelf.hpp"

namespace radio {

/// What became of the slideshow data. Written by the radio task only.
// uses-cert: stamp GOLD 7BBC-54A3-B974-9304
struct SlideCounters {
    /// Whole pictures.
    std::uint32_t completed{0};
    /// Data groups refused: broken, not of a picture or without a slot.
    std::uint32_t discarded{0};
};

/// Reads the MOT data groups, header mode only, and hands each whole
/// picture to the presenter. Only for the radio task.
// uses-cert: stamp GOLD B239-0EA9-A7CE-C097
class SlideCollector final : public SlideIntake {
public:
    /// The shelf, the presenter and the counters must outlive it.
    SlideCollector(SlideShelf& shelf, SlidePresenter& presenter,
                   SlideCounters& counters) noexcept;

    /// Takes one data group.
    void accept(std::span<const std::byte> group) override;
    /// Drops the object in progress and every picture.
    void reset() noexcept override;

private:
    [[nodiscard]] RadioStatus takeHeader(const MscGroup& group);
    [[nodiscard]] RadioStatus takeBody(const MscGroup& group);

    SlideAssembler assembler_;
    SlidePresenter& presenter_;
    SlideCounters& counters_;
};

}  // namespace radio
