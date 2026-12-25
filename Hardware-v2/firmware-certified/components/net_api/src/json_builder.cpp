// uses-cert: stamp-file GOLD 69D5-4519-2FD5-87B2
/// @file
/// Member-by-member construction of objects and lists.

#include "api/json_builder.hpp"

#include "api/api_constants.hpp"
#include "json_format.hpp"

namespace api {

namespace {

/// Appends one item to a comma-separated list.
// uses-cert: stamp GOLD 7066-E399-B7FC-2CC5
void appendItem(std::string &items, std::string_view item)
{
    if (!items.empty()) {
        items += kItemSeparator;
    }
    items += item;
}

/// The items between the tokens that open and close their container.
// uses-cert: stamp GOLD 8DF2-6B22-0113-8850
std::string enclosed(char open, const std::string &items, char close)
{
    return open + items + close;
}

}  // namespace

// uses-cert: stamp GOLD 9A99-6077-5610-EC2A
void JsonBuilder::addText(std::string_view name, std::string_view text)
{
    addMember(name, quotedText(text));
}

// uses-cert: stamp GOLD 6F76-EB97-AECB-6607
void JsonBuilder::addSigned(std::string_view name, std::int64_t number)
{
    addMember(name, std::to_string(number));
}

// uses-cert: stamp GOLD B8E0-27A8-D2CC-9379
void JsonBuilder::addUnsigned(std::string_view name, std::uint64_t number)
{
    addMember(name, std::to_string(number));
}

// uses-cert: stamp GOLD 39F7-62AD-DE8E-60ED
void JsonBuilder::addDecimal(std::string_view name, double number)
{
    addMember(name, decimalText(number, kMaxDecimals));
}

// uses-cert: stamp GOLD A944-5000-B592-EEFD
void JsonBuilder::addFineDecimal(std::string_view name, double number)
{
    addMember(name, decimalText(number, kFineDecimals));
}

// uses-cert: stamp GOLD 5067-016B-190E-F2DA
void JsonBuilder::addNumber(std::string_view name, FormattedNumber number)
{
    addMember(name, styledText(number));
}

// uses-cert: stamp GOLD EDC1-DCC0-5D74-36BC
void JsonBuilder::addBool(std::string_view name, JsonBool flag)
{
    addMember(name, flag.value ? kTrueLiteral : kFalseLiteral);
}

// uses-cert: stamp GOLD 2A70-7FCC-206E-FABB
void JsonBuilder::addNull(std::string_view name)
{
    addMember(name, kNullLiteral);
}

// uses-cert: stamp GOLD 1139-6541-0D59-782A
void JsonBuilder::addObject(std::string_view name, const JsonBuilder &object)
{
    addMember(name, object.str());
}

// uses-cert: stamp GOLD 074A-108F-A82B-9EC4
void JsonBuilder::addArray(std::string_view name, const JsonArrayBuilder &list)
{
    addMember(name, list.str());
}

// uses-cert: stamp GOLD 87EC-6A67-FEA5-13ED
std::string JsonBuilder::str() const
{
    return enclosed(kObjectOpen, members_, kObjectClose);
}

// uses-cert: stamp GOLD 27A2-6311-8FD2-CAD6
void JsonBuilder::addMember(std::string_view name, std::string_view valueText)
{
    std::string member = quotedText(name);
    member += kNameSeparator;
    member += valueText;
    appendItem(members_, member);
}

// uses-cert: stamp GOLD 731A-A454-D49D-3AE2
void JsonArrayBuilder::addObject(const JsonBuilder &object)
{
    appendItem(elements_, object.str());
}

// uses-cert: stamp GOLD 3A5F-623A-A4E8-8E8E
void JsonArrayBuilder::addText(std::string_view text)
{
    appendItem(elements_, quotedText(text));
}

// uses-cert: stamp GOLD 4AAA-AE18-55BA-95E0
void JsonArrayBuilder::addArray(const JsonArrayBuilder &list)
{
    appendItem(elements_, list.str());
}

// uses-cert: stamp GOLD 7985-F48C-2AD4-BEC8
void JsonArrayBuilder::addBool(JsonBool flag)
{
    appendItem(elements_, flag.value ? kTrueLiteral : kFalseLiteral);
}

// uses-cert: stamp GOLD 10B6-45D8-0C1B-4677
void JsonArrayBuilder::addNull()
{
    appendItem(elements_, kNullLiteral);
}

// uses-cert: stamp GOLD 52A9-1C50-A258-0C65
void JsonArrayBuilder::addSigned(std::int64_t number)
{
    appendItem(elements_, std::to_string(number));
}

// uses-cert: stamp GOLD 0FC6-9FAE-3553-D76D
void JsonArrayBuilder::addNumber(FormattedNumber number)
{
    appendItem(elements_, styledText(number));
}

// uses-cert: stamp GOLD 3229-C95D-6D81-3A6A
std::string JsonArrayBuilder::str() const
{
    return enclosed(kArrayOpen, elements_, kArrayClose);
}

}  // namespace api
