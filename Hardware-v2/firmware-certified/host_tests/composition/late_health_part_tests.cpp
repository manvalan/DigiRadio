// uses-cert: stamp-file GOLD 49BC-4F45-C334-568E
/// @file
/// LateHealthPart before and after its section is bound.
#include <gtest/gtest.h>

#include <string>
#include <thread>

#include "composition/late_health_part.hpp"

namespace {

/// A section that always writes the same object.
// uses-cert: stamp GOLD B9C8-84F6-DB9C-1675
class FixedSection final : public boot::IHealthSection {
public:
    // uses-cert: stamp GOLD 33CD-75BA-3317-03F9
    [[nodiscard]] boot::SectionName name() const override
    {
        return boot::SectionName::fixed("other");
    }

    // uses-cert: stamp GOLD 7703-59FD-9FB7-8E92
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override
    {
        return boot::sectionValueOrNone(std::string{"{\"state\":\"ok\"}"});
    }
};

}  // namespace

// uses-cert: stamp GOLD D8AE-F1E5-A710-3D36
TEST(LateHealthPart, ItsNameIsTheOneItWasBuiltWith)
{
    const composition::LateHealthPart part{boot::SectionName::fixed("clock")};

    EXPECT_EQ(part.name().text(), "clock");
}

// uses-cert: stamp GOLD 1D52-0C2E-53C0-1A2D
TEST(LateHealthPart, ValueIsMissingBeforeTheSectionIsBound)
{
    const composition::LateHealthPart part{boot::SectionName::fixed("clock")};

    EXPECT_FALSE(part.renderValue().has_value());
}

// uses-cert: stamp GOLD E1DC-CDDF-3121-ABBF
TEST(LateHealthPart, ValueIsTheOneOfTheBoundSectionUnderItsOwnName)
{
    const FixedSection section;
    composition::LateHealthPart part{boot::SectionName::fixed("clock")};
    part.bind(section);

    const auto value = part.renderValue();
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(value->text(), "{\"state\":\"ok\"}");
    EXPECT_EQ(part.name().text(), "clock");
}

// uses-cert: stamp GOLD 01DE-BAF8-BA88-DC9A
TEST(LateHealthPart, AReaderOnAnotherTaskSeesTheBinding)
{
    // The health route reads from the server task while the start binds
    // from the boot task: the pointer is atomic.
    const FixedSection section;
    composition::LateHealthPart part{boot::SectionName::fixed("sleep")};

    std::thread reader([&part] {
        const auto value = part.renderValue();
        if (value.has_value()) {
            EXPECT_EQ(value->text(), "{\"state\":\"ok\"}");
        }
    });
    part.bind(section);
    reader.join();
    EXPECT_TRUE(part.renderValue().has_value());
}
