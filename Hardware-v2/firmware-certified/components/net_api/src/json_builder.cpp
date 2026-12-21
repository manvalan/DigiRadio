// uses-cert: stamp-file GOLD 3E9E-1600-BFC0-768B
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

// uses-cert: stamp GOLD F5A9-8509-E975-ADEF
void JsonBuilder::addText(std::string_view name, std::string_view text)
{
    addMember(name, quotedText(text));
}

// uses-cert: stamp GOLD A879-045C-922A-A25B
void JsonBuilder::addSigned(std::string_view name, std::int64_t number)
{
    addMember(name, std::to_string(number));
}

// uses-cert: stamp GOLD D4E0-5794-4A8E-3D4F
void JsonBuilder::addUnsigned(std::string_view name, std::uint64_t number)
{
    addMember(name, std::to_string(number));
}

// uses-cert: stamp GOLD 8E67-D5D2-E3E9-798F
void JsonBuilder::addDecimal(std::string_view name, double number)
{
    addMember(name, decimalText(number));
}

// uses-cert: stamp GOLD 384A-8D97-52EC-D584
void JsonBuilder::addBool(std::string_view name, JsonBool flag)
{
    addMember(name, flag.value ? kTrueLiteral : kFalseLiteral);
}

// uses-cert: stamp GOLD 71E7-EE2E-F804-CB57
void JsonBuilder::addNull(std::string_view name)
{
    addMember(name, kNullLiteral);
}

// uses-cert: stamp GOLD 59AC-39B0-E927-33B8
void JsonBuilder::addObject(std::string_view name, const JsonBuilder &object)
{
    addMember(name, object.str());
}

// uses-cert: stamp GOLD 5763-AC11-A455-5A50
void JsonBuilder::addArray(std::string_view name, const JsonArrayBuilder &list)
{
    addMember(name, list.str());
}

// uses-cert: stamp GOLD B81F-6B7A-9319-ED0C
std::string JsonBuilder::str() const
{
    return enclosed(kObjectOpen, members_, kObjectClose);
}

// uses-cert: stamp GOLD 2C16-E973-6EB3-ED88
void JsonBuilder::addMember(std::string_view name, std::string_view valueText)
{
    std::string member = quotedText(name);
    member += kNameSeparator;
    member += valueText;
    appendItem(members_, member);
}

// uses-cert: stamp GOLD ED03-7AD7-5FB7-1F66
void JsonArrayBuilder::addObject(const JsonBuilder &object)
{
    appendItem(elements_, object.str());
}

// uses-cert: stamp GOLD FDC5-457F-A49F-60CC
void JsonArrayBuilder::addSigned(std::int64_t number)
{
    appendItem(elements_, std::to_string(number));
}

// uses-cert: stamp GOLD E48D-B72E-BF27-943D
std::string JsonArrayBuilder::str() const
{
    return enclosed(kArrayOpen, elements_, kArrayClose);
}

}  // namespace api
