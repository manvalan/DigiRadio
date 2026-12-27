// uses-cert: stamp-file GOLD 82F7-674C-EF7A-26B0
/// @file
/// Tools to declare the worst case of a health section: the longest word of
/// a table, the longest name an enum is given, and a section that shows a
/// declared text.
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "boot/health_section.hpp"
#include "../longest_words.hpp"
#include "../section_text.hpp"

namespace health_worst {

/// The worst case of one section: its name and its value at its longest,
/// nullopt when the section gives none.
// uses-cert: stamp GOLD C11A-D4AC-2E1F-230A
struct WorstCase {
    /// The name of the member.
    std::string_view name;
    /// Its value at its longest.
    std::optional<std::string> value;
};

using boot_test::longestOf;
using boot_test::longestWord;

/// The value of an enum, from the first one to the last one, that the
/// namer gives the longest name.
template <typename Enum, typename Namer>
// uses-cert: stamp GOLD 459D-EC46-3788-9C4A
Enum longestValueOf(Namer namer, Enum last)
{
    Enum longest = static_cast<Enum>(0);
    for (std::size_t at = 0; at <= std::to_underlying(last); ++at) {
        const auto value = static_cast<Enum>(at);
        const bool longer = namer(value).size() > namer(longest).size();
        longest = longer ? value : longest;
    }
    return longest;
}

/// The longest of the names the namer gives to the values of an enum, from
/// the first one to the last one.
template <typename Enum, typename Namer>
// uses-cert: stamp GOLD E23E-3C1F-7EB6-9EAE
std::string_view longestNameOf(Namer namer, Enum last)
{
    return namer(longestValueOf(namer, last));
}

/// The longer of the two texts.
// uses-cert: stamp GOLD E240-E2EC-4A3A-D6D6
inline std::string longerOf(std::string first, std::string second)
{
    return second.size() > first.size() ? second : first;
}

using boot_test::textOf;

/// A section, or a part of a group, whose value is a declared text: the
/// worst case of a section built from its field names and longest words.
// uses-cert: stamp GOLD 3267-71D3-213E-E14B
class DeclaredSection final : public boot::IHealthSection {
public:
    /// The worst case must outlive the section.
    // uses-cert: stamp GOLD C1F4-95B7-6D7A-871C
    explicit DeclaredSection(const WorstCase& worst) noexcept
        : worst_(worst)
    {
    }

    /// The name of the worst case.
    // uses-cert: stamp GOLD 671B-BCA3-DC11-3FEE
    [[nodiscard]] boot::SectionName name() const override
    {
        return boot::SectionName::check(worst_.name).value();
    }

    /// The declared value; one over the limit of a section is none.
    // uses-cert: stamp GOLD B59D-E2E1-55DD-66DA
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override
    {
        if (!worst_.value.has_value()) {
            return std::nullopt;
        }
        return boot::sectionValueOrNone(*worst_.value);
    }

private:
    const WorstCase& worst_;
};

}  // namespace health_worst
