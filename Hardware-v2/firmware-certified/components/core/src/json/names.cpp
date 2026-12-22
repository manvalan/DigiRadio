// uses-cert: stamp-file GOLD 8E59-3260-C122-D773
/// @file
/// Whether an object already holds a name. Nothing is stored: the members
/// read so far are read again, so no memory is allocated.

#include <cstddef>

#include "core/json_constants.hpp"
#include "scan.hpp"

namespace core::json::detail {

namespace {

/// Whether two string contents, both already accepted, write the same
/// characters, however each of them spells them.
// uses-cert: stamp GOLD 2D9B-DF5F-732C-3005
bool sameCharacters(std::string_view left, std::string_view right)
{
    while (!left.empty() && !right.empty()) {
        if (takeCharacter(left) != takeCharacter(right)) {
            return false;
        }
    }
    return left.empty() && right.empty();
}

/// How the character changes the number of containers that are open.
// uses-cert: stamp GOLD FDCE-F8C7-D9F2-8371
int nestingChange(char symbol)
{
    if (symbol == kObjectOpen || symbol == kArrayOpen) {
        return 1;
    }
    if (symbol == kObjectClose || symbol == kArrayClose) {
        return -1;
    }
    return 0;
}

}  // namespace

// uses-cert: stamp GOLD C0C1-D0A5-72F3-A48F
bool isNameUsed(std::string_view members, std::string_view name)
{
    int inside = 0;
    while (!members.empty()) {
        if (members.front() != kQuote) {
            inside += nestingChange(members.front());
            members.remove_prefix(1);
            continue;
        }
        // The text was accepted before, so reading it again cannot fail.
        const std::string_view found = *scanString(members);
        skipWhitespace(members);
        if (inside == 0 && members.starts_with(kNameSeparator) &&
            sameCharacters(found, name)) {
            return true;
        }
    }
    return false;
}

}  // namespace core::json::detail
