// uses-cert: stamp-file GOLD F0DD-0022-2DCE-1248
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

// uses-cert: stamp GOLD 21DE-A8DF-286C-15E4
void JsonBuilder::addText(std::string_view name, std::string_view text)
{
    addMember(name, quotedText(text));
}

// uses-cert: stamp GOLD FCCB-9DCE-AC53-54D5
void JsonBuilder::addSigned(std::string_view name, std::int64_t number)
{
    addMember(name, std::to_string(number));
}

// uses-cert: stamp GOLD 029D-16A3-1BD4-9B81
void JsonBuilder::addUnsigned(std::string_view name, std::uint64_t number)
{
    addMember(name, std::to_string(number));
}

// uses-cert: stamp GOLD E7FB-C164-7F8C-A477
void JsonBuilder::addDecimal(std::string_view name, double number)
{
    addMember(name, decimalText(number, kMaxDecimals));
}

// uses-cert: stamp GOLD C1F7-EF8F-0899-D486
void JsonBuilder::addFineDecimal(std::string_view name, double number)
{
    addMember(name, decimalText(number, kFineDecimals));
}

// uses-cert: stamp GOLD ED0C-8916-B950-2A88
void JsonBuilder::addBool(std::string_view name, JsonBool flag)
{
    addMember(name, flag.value ? kTrueLiteral : kFalseLiteral);
}

// uses-cert: stamp GOLD C5E5-F08D-F9DF-7340
void JsonBuilder::addNull(std::string_view name)
{
    addMember(name, kNullLiteral);
}

// uses-cert: stamp GOLD 555B-3A4D-6A2F-F3EA
void JsonBuilder::addObject(std::string_view name, const JsonBuilder &object)
{
    addMember(name, object.str());
}

// uses-cert: stamp GOLD 9C32-B7C2-E7D4-FFA5
void JsonBuilder::addArray(std::string_view name, const JsonArrayBuilder &list)
{
    addMember(name, list.str());
}

// uses-cert: stamp GOLD 5932-0FE6-A449-F8AF
std::string JsonBuilder::str() const
{
    return enclosed(kObjectOpen, members_, kObjectClose);
}

// uses-cert: stamp GOLD A5C7-9370-B06C-07A2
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
