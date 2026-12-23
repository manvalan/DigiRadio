// uses-cert: stamp-file GOLD 3ABC-09B2-D25A-AA4F
/// @file
/// Health section of the copy of the network into the safe namespace.

#include "boot/safe_copy_section.hpp"

#include <array>
#include <string_view>
#include <utility>

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

namespace {

/// Names of the states of the copy, in the order of MirrorOutcome.
constexpr auto kCopyNames = std::to_array<std::string_view>({
    kJsonCopyNotSettled,
    kJsonCopyCopied,
    kJsonCopySameAlready,
    kJsonCopyTooLong,
    kJsonCopyTooLong,
    kJsonCopyTooLong,
    kJsonCopyOtaInProgress,
    kJsonCopyStoreFailed,
});
static_assert(kCopyNames.size() ==
              std::to_underlying(MirrorOutcome::StoreFailed) + 1U);

/// Whether the safe image holds the network in use.
// uses-cert: stamp GOLD A516-0B59-05F7-5D84
bool isHeld(MirrorOutcome outcome) noexcept
{
    return outcome == MirrorOutcome::Copied ||
           outcome == MirrorOutcome::SameAlready;
}

}  // namespace

// uses-cert: stamp GOLD 5CE9-36F0-7BDF-F7CB
SafeCopySection::SafeCopySection(const MirrorStatusCell& status) noexcept
    : status_(status)
{
}

// uses-cert: stamp GOLD 05F2-45DD-BF97-F38E
SectionName SafeCopySection::name() const
{
    return SectionName::fixed(kJsonSafeCopyField);
}

// uses-cert: stamp GOLD 87F3-D662-3F05-4EA5
std::optional<SectionValue> SafeCopySection::renderValue() const
{
    const MirrorOutcome outcome = status_.get();
    JsonObjectBuilder json;
    json.addLiteral(kJsonCopiedField,
                    isHeld(outcome) ? kJsonTrue : kJsonFalse);
    json.addText(kJsonReasonField, kCopyNames[std::to_underlying(outcome)]);
    return sectionValueOrNone(json.str());
}

}  // namespace boot
