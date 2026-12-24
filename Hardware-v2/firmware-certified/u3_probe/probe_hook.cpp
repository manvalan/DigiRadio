// uses-cert: stamp-file GOLD 26FA-A887-AAE5-23D7
/// @file
/// Joins the probe to an unchanged composition through the --wrap of the
/// linker (probe.cmake): the start of the audio runs the probes first, and
/// the list of the health sections gains "u3_probe".
#include <algorithm>
#include <array>
#include <expected>
#include <memory>
#include <span>

#include "probe_run.hpp"
#include "probe_section.hpp"
#include "storage_shell/idf_u3_bit_bang.hpp"
#include "wiring.hpp"

namespace u3probe {
namespace {

/// The one record of the boot. The two linker seams below have no object
/// in common to carry it, so it is reached through this function.
// uses-cert: stamp GOLD 59C5-F408-2AEE-6AA2
ProbeRecord& bootRecord()
{
    static const auto record = std::make_unique<ProbeRecord>();
    return *record;
}

/// Its health member.
// uses-cert: stamp GOLD E827-F658-FE54-57A0
const boot::IHealthSection& bootSection()
{
    static const ProbeSection section{bootRecord()};
    return section;
}

}  // namespace

/// firmware::startAudio as written.
void realStartAudio(firmware::Board& board)
    asm("__real__ZN8firmware10startAudioERNS_5BoardE");

/// What the boot calls instead.
void probeThenStartAudio(firmware::Board& board)
    asm("__wrap__ZN8firmware10startAudioERNS_5BoardE");

/// The analog domain is locked off for the whole boot; SPI2 is not yet
/// taken by the audio.
// uses-cert: stamp GOLD BF9A-72E4-C191-7445
void probeThenStartAudio(firmware::Board& board)
{
    board.base.platform.gate.lockForOta();
    storage_shell::IdfU3BitBang pins;
    runProbes(pins, bootRecord());
    realStartAudio(board);
}

/// The list type of the health card.
using Sections =
    std::expected<boot::HealthSections, boot::HealthSectionError>;

/// boot::HealthSections::create as written.
Sections realCreate(std::span<const boot::IHealthSection* const> sections)
    asm("__real__ZN4boot14HealthSections6createESt4spanIKPKNS_"
        "14IHealthSectionELj4294967295EE");

/// What the composition calls instead.
Sections createWithProbe(
    std::span<const boot::IHealthSection* const> sections)
    asm("__wrap__ZN4boot14HealthSections6createESt4spanIKPKNS_"
        "14IHealthSectionELj4294967295EE");

/// The same list with "u3_probe" last; a full list is left as it is.
// uses-cert: stamp GOLD 913C-F4FA-F87D-6B74
Sections createWithProbe(
    std::span<const boot::IHealthSection* const> sections)
{
    std::array<const boot::IHealthSection*, boot::kMaxHealthSections>
        joined{};
    if (sections.size() >= joined.size()) {
        return realCreate(sections);
    }
    const auto end = std::ranges::copy(sections, joined.begin()).out;
    *end = &bootSection();
    return realCreate(std::span{joined}.first(sections.size() + 1));
}

}  // namespace u3probe
