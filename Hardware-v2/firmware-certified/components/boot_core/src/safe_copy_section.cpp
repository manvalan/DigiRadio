// uses-cert: stamp-file GOLD 89FF-73BC-B334-BC1E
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
    kJsonCopySafeKept,
});
static_assert(kCopyNames.size() ==
              std::to_underlying(MirrorOutcome::SafeKept) + 1U);

/// Whether the safe image holds the network in use.
// uses-cert: stamp GOLD 1F82-E80F-4367-1739
bool isHeld(MirrorOutcome outcome) noexcept
{
    return outcome == MirrorOutcome::Copied ||
           outcome == MirrorOutcome::SameAlready;
}

}  // namespace

// uses-cert: stamp GOLD D887-F426-5E35-8772
SafeCopySection::SafeCopySection(const MirrorStatusCell& status) noexcept
    : status_(status)
{
}

// uses-cert: stamp GOLD 3D9E-E499-567F-6C3D
SectionName SafeCopySection::name() const
{
    return SectionName::fixed(kJsonSafeCopyField);
}

// uses-cert: stamp GOLD DAD2-EFD3-A886-3D33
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
