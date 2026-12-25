// uses-cert: stamp-file GOLD D9DC-21EB-33F4-A118
/// @file
/// Changes the curve of the v6 equalizer through its silent bank.

#include "dsp/eq_bank_switch.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

#include "dsp/biquad.hpp"
#include "dsp/cell_pair.hpp"
#include "dsp/cell_read.hpp"
#include "dsp/curve_boost.hpp"
#include "dsp/eq_bank_constants.hpp"
#include "dsp/eq_designer.hpp"
#include "dsp/eq_words.hpp"
#include "dsp/safeload.hpp"
#include "dsp/shipped_strip_constants.hpp"

namespace dsp::mixer {

// The image ships bank A heard and bank B closed, both flat; and the words of
// the types sit where the v6 stages want them.
static_assert(v6::kShippedEqFadeALeft.value() == kShippedUnityWord);
static_assert(v6::kShippedEqFadeARight.value() == kShippedUnityWord);
static_assert(v6::kShippedEqFadeBLeft.value() == kShippedClosedWord);
static_assert(v6::kShippedEqFadeBRight.value() == kShippedClosedWord);
static_assert(v6::kEqADefaults == v6::kEqBDefaults);
static_assert(v6::kEqAStageCount == core::kEqStageCount);
static_assert(v6::kEqBStageCount == core::kEqStageCount);
static_assert(v6::kEqSlotB0 == dsp::kEqSlotB0);
static_assert(v6::kEqSlotB1 == dsp::kEqSlotB1);
static_assert(v6::kEqSlotB2 == dsp::kEqSlotB2);
static_assert(v6::kEqSlotA1 == dsp::kEqSlotA1);
static_assert(v6::kEqSlotA2 == dsp::kEqSlotA2);

namespace {

using Done = std::expected<void, DspError>;

/// The words of every stage of a curve.
using BankWords = std::array<EqWords, core::kEqStageCount>;

/// The other bank.
// uses-cert: stamp GOLD 9C52-1378-FF21-7416
EqBank otherThan(EqBank bank)
{
    return bank == EqBank::A ? EqBank::B : EqBank::A;
}

/// The words of the curve, all of them before any is written.
// uses-cert: stamp GOLD 8521-BC00-1AAA-0877
std::expected<BankWords, DspError> wordsOf(const EqCurve& curve)
{
    const CurveFilters filters = designCurve(curve);
    BankWords bank{};
    for (std::size_t stage = 0; stage < bank.size(); ++stage) {
        const auto words = eqWords(filters[stage]);
        if (!words) {
            return std::unexpected(words.error());
        }
        bank[stage] = *words;
    }
    return bank;
}

/// ReadbackMismatch unless the cells from `cell` hold the words.
// uses-cert: stamp GOLD 207D-D94D-4CDB-EB7A
Done verifyStage(IAdauBus& bus, std::uint16_t cell, const EqWords& words)
{
    for (const std::int32_t word : words) {
        const auto held = readCellWord(bus, cell++);
        if (!held) {
            return std::unexpected(held.error());
        }
        if (*held != word) {
            return std::unexpected(DspError::ReadbackMismatch);
        }
    }
    return {};
}

/// One stage in one safeload, then read back.
// uses-cert: stamp GOLD 67D8-9FB5-0EDF-9318
Done loadStage(const EqBankPorts& ports, std::uint16_t cell,
    const EqWords& words)
{
    return planSafeload(cell, words)
        .and_then([&ports](const SafeloadPlan& plan) {
            return ports.writer.apply(plan);
        })
        .and_then([&ports, cell, &words] {
            return verifyStage(ports.bus, cell, words);
        });
}

/// Every stage of the curve into the bank.
// uses-cert: stamp GOLD D358-9CF1-3ED7-2EBF
Done loadBank(const EqBankPorts& ports, EqBank bank, const BankWords& words)
{
    const auto& cells = kEqBankStages[static_cast<std::size_t>(bank)];
    for (std::size_t stage = 0; stage < words.size(); ++stage) {
        const Done done = loadStage(ports, cells[stage], words[stage]);
        if (!done) {
            return done;
        }
    }
    return {};
}

/// Both fades at that step of a cross away from `from`: its gain first.
// uses-cert: stamp GOLD 0A30-2873-882E-9A15
Done writeStep(SafeloadWriter& writer, EqBank from, std::int32_t step)
{
    constexpr std::int32_t kSpan = kShippedUnityWord - kShippedClosedWord;
    const std::int32_t rising =
        kShippedClosedWord + kSpan / kEqFadeSteps * step
        + kSpan % kEqFadeSteps * step / kEqFadeSteps;
    const std::int32_t falling =
        kShippedUnityWord + kShippedClosedWord - rising;
    const auto cellsOf = [](EqBank bank) {
        return kEqBankFadeCells[static_cast<std::size_t>(bank)];
    };
    return writePair(writer, cellsOf(from), ParamWord{falling})
        .and_then([&writer, &cellsOf, from, rising] {
            return writePair(
                writer, cellsOf(otherThan(from)), ParamWord{rising});
        });
}

/// Writes the new headroom if this is its moment.
// uses-cert: stamp GOLD 1AD0-A685-C3D3-6F2A
Done moveRoom(InputStripWriter& writer, Headroom before, Headroom after,
    HeadroomOrder now)
{
    if (headroomOrder(before, after) != now) {
        return {};
    }
    return writer.headroom(after);
}

}  // namespace

// uses-cert: stamp GOLD 6E70-DB8D-E286-66F0
std::expected<void, DspError> EqBankSwitch::apply(
    const EqCurve& curve, OpenInputCount open)
{
    return settle()
        .and_then([this] { return requireRunning(ports_.probe); })
        .and_then([&curve] { return wordsOf(curve); })
        .and_then([this](const BankWords& words) {
            return loadBank(ports_, otherThan(sounding_), words);
        })
        .and_then([this, &curve, open] {
            const EqBoost boost = largestBoost(curve);
            cross_.emplace(Cross{boost, headroomFor(open, boost_),
                headroomFor(open, boost), 0});
            return carry();
        });
}

// uses-cert: stamp GOLD 6B27-5399-B73F-C203
std::expected<void, DspError> EqBankSwitch::carry()
{
    return moveRoom(ports_.inputs, cross_->roomBefore, cross_->roomAfter,
               HeadroomOrder::BeforeStrips)
        .and_then([this] { return rise(); })
        .and_then([this] {
            return moveRoom(ports_.inputs, cross_->roomBefore,
                cross_->roomAfter, HeadroomOrder::AfterStrips);
        })
        .transform([this] {
            sounding_ = otherThan(sounding_);
            boost_ = cross_->boost;
            cross_.reset();
        });
}

// uses-cert: stamp GOLD 0A13-0043-4D31-242A
std::expected<void, DspError> EqBankSwitch::rise()
{
    for (std::int32_t step = 1; step <= kEqFadeSteps; ++step) {
        const Done done = writeStep(ports_.writer, sounding_, step);
        if (!done) {
            return done;
        }
        cross_->reached = step;
        if (step < kEqFadeSteps) {
            ports_.delay.waitMs(kEqFadeStepWaitMs);
        }
    }
    return {};
}

// uses-cert: stamp GOLD 57D3-A88E-683B-70A8
std::expected<void, DspError> EqBankSwitch::fall()
{
    for (std::int32_t step = cross_->reached; step >= 0; --step) {
        const Done done = writeStep(ports_.writer, sounding_, step);
        if (!done) {
            return done;
        }
        if (step > 0) {
            ports_.delay.waitMs(kEqFadeStepWaitMs);
        }
    }
    return {};
}

// uses-cert: stamp GOLD 9D01-2CE5-E7C5-6DA8
std::expected<void, DspError> EqBankSwitch::settle()
{
    if (!cross_) {
        return {};
    }
    return ports_.inputs
        .headroom(std::min(cross_->roomBefore, cross_->roomAfter))
        .and_then([this] { return fall(); })
        .and_then(
            [this] { return ports_.inputs.headroom(cross_->roomBefore); })
        .transform([this] { cross_.reset(); });
}

// uses-cert: stamp GOLD 4F87-CC98-6F31-2656
void EqBankSwitch::reset() noexcept
{
    sounding_ = EqBank::A;
    boost_ = EqBoost::fixed(kUnityLevel);
    cross_.reset();
}

}  // namespace dsp::mixer
