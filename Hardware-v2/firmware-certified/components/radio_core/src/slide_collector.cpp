// uses-cert: stamp-file GOLD 7347-7643-E359-5B36
/// @file
/// The data groups of the slideshow.

#include "radio/slide_collector.hpp"

#include "radio/mot_header.hpp"

namespace radio {

// uses-cert: stamp GOLD CA61-1C14-0312-D8FE
SlideCollector::SlideCollector(SlideShelf& shelf, SlidePresenter& presenter,
                               SlideCounters& counters) noexcept
    : assembler_(shelf), presenter_(presenter), counters_(counters)
{
}

// uses-cert: stamp GOLD 2448-012B-32C8-805D
void SlideCollector::accept(std::span<const std::byte> group)
{
    const auto parsed = parseMscGroup(group);
    if (!parsed) {
        ++counters_.discarded;
        return;
    }
    const RadioStatus taken = parsed->type == MotGroupType::Header
                                  ? takeHeader(*parsed)
                                  : takeBody(*parsed);
    if (!taken) {
        ++counters_.discarded;
    }
}

// uses-cert: stamp GOLD 12E5-83E5-6545-3A76
void SlideCollector::reset() noexcept
{
    assembler_.drop();
    presenter_.clear();
}

// uses-cert: stamp GOLD 9451-0771-92CA-E109
RadioStatus SlideCollector::takeHeader(const MscGroup& group)
{
    // A header fits one segment; a split one fails on its HeaderSize.
    const auto header = group.number.value() == 0
                            ? parseMotHeader(group.segment)
                            : std::unexpected(RadioError::BadReply);
    if (header && header->kind == HeaderKind::Update) {
        presenter_.retime(header->name, header->trigger);
        return {};
    }
    assembler_.follow(group.id);
    if (!header) {
        return std::unexpected(header.error());
    }
    if (presenter_.knows(header->name)) {
        presenter_.retime(header->name, header->trigger);
        return {};
    }
    presenter_.discardHeld();
    return assembler_.start(group.id, *header);
}

// uses-cert: stamp GOLD 4745-851B-D158-6D34
RadioStatus SlideCollector::takeBody(const MscGroup& group)
{
    const auto added = assembler_.add(group);
    if (!added) {
        return added;
    }
    const auto whole = assembler_.finished();
    if (whole) {
        ++counters_.completed;
        assembler_.drop();
        presenter_.offer(*whole);
    }
    return {};
}

}  // namespace radio
