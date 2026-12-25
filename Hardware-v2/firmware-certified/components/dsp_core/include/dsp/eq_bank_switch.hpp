// uses-cert: stamp-file GOLD 6AB0-4962-2A4F-E87A
/// @file
/// Changes the curve of the v6 equalizer through its silent bank.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "dsp/adau_bus.hpp"
#include "dsp/core_probe_port.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/eq_curve.hpp"
#include "dsp/headroom_rule.hpp"
#include "dsp/input_strip_writer.hpp"
#include "dsp/mix_scene.hpp"
#include "dsp/mix_scene_constants.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp::mixer {

/// One of the two banks of the equalizer.
enum class EqBank : std::uint8_t { A, B };

/// What the switch uses. All must outlive it.
// uses-cert: stamp GOLD 5384-0162-DB29-677A
struct EqBankPorts {
    /// Writer of the cells.
    SafeloadWriter& writer;
    /// Reads the stages back.
    IAdauBus& bus;
    /// Asked before a change.
    const ICoreProbe& probe;
    /// Waits between the steps of the cross.
    IDspDelay& delay;
    /// Writer of the headroom.
    InputStripWriter& inputs;
};

/// Loads a curve into the bank that is not heard, reads it back, then
/// crosses the two fades in equal steps of amplitude, so that the two gains
/// always add to one. The headroom that needs to grow is written before the
/// cross, the one that shrinks after it. No coefficient goes to the bank that
/// sounds. Not for use from two tasks, and not during a download, a change of
/// source or an ordered stop.
// uses-cert: stamp GOLD 196F-58B4-1A46-DB2E
class EqBankSwitch {
public:
    /// Uses the ports. It assumes the state of a downloaded program.
    // uses-cert: stamp GOLD D534-69AF-C98A-3F7C
    explicit EqBankSwitch(EqBankPorts ports) noexcept : ports_(ports) {}

    /// Makes that curve the sounding one; `open` is the count of open inputs
    /// the headroom is for. A change left by a failure is settled first.
    /// An error while the stages are loaded leaves the sounding bank and the
    /// headroom untouched and nothing to settle. A later error leaves the
    /// two fades part way, or the new headroom unwritten, with the headroom
    /// the old one or the more careful: call settle(); until then the change
    /// is remembered and sounding() still names the old bank.
    [[nodiscard]] std::expected<void, DspError> apply(
        const EqCurve& curve, OpenInputCount open);

    /// Brings a failed cross back to the bank that was sounding, with its
    /// headroom. It writes nothing when no cross is pending; after an error
    /// it can be called again.
    [[nodiscard]] std::expected<void, DspError> settle();

    /// Call after each download: bank A sounds, nothing is boosted and
    /// nothing is pending. It writes nothing.
    void reset() noexcept;

    /// The bank heard.
    // uses-cert: stamp GOLD FB2C-7DE2-7BA4-111B
    [[nodiscard]] EqBank sounding() const noexcept { return sounding_; }

    /// The boost of the curve heard, for the other writers of the headroom.
    // uses-cert: stamp GOLD 95B4-84ED-44A6-A0A7
    [[nodiscard]] EqBoost soundingBoost() const noexcept { return boost_; }

private:
    /// A cross not completed yet.
    // uses-cert: stamp GOLD 6C11-CEE1-AF58-F616
    struct Cross {
        /// Boost of the rising curve.
        EqBoost boost;
        /// Headroom before the change.
        Headroom roomBefore;
        /// Headroom after it.
        Headroom roomAfter;
        /// Last step written to all four cells.
        std::int32_t reached;
    };

    std::expected<void, DspError> carry();
    std::expected<void, DspError> rise();
    std::expected<void, DspError> fall();

    EqBankPorts ports_;
    EqBank sounding_ = EqBank::A;
    EqBoost boost_ = EqBoost::fixed(kUnityLevel);
    std::optional<Cross> cross_;
};

}  // namespace dsp::mixer
