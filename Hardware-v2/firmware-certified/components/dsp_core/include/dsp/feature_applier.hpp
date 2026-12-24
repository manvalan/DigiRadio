// uses-cert: stamp-file GOLD 06B1-FF72-8BBF-F435
/// @file
/// Keeps the wanted sound and writes it on the running program.
#pragma once

#include <bitset>
#include <cstddef>
#include <expected>

#include "dsp/cell_map_v5_constants.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/eq_writer.hpp"
#include "dsp/sound_settings.hpp"

namespace dsp {

/// Owner of the wanted sound. It belongs to the task that owns the bus. A
/// stage whose cells may not hold the wanted filter is marked, and written
/// again by reapply().
// uses-cert: stamp GOLD 0971-E420-A90E-51AA
class FeatureApplier {
public:
    /// Uses the EQ writer, which must outlive this object. Nothing is wanted
    /// yet: the sound is the one of the program.
    // uses-cert: stamp GOLD B045-250B-69A1-EF9C
    explicit FeatureApplier(EqWriter& eq) noexcept : eq_(eq) {}

    /// Writes the stages the change alters and adopts it. On the first
    /// failure the wanted sound stays as it was, what was written is put
    /// back as far as the chip allows, and the cause is returned.
    std::expected<void, DspError> change(const FeatureChange& change);

    /// Writes the marked stages; the first failure ends it and leaves the
    /// rest marked. With nothing marked it touches nothing.
    std::expected<void, DspError> reapply();

    /// For when the chip may have lost its program: every stage with a
    /// wanted band is marked. It writes nothing.
    void invalidate() noexcept;

    /// The wanted sound.
    // uses-cert: stamp GOLD F353-79D4-D0D2-3DFC
    [[nodiscard]] const SoundSettings& desired() const noexcept
    {
        return desired_;
    }

private:
    std::expected<void, DspError> adopt(const SoundSettings& next);
    std::expected<void, DspError> write(
        std::size_t stage, const EqStageSetting& setting);

    EqWriter& eq_;
    SoundSettings desired_{};
    std::bitset<kEqStageCount> stale_{};
};

}  // namespace dsp
