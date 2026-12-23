// uses-cert: stamp-file GOLD B84D-D9D4-7624-00BC
/// @file
/// Host tests of GET and POST /api/dsp/cell.

#include <gtest/gtest.h>

#include <string>

#include "api/cell_endpoint.hpp"
#include "endpoint_test_support.hpp"
#include "fake_cell_port.hpp"

namespace {

using api_test::FakeCells;

/// The endpoint over its fakes.
// uses-cert: stamp GOLD 1683-03DC-9B00-B740
struct Rig {
    FakeCells cells;
    api_test::FakeCommandGate gate;
    api::CellEndpoint endpoint{cells, gate};

    // uses-cert: stamp GOLD F6FC-C587-5892-1460
    boot::HttpResponse post(const std::string& body)
    {
        return endpoint.handle(
            api_test::requestOf(boot::HttpMethod::Post, body));
    }
};

}  // namespace

/// A write answers what the cell then holds.
// uses-cert: stamp GOLD 4C69-621C-6B07-3777
TEST(CellEndpoint, WritesAndAnswersTheReadBack)
{
    Rig rig;
    const auto answer = rig.post(R"({"address":24802,"word":-1})");
    EXPECT_EQ(answer.status, boot::HttpStatus::Ok);
    EXPECT_EQ(answer.body,
              R"({"status":"ok","address":24802,"word":-1})");
}

/// The address of a read is in the query.
// uses-cert: stamp GOLD 9966-D819-44EA-2094
TEST(CellEndpoint, ReadsTheCellOfTheQuery)
{
    Rig rig;
    auto request = api_test::requestOf(boot::HttpMethod::Get);
    request.query = "address=1348";
    const auto answer = rig.endpoint.handle(request);
    EXPECT_EQ(answer.body, R"({"address":1348,"word":0})");
}

/// Registers and program memory are no cells: the port is not asked.
// uses-cert: stamp GOLD 3917-797C-5758-A703
TEST(CellEndpoint, RefusesAnAddressOutsideTheDataMemories)
{
    Rig rig;
    const auto answer = rig.post(R"({"address":61440,"word":1})");
    EXPECT_EQ(answer.status, boot::HttpStatus::BadRequest);
    EXPECT_EQ(rig.cells.writes, 0);
}
