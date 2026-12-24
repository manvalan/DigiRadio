// uses-cert: stamp-file GOLD C595-9A78-956B-BA43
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
// uses-cert: stamp GOLD F5AC-0CD8-FCAB-6CDB
bool isPlausible(std::byte character) noexcept
{
    return character >= kRdsFirstPrintable && character != kRdsDelete;
}

/// Whether blocks B and D of the group can be used.
// uses-cert: stamp GOLD FB00-580C-FEB9-E07F
bool carriesName(const RdsGroup& group) noexcept
{
    return group.code().type() == kRdsPsType &&
           group.quality(RdsBlockId::B) != BlockQuality::Rejected &&
           group.quality(RdsBlockId::D) != BlockQuality::Rejected;
}

}  // namespace

// uses-cert: stamp GOLD 3EFC-D0FC-44E0-962A
void PsAssembler::apply(const RdsGroup& group) noexcept
{
    if (!carriesName(group)) {
        return;
    }
    offer(group.word(RdsBlockId::B).value & kPsSegmentMask,
          group.word(RdsBlockId::D));
}

// uses-cert: stamp GOLD 8F55-7B7F-BBFD-6BD4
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

// uses-cert: stamp GOLD 6816-727F-752B-4672
std::span<std::byte, 2> PsAssembler::at(std::size_t segment) noexcept
{
    return std::span(candidate_).subspan(segment * 2).first<2>();
}

// uses-cert: stamp GOLD 8C00-0EDA-02B3-5EA6
void PsAssembler::confirm(std::size_t segment) noexcept
{
    std::ranges::copy(at(segment), confirmed_.begin() + segment * 2);
    ok_.set(segment);
    publish();
}

// uses-cert: stamp GOLD 13B6-B17F-FDB0-78A1
void PsAssembler::publish() noexcept
{
    const PsName whole = PsName::fromEbuLatin(confirmed_);
    if (ok_.all() && !whole.empty()) {
        name_ = whole;
    }
}

// uses-cert: stamp GOLD 7C0A-ECD1-B667-17FB
std::optional<PsName> PsAssembler::name() const noexcept
{
    return name_;
}

// uses-cert: stamp GOLD BD56-1B1D-7ECC-63DC
void PsAssembler::reset() noexcept
{
    seen_.reset();
    ok_.reset();
    name_.reset();
}

}  // namespace radio
