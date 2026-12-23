// uses-cert: stamp-file GOLD 5DDD-2E0E-EB4D-3822
/// @file
/// Member-by-member construction of objects and lists.

#include "api/json_builder.hpp"

#include "api/api_constants.hpp"
#include "json_format.hpp"

namespace api {

namespace {

/// Appends one item to a comma-separated list.
// uses-cert: stamp GOLD 6951-58C5-0F15-EFE6
void appendItem(std::string &items, std::string_view item)
{
    if (!items.empty()) {
        items += kItemSeparator;
    }
    items += item;
}

/// The items between the tokens that open and close their container.
// uses-cert: stamp GOLD AC1C-BBCD-310D-BC0F
std::string enclosed(char open, const std::string &items, char close)
{
    return open + items + close;
}

}  // namespace

// uses-cert: stamp GOLD 6633-8B9E-A98A-5220
void JsonBuilder::addText(std::string_view name, std::string_view text)
{
    addMember(name, quotedText(text));
}

// uses-cert: stamp GOLD A00E-D53A-F238-8D14
void JsonBuilder::addSigned(std::string_view name, std::int64_t number)
{
    addMember(name, std::to_string(number));
}

// uses-cert: stamp GOLD 66F8-F8E5-B6AB-F48B
void JsonBuilder::addUnsigned(std::string_view name, std::uint64_t number)
{
    addMember(name, std::to_string(number));
}

// uses-cert: stamp GOLD E75B-AD2D-E85C-8664
void JsonBuilder::addDecimal(std::string_view name, double number)
{
    addMember(name, decimalText(number, kMaxDecimals));
}

// uses-cert: stamp GOLD AA5E-50A7-740B-6ED6
void JsonBuilder::addFineDecimal(std::string_view name, double number)
{
    addMember(name, decimalText(number, kFineDecimals));
}

// uses-cert: stamp GOLD 5EEC-6F82-8D7A-649B
void JsonBuilder::addNumber(std::string_view name, FormattedNumber number)
{
    addMember(name, styledText(number));
}

// uses-cert: stamp GOLD 03E6-00C6-FF2A-5E94
void JsonBuilder::addBool(std::string_view name, JsonBool flag)
{
    addMember(name, flag.value ? kTrueLiteral : kFalseLiteral);
}

// uses-cert: stamp GOLD 6D6C-8CC2-3EC5-C7D6
void JsonBuilder::addNull(std::string_view name)
{
    addMember(name, kNullLiteral);
}

// uses-cert: stamp GOLD 9285-790C-D2E4-77B9
void JsonBuilder::addObject(std::string_view name, const JsonBuilder &object)
{
    addMember(name, object.str());
}

// uses-cert: stamp GOLD 8357-2F67-4709-5B9A
void JsonBuilder::addArray(std::string_view name, const JsonArrayBuilder &list)
{
    addMember(name, list.str());
}

// uses-cert: stamp GOLD C1CC-D903-56D5-7DD1
std::string JsonBuilder::str() const
{
    return enclosed(kObjectOpen, members_, kObjectClose);
}

// uses-cert: stamp GOLD DC7B-AF61-8115-C870
void JsonBuilder::addMember(std::string_view name, std::string_view valueText)
{
    std::string member = quotedText(name);
    member += kNameSeparator;
    member += valueText;
    appendItem(members_, member);
}

// uses-cert: stamp GOLD 2922-E78C-2024-9620
void JsonArrayBuilder::addObject(const JsonBuilder &object)
{
    appendItem(elements_, object.str());
}

// uses-cert: stamp GOLD B4A3-EFA8-CFF9-C943
void JsonArrayBuilder::addText(std::string_view text)
{
    appendItem(elements_, quotedText(text));
}

// uses-cert: stamp GOLD 976A-01B8-6C19-9A74
void JsonArrayBuilder::addNull()
{
    appendItem(elements_, kNullLiteral);
}

// uses-cert: stamp GOLD 5E22-7C8B-7FFF-EADE
void JsonArrayBuilder::addSigned(std::int64_t number)
{
    appendItem(elements_, std::to_string(number));
}

// uses-cert: stamp GOLD 44AD-DD40-3D92-B163
void JsonArrayBuilder::addNumber(FormattedNumber number)
{
    appendItem(elements_, styledText(number));
}

// uses-cert: stamp GOLD C573-E4CF-B678-5855
std::string JsonArrayBuilder::str() const
{
    return enclosed(kArrayOpen, elements_, kArrayClose);
}

}  // namespace api
