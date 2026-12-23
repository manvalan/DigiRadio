// uses-cert: stamp-file GOLD DC0B-7FCE-4FF0-694F
/// @file
/// Host tests of the DAB service list read through the tuner.

#include <algorithm>

#include <gtest/gtest.h>

#include "dab_events_test_constants.hpp"
#include "dab_test_constants.hpp"
#include "dab_tuner_rig.hpp"

namespace {

using radio_test::DabRig;

/// The whole reply of GET_DIGITAL_SERVICE_LIST with two services.
// uses-cert: stamp GOLD 4076-8D70-942F-9E21
radio_test::Bytes twoServicesReply()
{
    radio_test::Bytes reply = radio_test::bytesOf(radio_test::kReplyHead);
    reply.insert(reply.end(), radio_test::kTwoServices.begin(),
                 radio_test::kTwoServices.end());
    return reply;
}

/// Replies: command taken, then the list, read twice.
// uses-cert: stamp GOLD A293-4813-C8F8-10A4
void scriptList(radio_test::FakeRadioSpi& spi)
{
    spi.addReply(radio_test::kStcPending);
    spi.addReply(twoServicesReply());
}

/// Bytes asked by each read, oldest first.
// uses-cert: stamp GOLD 3155-44B4-F433-A2C7
std::vector<std::size_t> readSizes(const radio_test::FakeRadioSpi& spi)
{
    std::vector<std::size_t> sizes;
    for (const radio_test::Transfer& each : spi.transfers()) {
        if (each.wanted != 0) {
            sizes.push_back(each.wanted);
        }
    }
    return sizes;
}

/// The load fails with BadReply after reading only SIZE.
// uses-cert: stamp GOLD C214-5B13-1879-6A77
void expectBadSize(std::span<const std::uint8_t> head)
{
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(head);
    const auto result = rig.tuner.loadServiceList();
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::BadReply);
    EXPECT_EQ(readSizes(rig.chip.spi).size(), 2);
    EXPECT_FALSE(rig.tuner.serviceList().has_value());
}

}  // namespace

/// One command, SIZE first, then SIZE and the bytes it counts.
// uses-cert: stamp GOLD 0790-CEFB-2EB2-8693
TEST(DabTunerList, ReadsSizeThenTheWholeList)
{
    DabRig rig;
    scriptList(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.loadServiceList().has_value());
    const std::vector<radio_test::Bytes> expected = {
        radio_test::bytesOf(radio_test::kServiceListBytes)};
    EXPECT_EQ(rig.chip.writes(), expected);
    const std::vector<std::size_t> reads = {
        radio_test::kStcPending.size(), radio_test::kSizeReadBytes,
        twoServicesReply().size()};
    EXPECT_EQ(readSizes(rig.chip.spi), reads);
}

/// serviceList() answers a copy of what was read.
// uses-cert: stamp GOLD CDCA-AB8B-D607-1B76
TEST(DabTunerList, KeepsTheServices)
{
    DabRig rig;
    scriptList(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.loadServiceList().has_value());
    const auto list = rig.tuner.serviceList();
    ASSERT_TRUE(list.has_value());
    ASSERT_EQ(list->services().size(), 2);
    EXPECT_EQ(list->services()[0].name(), radio_test::kFirstLabel);
    EXPECT_EQ(list->services()[1].serviceId, radio_test::kSecondServiceId);
}

/// A list the buffer cannot hold is not read.
// uses-cert: stamp GOLD 3BEC-F56C-9EAF-C3A1
TEST(DabTunerList, ListLargerThanTheBufferIsBadReply)
{
    expectBadSize(radio_test::kHugeListHead);
}

/// Neither is a SIZE that cannot hold the list header.
// uses-cert: stamp GOLD 41AD-C602-9F1D-C909
TEST(DabTunerList, ListSmallerThanItsHeaderIsBadReply)
{
    expectBadSize(radio_test::kTinyListHead);
}

/// A failed load drops the list of before.
// uses-cert: stamp GOLD 17FB-3722-3CD5-8853
TEST(DabTunerList, FailedLoadDropsTheOldList)
{
    DabRig rig;
    scriptList(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.loadServiceList().has_value());
    rig.chip.spi.breakBus();
    ASSERT_FALSE(rig.tuner.loadServiceList().has_value());
    EXPECT_FALSE(rig.tuner.serviceList().has_value());
}

/// The services belong to the ensemble: a new tune drops them.
// uses-cert: stamp GOLD DABF-4014-0DC1-4093
TEST(DabTunerList, TuneDropsTheList)
{
    DabRig rig;
    scriptList(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.loadServiceList().has_value());
    rig.chip.spi.breakBus();
    ASSERT_FALSE(
        rig.tuner.tune(*radio::DabChannel::fromIndex(0)).has_value());
    EXPECT_FALSE(rig.tuner.serviceList().has_value());
}

/// The chip tells of a list once: a read that fails is owed and made at
/// the next refresh, though the chip tells of nothing new.
// uses-cert: stamp GOLD A29C-2D4B-4C6D-2F15
TEST(DabTunerList, AToldListThatFailsIsReadAtTheNextRefresh)
{
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kEventServiceList);
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kTinyListHead);
    ASSERT_FALSE(rig.tuner.refreshServiceList().has_value());
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kEventNone);
    scriptList(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.refreshServiceList().has_value());
    const auto list = rig.tuner.serviceList();
    ASSERT_TRUE(list.has_value());
    EXPECT_EQ(list->services().size(), 2);
}

/// Once read, the list is not read again until the chip tells of another.
// uses-cert: stamp GOLD 4A15-971D-A58B-9771
TEST(DabTunerList, AListReadIsNotReadAgainWithoutNews)
{
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kEventServiceList);
    scriptList(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.refreshServiceList().has_value());
    const std::size_t written = rig.chip.writes().size();
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kEventNone);
    ASSERT_TRUE(rig.tuner.refreshServiceList().has_value());
    EXPECT_EQ(rig.chip.writes().size(), written + 1);
}

/// A new tune forgets a list owed by the ensemble of before.
// uses-cert: stamp GOLD EAD7-0FAD-C7B4-5070
TEST(DabTunerList, ATuneForgetsTheOwedList)
{
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kEventServiceList);
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kTinyListHead);
    ASSERT_FALSE(rig.tuner.refreshServiceList().has_value());
    rig.chip.spi.addReply(radio_test::kStcPending, 2);
    ASSERT_TRUE(
        rig.tuner.beginTune(*radio::DabChannel::fromIndex(0)).has_value());
    const std::size_t written = rig.chip.writes().size();
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kEventNone);
    ASSERT_TRUE(rig.tuner.refreshServiceList().has_value());
    EXPECT_EQ(rig.chip.writes().size(), written + 1);
}

/// A chip that has not booted DAB is not touched.
// uses-cert: stamp GOLD 8024-E0F8-61B2-E27E
TEST(DabTunerList, WrongStateUsesNoBus)
{
    DabRig off{radio::BootState{}};
    DabRig fm{radio::BootState::booted(radio::Band::Fm)};
    const auto notBooted = off.tuner.loadServiceList();
    const auto wrongBand = fm.tuner.loadServiceList();
    ASSERT_FALSE(notBooted.has_value());
    ASSERT_FALSE(wrongBand.has_value());
    EXPECT_EQ(notBooted.error(), radio::RadioError::NotBooted);
    EXPECT_EQ(wrongBand.error(), radio::RadioError::WrongBand);
    EXPECT_TRUE(off.chip.spi.transfers().empty());
    EXPECT_TRUE(fm.chip.spi.transfers().empty());
}

/// START and STOP name the service and the component.
// uses-cert: stamp GOLD A12B-EFF7-2423-F962
TEST(DabTunerService, StartAndStopSendTheCommands)
{
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    const radio::DabServiceRef service{radio_test::kServiceId,
                                       radio_test::kComponentId};
    ASSERT_TRUE(
        rig.tuner.sendService(radio::startDigitalService(service)));
    ASSERT_TRUE(
        rig.tuner.sendService(radio::stopDigitalService(service)));
    const std::vector<radio_test::Bytes> expected = {
        radio_test::bytesOf(radio_test::kStartBytes),
        radio_test::bytesOf(radio_test::kStopBytes)};
    EXPECT_EQ(rig.chip.writes(), expected);
}

/// The chip can refuse a service.
// uses-cert: stamp GOLD 6272-BF56-C7FB-5B6F
TEST(DabTunerService, RefusedStartIsCommandRejected)
{
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kRefused);
    const auto result = rig.tuner.sendService(radio::startDigitalService({}));
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::CommandRejected);
}

/// Neither command reaches a chip that does not run DAB.
// uses-cert: stamp GOLD 4C3E-EE8C-9574-674D
TEST(DabTunerService, WrongStateUsesNoBus)
{
    DabRig off{radio::BootState{}};
    DabRig fm{radio::BootState::booted(radio::Band::Fm)};
    const auto notBooted =
        off.tuner.sendService(radio::startDigitalService({}));
    const auto wrongBand =
        fm.tuner.sendService(radio::stopDigitalService({}));
    ASSERT_FALSE(notBooted.has_value());
    ASSERT_FALSE(wrongBand.has_value());
    EXPECT_EQ(notBooted.error(), radio::RadioError::NotBooted);
    EXPECT_EQ(wrongBand.error(), radio::RadioError::WrongBand);
    EXPECT_TRUE(off.chip.spi.transfers().empty());
    EXPECT_TRUE(fm.chip.spi.transfers().empty());
}
