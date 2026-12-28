// uses-cert: stamp-file GOLD 8064-1A18-5CB9-216C
/// @file
/// The curve bodies.

#include "api/curve_codec.hpp"

#include <cstddef>

#include "api/curve_constants.hpp"
#include "api/curve_keys.hpp"
#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"

namespace api {

namespace {

/// The word of an enum value in its table.
template <typename Words, typename Value>
// uses-cert: stamp GOLD 790F-C0A2-965C-B00A
std::string_view wordOf(const Words& words, Value value)
{
    return words.at(static_cast<std::size_t>(value));
}

/// The names of the list, 1 to kMaxCurveChannels of them.
// uses-cert: stamp GOLD CE0C-1BAD-76D1-C997
std::expected<CurveChannels, ApiError> namesOf(const JsonArray& list)
{
    if (list.size() == 0 || list.size() > kMaxCurveChannels) {
        return std::unexpected(ApiError::OutOfRange);
    }
    CurveChannels channels;
    for (std::size_t place = 0; place < list.size(); ++place) {
        auto name = list.text(place);
        if (!name) {
            return std::unexpected(name.error());
        }
        channels.names.push_back(std::move(*name));
    }
    return channels;
}

/// VARM and VARB, with the members of the object they go in.
// uses-cert: stamp GOLD D2E0-3CF7-5CB8-B28B
JsonBuilder lineOf(const VaractorCodesView& codes)
{
    JsonBuilder line;
    line.addSigned(keys::kVarm, codes.varm);
    line.addSigned(keys::kVarb, codes.varb);
    return line;
}

/// One measured point.
// uses-cert: stamp GOLD 07A0-2DC5-52BC-4867
JsonBuilder pointOf(const CurvePointView& point)
{
    JsonBuilder object;
    object.addText(keys::kChannel, point.channel);
    object.addUnsigned(keys::kAntcap, point.antcap);
    object.addDecimal(keys::kRssi, point.rssi);
    return object;
}

/// The proposal and the bests it was made from.
// uses-cert: stamp GOLD 469A-505A-11A9-BAA3
JsonBuilder proposalOf(const CurveProposalView& proposal)
{
    JsonArrayBuilder bests;
    for (const CurveBestView& best : proposal.best) {
        JsonBuilder object;
        object.addText(keys::kChannel, best.channel);
        object.addUnsigned(keys::kAntcap, best.antcap);
        bests.addObject(object);
    }
    JsonBuilder object = lineOf(proposal.codes);
    object.addText(keys::kProposalKind,
                   wordOf(tokens::kCurveKindWords, proposal.kind));
    object.addArray(keys::kBest, bests);
    return object;
}

/// The line in use and its origin.
// uses-cert: stamp GOLD 6997-1AB2-2BAD-C4EC
JsonBuilder inUseOf(const VaractorInUseView& inUse)
{
    JsonBuilder object = lineOf(inUse.codes);
    object.addText(keys::kOrigin,
                   wordOf(tokens::kVaractorOriginWords, inUse.origin));
    return object;
}

}  // namespace

// uses-cert: stamp GOLD ED3F-FB97-20E4-B531
std::expected<CurveChannels, ApiError> parseCurveRequest(
    std::string_view body)
{
    if (body.empty()) {
        return CurveChannels{};
    }
    const auto object = JsonReader::parse(body);
    if (!object) {
        return std::unexpected(object.error());
    }
    const auto list = object->array(keys::kChannels);
    if (!list && list.error() == ApiError::MissingField) {
        return CurveChannels{};
    }
    return list.and_then(namesOf);
}

// uses-cert: stamp GOLD 0FE5-B528-84C1-AAE6
std::string serializeCurve(const CurveJobView& curve)
{
    JsonArrayBuilder points;
    for (const CurvePointView& point : curve.points) {
        points.addObject(pointOf(point));
    }
    JsonBuilder body;
    body.addText(keys::kState, wordOf(tokens::kCurveStateWords, curve.state));
    body.addSigned(keys::kProgress, curve.progress.value());
    body.addArray(keys::kPoints, points);
    if (curve.proposal) {
        body.addObject(keys::kProposal, proposalOf(*curve.proposal));
    }
    if (curve.error) {
        body.addText(keys::kError,
                     wordOf(tokens::kCurveErrorWords, *curve.error));
    }
    body.addObject(keys::kInUse, inUseOf(curve.inUse));
    return body.str();
}

// uses-cert: stamp GOLD 945C-3213-82A9-ACD3
std::string serializeInUse(const VaractorInUseView& inUse)
{
    return inUseOf(inUse).str();
}

}  // namespace api
