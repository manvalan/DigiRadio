// uses-cert: stamp-file GOLD 9E5C-BB37-46AB-F364
/// @file
/// The cell routes: gate, request, the port, answer.
#include "api/cell_endpoint.hpp"

#include "api/cell_codec.hpp"
#include "api/dsp_answers.hpp"
#include "api/endpoint_answers.hpp"

namespace api {
namespace {

/// What the read serves.
constexpr Route kReadRoute{boot::HttpMethod::Get,
                           commands::CommandId::DspRead};

/// What the write serves.
constexpr Route kWriteRoute{boot::HttpMethod::Post,
                            commands::CommandId::DspWrite};

}  // namespace

// uses-cert: stamp GOLD 1473-1259-65D0-0B57
boot::HttpResponse CellEndpoint::handle(const boot::HttpRequest& request)
{
    const bool posted = request.method == boot::HttpMethod::Post;
    return posted ? write(request) : read(request);
}

// uses-cert: stamp GOLD 1927-ACD1-73F1-0352
boot::HttpResponse CellEndpoint::read(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kReadRoute, gate_)) {
        return *refusal;
    }
    const auto cell = parseCellQuery(request.query);
    if (!cell) {
        return requestErrorResponse(BodyRule::ByMember, cell.error());
    }
    const auto word = port_.read(*cell);
    if (!word) {
        return dspFailureResponse(word.error());
    }
    return okResponse(serializeCell({*cell, *word}));
}

// uses-cert: stamp GOLD 991F-1F2A-3184-437F
boot::HttpResponse CellEndpoint::write(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kWriteRoute, gate_)) {
        return *refusal;
    }
    const auto wanted = parseCellWrite(request.body);
    if (!wanted) {
        return requestErrorResponse(BodyRule::ByMember, wanted.error());
    }
    const auto held = port_.write(wanted->cell, wanted->word)
                          .and_then([this, &wanted] {
                              return port_.read(wanted->cell);
                          });
    if (!held) {
        return dspFailureResponse(held.error());
    }
    return okResponse(serializeWrittenCell({wanted->cell, *held}));
}

}  // namespace api
