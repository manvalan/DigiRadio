// uses-cert: stamp-file GOLD 7FEB-3727-EE5B-07CC
/// @file
/// The programme service name.

#include "radio/ps_assembler.hpp"

#include <algorithm>
#include <span>

#include "radio/rds_characters.hpp"

namespace radio {

namespace {

/// A corrupted block reads as a control code more often than as a wrong
/// letter, so such a pair is not taken.
// uses-cert: stamp GOLD 4EF9-8E96-5863-BB10
bool isPlausible(std::byte character) noexcept
{
    return character >= kRdsFirstPrintable && character != kRdsDelete;
}

/// Whether blocks B and D of the group can be used.
// uses-cert: stamp GOLD 0DC9-A140-320C-951F
bool carriesName(const RdsGroup& group) noexcept
{
    return group.code().type() == kRdsPsType &&
           group.quality(RdsBlockId::B) != BlockQuality::Rejected &&
           group.quality(RdsBlockId::D) != BlockQuality::Rejected;
}

}  // namespace

// uses-cert: stamp GOLD E9D7-F3A0-3F20-694C
void PsAssembler::apply(const RdsGroup& group) noexcept
{
    if (!carriesName(group)) {
        return;
    }
    offer(group.word(RdsBlockId::B).value & kPsSegmentMask,
          group.word(RdsBlockId::D));
}

// uses-cert: stamp GOLD 7D42-16EB-DD16-5E9C
void PsAssembler::offer(std::size_t segment, RdsWord characters) noexcept
{
    const auto read = charactersOf(characters);
    if (!std::ranges::all_of(read, isPlausible)) {
        return;
    }
    if (seen_.test(segment) && std::ranges::equal(at(segment), read)) {
        confirm(segment);
        return;
    }
    // The station moved on or the group was noise: nothing confirmed so
    // far belongs with what comes next.
    if (seen_.test(segment)) {
        ok_.reset();
    }
    std::ranges::copy(read, at(segment).begin());
    seen_.set(segment);
}

// uses-cert: stamp GOLD 1B68-824F-3F65-33DD
std::span<std::byte, 2> PsAssembler::at(std::size_t segment) noexcept
{
    return std::span(candidate_).subspan(segment * 2).first<2>();
}

// uses-cert: stamp GOLD 1BFA-D65D-2C3C-0459
void PsAssembler::confirm(std::size_t segment) noexcept
{
    std::ranges::copy(at(segment), confirmed_.begin() + segment * 2);
    ok_.set(segment);
    publish();
}

// uses-cert: stamp GOLD A3C2-454D-C332-E03E
void PsAssembler::publish() noexcept
{
    const PsName whole = PsName::fromEbuLatin(confirmed_);
    if (ok_.all() && !whole.empty()) {
        name_ = whole;
    }
}

// uses-cert: stamp GOLD 376B-5DD4-8522-1E1D
std::optional<PsName> PsAssembler::name() const noexcept
{
    return name_;
}

// uses-cert: stamp GOLD 07C0-C5CE-030C-221C
void PsAssembler::reset() noexcept
{
    seen_.reset();
    ok_.reset();
    name_.reset();
}

}  // namespace radio
