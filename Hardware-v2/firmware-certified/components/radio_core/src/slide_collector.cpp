// uses-cert: stamp-file GOLD 9730-93D0-40D2-3453
/// @file
/// The data groups of the slideshow.

#include "radio/slide_collector.hpp"

#include "radio/mot_header.hpp"

namespace radio {

// uses-cert: stamp GOLD 87B5-89EE-51CA-DA82
SlideCollector::SlideCollector(SlideShelf& shelf, SlidePresenter& presenter,
                               SlideCounters& counters) noexcept
    : assembler_(shelf), presenter_(presenter), counters_(counters)
{
}

// uses-cert: stamp GOLD 512B-8D44-C894-489A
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

// uses-cert: stamp GOLD 3465-1D27-3D5D-F387
void SlideCollector::reset() noexcept
{
    assembler_.drop();
    presenter_.clear();
}

// uses-cert: stamp GOLD C334-6C9B-C8D0-63C8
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

// uses-cert: stamp GOLD 2507-B47C-87AF-0548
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
