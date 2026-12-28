// uses-cert: stamp-file GOLD A522-672E-5876-5086
/// @file
/// The bodies of the crystal job.

#include "api/crystal_job_codec.hpp"

#include <cstddef>
#include <cstdint>

#include "api/crystal_job_keys.hpp"
#include "api/curve_keys.hpp"
#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "crystal_json.hpp"

namespace api {

namespace {

/// The word of a value in the table of its enum.
template <typename Words, typename Value>
// uses-cert: stamp GOLD 3E11-4B44-711E-DE5A
std::string_view tokenIn(const Words& words, Value value)
{
    return words.at(static_cast<std::size_t>(value));
}

/// The policy of a word; OutOfRange for a word that names none.
// uses-cert: stamp GOLD 7138-E069-183E-280B
std::expected<TrimPolicy, ApiError> policyOf(std::string_view word)
{
    for (std::size_t place = 0; place < tokens::kTrimPolicyWords.size();
         ++place) {
        if (tokens::kTrimPolicyWords.at(place) == word) {
            return static_cast<TrimPolicy>(place);
        }
    }
    return std::unexpected(ApiError::OutOfRange);
}

/// The request with the second station of the body, when it states one.
// uses-cert: stamp GOLD 2CE4-2249-4BCF-D480
std::expected<CrystalJobRequest, ApiError> withSecondStation(
    const JsonObject& body, CrystalJobRequest request)
{
    const auto second = fmStationOf(body, keys::kSecond);
    if (!second && second.error() != ApiError::MissingField) {
        return std::unexpected(second.error());
    }
    request.second = second ? std::optional{*second} : std::nullopt;
    return request;
}

/// The request with the policy of the body, Search when it states none.
// uses-cert: stamp GOLD 8D12-5C28-F7B7-9F0D
std::expected<CrystalJobRequest, ApiError> withTrim(
    const JsonObject& body, CrystalJobRequest request)
{
    const auto word = body.text(keys::kTrim);
    if (!word) {
        return word.error() == ApiError::MissingField
                   ? std::expected<CrystalJobRequest, ApiError>{request}
                   : std::unexpected(word.error());
    }
    return policyOf(*word).transform([&request](TrimPolicy policy) {
        request.trim = policy;
        return request;
    });
}

/// The whole request of a job.
// uses-cert: stamp GOLD 3D43-7D91-027E-2A2A
std::expected<CrystalJobRequest, ApiError> jobRequestOf(
    const JsonObject& body)
{
    const auto station = fmStationOf(body, keys::kStation);
    if (!station) {
        return std::unexpected(station.error());
    }
    return withSecondStation(body, {.station = *station})
        .and_then([&body](const CrystalJobRequest& request) {
            return withTrim(body, request);
        });
}

/// One capacitor tried.
// uses-cert: stamp GOLD 35B9-688C-55BF-8543
JsonBuilder trimPointOf(const TrimPointView& point)
{
    JsonBuilder object;
    object.addUnsigned(keys::kCtun, point.ctun);
    object.addSigned(keys::kPpm, point.offset.value());
    return object;
}

/// The values proposed, with the offset and the stations they come from.
// uses-cert: stamp GOLD 612B-AE63-18F3-3325
JsonBuilder jobProposalOf(const CrystalProposalView& proposal)
{
    JsonBuilder object;
    addCrystalChange(object, proposal.proposed);
    object.addSigned(keys::kFreqoffPpm, proposal.offset.value());
    object.addUnsigned(keys::kStations,
                       static_cast<std::uint64_t>(proposal.stations));
    object.addBool(keys::kUnchanged, JsonBool{proposal.change ==
                                              ProposalChange::Unchanged});
    return object;
}

/// The values in use and their origin.
// uses-cert: stamp GOLD C29E-790A-31D4-0DEB
JsonBuilder crystalInUseOf(const CrystalInUseView& inUse)
{
    JsonBuilder object;
    addCrystalChange(object, inUse.values);
    object.addText(keys::kOrigin,
                   tokenIn(tokens::kCrystalOriginWords, inUse.origin));
    return object;
}

}  // namespace

// uses-cert: stamp GOLD 0BDB-8E33-90BE-59BB
std::expected<CrystalJobRequest, ApiError> parseCrystalJobRequest(
    std::string_view body)
{
    return JsonReader::parse(body).and_then(jobRequestOf);
}

// uses-cert: stamp GOLD 466F-F79D-CE58-E995
std::string serializeCrystalJob(const CrystalJobView& job)
{
    JsonArrayBuilder points;
    for (const TrimPointView& point : job.points) {
        points.addObject(trimPointOf(point));
    }
    JsonBuilder body;
    body.addText(keys::kState,
                 tokenIn(tokens::kCrystalJobStateWords, job.state));
    body.addSigned(keys::kProgress, job.progress.value());
    body.addArray(keys::kPoints, points);
    if (job.proposal) {
        body.addObject(keys::kProposal, jobProposalOf(*job.proposal));
    }
    if (job.error) {
        body.addText(keys::kError,
                     tokenIn(tokens::kCrystalJobErrorWords, *job.error));
    }
    body.addObject(keys::kInUse, crystalInUseOf(job.inUse));
    return body.str();
}

// uses-cert: stamp GOLD D584-8D92-B430-711A
std::string serializeCrystalInUse(const CrystalInUseView& inUse)
{
    return crystalInUseOf(inUse).str();
}

}  // namespace api
