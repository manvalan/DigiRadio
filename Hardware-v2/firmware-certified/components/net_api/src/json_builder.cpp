// uses-cert: stamp-file GOLD 05B4-879B-C49F-CDF6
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

// uses-cert: stamp GOLD E040-2AA3-D8C6-79CD
void JsonBuilder::addText(std::string_view name, std::string_view text)
{
    addMember(name, quotedText(text));
}

// uses-cert: stamp GOLD A1AD-6C7E-6DCB-EB15
void JsonBuilder::addSigned(std::string_view name, std::int64_t number)
{
    addMember(name, std::to_string(number));
}

// uses-cert: stamp GOLD 8DD2-8960-5119-1E96
void JsonBuilder::addUnsigned(std::string_view name, std::uint64_t number)
{
    addMember(name, std::to_string(number));
}

// uses-cert: stamp GOLD D603-E20C-B7E4-D730
void JsonBuilder::addDecimal(std::string_view name, double number)
{
    addMember(name, decimalText(number));
}

// uses-cert: stamp GOLD CCC2-AFC3-4153-B329
void JsonBuilder::addBool(std::string_view name, JsonBool flag)
{
    addMember(name, flag.value ? kTrueLiteral : kFalseLiteral);
}

// uses-cert: stamp GOLD BFB0-FA95-2310-76A4
void JsonBuilder::addObject(std::string_view name, const JsonBuilder &object)
{
    addMember(name, object.str());
}

// uses-cert: stamp GOLD 37DE-AF46-6F40-4EDF
void JsonBuilder::addArray(std::string_view name, const JsonArrayBuilder &list)
{
    addMember(name, list.str());
}

// uses-cert: stamp GOLD 1B07-620B-4110-EFE4
std::string JsonBuilder::str() const
{
    return enclosed(kObjectOpen, members_, kObjectClose);
}

// uses-cert: stamp GOLD 6B61-D716-F930-594D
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
