// uses-cert: stamp-file GOLD 7E9D-2906-82EE-956D
/// @file
/// One object for each probe.
#include "probe_section.hpp"

#include <string>
#include <utility>

#include "boot/json_writer.hpp"

namespace u3probe {
namespace {

/// Appends the two digits of a byte; std::format would add far more code
/// and stack to the HTTP task.
// uses-cert: stamp GOLD 7B4F-A80D-FF8F-0F8D
void appendHex(std::string& text, std::uint8_t byte)
{
    text += kHexDigits[byte >> kNibbleBits];
    text += kHexDigits[byte & kNibbleMask];
}

/// The ID and the status, as hexadecimal texts.
// uses-cert: stamp GOLD A4E8-0F44-B169-CC55
void addAnswer(boot::JsonObjectBuilder& json, const ProbeResult& result)
{
    std::string id;
    appendHex(id, result.id.manufacturer);
    appendHex(id, result.id.type);
    appendHex(id, result.id.capacity);
    std::string status;
    appendHex(status, result.status);
    json.addText("id", id);
    json.addText("sr", status);
}

/// The pad of DO and the route of the Q input.
// uses-cert: stamp GOLD 608A-1FE7-C007-F922
void addPad(boot::JsonObjectBuilder& json, const PadState& pad)
{
    json.addNumber("fn", pad.function);
    json.addNumber("ie", pad.inputEnabled ? 1 : 0);
    json.addNumber("pu", pad.pullUp ? 1 : 0);
    json.addNumber("pd", pad.pullDown ? 1 : 0);
    json.addLiteral("in", std::to_string(pad.routedFrom));
}

/// One probe: its letter, its answer or its error, and the pad.
// uses-cert: stamp GOLD 98C7-BB3E-2ADF-7B7D
std::string probeJson(const ProbeResult& result)
{
    boot::JsonObjectBuilder json;
    json.addText("p", std::string(1, result.label));
    if (result.error == 0) {
        addAnswer(json, result);
    } else {
        json.addLiteral("err", std::to_string(result.error));
    }
    addPad(json, result.pad);
    return json.str();
}

/// Every probe of a published record.
// uses-cert: stamp GOLD 3DCB-51A6-E9F4-152C
std::string doneJson(const ProbeRecord& record)
{
    std::string json{R"({"state":"done","probes":[)"};
    const char* separator = "";
    for (const ProbeResult& result : record.results()) {
        json += separator;
        json += probeJson(result);
        separator = ",";
    }
    json += "]}";
    return json;
}

}  // namespace

// uses-cert: stamp GOLD E689-A876-0C77-3CCF
boot::SectionName ProbeSection::name() const
{
    return boot::SectionName::fixed(kSectionName);
}

// uses-cert: stamp GOLD 3F09-3C2F-63D8-9F43
std::optional<boot::SectionValue> ProbeSection::renderValue() const
{
    std::string json = record_.published() ? doneJson(record_)
                                           : std::string{kPendingJson};
    return boot::sectionValueOrNone(std::move(json));
}

}  // namespace u3probe
