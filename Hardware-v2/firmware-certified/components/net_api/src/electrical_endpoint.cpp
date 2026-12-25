// uses-cert: stamp-file GOLD 04DE-7E80-980A-4F53
/// @file
/// The electrical route: gate, query, one look at the history, answer.

#include "api/electrical_endpoint.hpp"

#include <optional>

#include "api/electrical_codec.hpp"
#include "api/electrical_query.hpp"
#include "api/electrical_query_constants.hpp"
#include "api/endpoint_answers.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

/// The estimates and the page, taken in one look at the history.
// uses-cert: stamp GOLD B8FA-FC0E-E0D6-779F
void readHistory(ElectricalAnswer& answer, const power::HistoryCell& cell,
                 const ElectricalQuery& query)
{
    const power::PowerStatus status =
        answer.report ? answer.report->status : power::PowerStatus{};
    cell.read([&](const power::ElectricalHistory& history) {
        answer.drain = power::drainOf(status, history);
        if (query.history == HistoryAsk::With) {
            answer.history = pageOf(history, query.from);
        }
    });
}

}  // namespace

// uses-cert: stamp GOLD D08F-F9A6-2CE9-9747
boot::HttpResponse ElectricalEndpoint::handle(
    const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Get, commands::CommandId::SystemRead};
    if (const auto refusal = refusalOf(request, route, ports_.gate)) {
        return *refusal;
    }
    const auto query = parseElectricalQuery(request.query);
    if (!query) {
        return {boot::HttpStatus::BadRequest, errorAnswer(kInvalidQuery)};
    }
    ElectricalAnswer answer{.report = ports_.status.report(),
                            .loads = ports_.loads.loads()};
    readHistory(answer, ports_.history, *query);
    return okResponse(serializeElectrical(answer));
}

}  // namespace api
