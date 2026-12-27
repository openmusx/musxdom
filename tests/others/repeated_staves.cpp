/*
 * Copyright (C) 2026, Robert Patterson
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#include "gtest/gtest.h"
#include "musx/musx.h"
#include "test_utils.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

using namespace musx::dom;

namespace {

constexpr Cmper kPianoBraceBracketId = Cmper(details::Bracket::BracketStyle::PianoBrace);
constexpr Cmper kDeskBracketId = Cmper(details::Bracket::BracketStyle::DeskBracket);

struct RepeatedStavesGroup
{
    StaffCmper startStaffId{};
    StaffCmper endStaffId{};
    Cmper bracketId = kDeskBracketId;
};

/// Describes a document whose staves are 1 through 5. Staves 4 and 5 share an instrument, and the others each have their own.
struct RepeatedStavesSource
{
    std::vector<StaffCmper> scrollView;
    std::vector<RepeatedStavesGroup> groups;
    std::vector<StaffCmper> systemStaves;   ///< Staves of system 1.
    bool multistaffInstrument{};            ///< Whether staves 4 and 5 are a multistaff instrument, with group 1 as its staff group.
    std::vector<StaffCmper> partScrollView{}; ///< Scroll View of linked part 1. If empty, there is no linked part.
};

DocumentPtr createRepeatedStavesDocument(const RepeatedStavesSource& source)
{
    std::string xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?><finale><others>";
    const auto addStaffList = [&](Cmper listId, const std::vector<StaffCmper>& staves, const std::string& attributes = {}) {
        for (size_t slot = 0; slot < staves.size(); slot++) {
            xml += "<instUsed cmper=\"" + std::to_string(listId) + "\" inci=\"" + std::to_string(slot) + "\"" + attributes + "><inst>"
                + std::to_string(staves[slot]) + "</inst><distFromTop>-" + std::to_string(slot * 100) + "</distFromTop></instUsed>";
        }
    };
    addStaffList(0, source.scrollView);
    addStaffList(1, source.systemStaves);
    addStaffList(0, source.partScrollView, " part=\"1\" shared=\"false\"");
    if (!source.partScrollView.empty()) {
        xml += "<partDef cmper=\"1\"><partOrder>1</partOrder></partDef>";
    }
    xml += "<measSpec cmper=\"1\"><width>600</width><beats>4</beats><divbeat>1024</divbeat></measSpec>";
    if (source.multistaffInstrument) {
        xml += "<multiStaffInstGroup cmper=\"1\"><staffNum1>4</staffNum1><staffNum2>5</staffNum2></multiStaffInstGroup>"
               "<multiStaffGroupID cmper=\"1\"><staffGroupID>1</staffGroupID></multiStaffGroupID>";
    }
    xml += "<partDef cmper=\"0\"><partOrder>0</partOrder></partDef><partGlobals cmper=\"65534\"/>";
    for (StaffCmper staffId = 1; staffId <= 5; staffId++) {
        const bool isKeyboard = staffId >= 4;
        xml += "<staffSpec cmper=\"" + std::to_string(staffId) + "\"><staffLines>5</staffLines><lineSpace>24</lineSpace><instUuid>uuid-"
            + (isKeyboard ? std::string("keyboard") : std::to_string(staffId)) + "</instUuid><useAutoNum/></staffSpec>";
    }
    // One quarter note on staff 1, so that visits to it can be counted.
    xml += "<frameSpec cmper=\"1\"><startEntry>1</startEntry><endEntry>1</endEntry></frameSpec></others><details>"
           "<gfhold cmper1=\"1\" cmper2=\"1\"><clefID>0</clefID><frame1>1</frame1></gfhold>";
    for (size_t index = 0; index < source.groups.size(); index++) {
        const auto& group = source.groups[index];
        xml += "<staffGroup cmper1=\"0\" cmper2=\"" + std::to_string(index + 1) + "\"><startInst>" + std::to_string(group.startStaffId)
            + "</startInst><endInst>" + std::to_string(group.endStaffId) + "</endInst><startMeas>1</startMeas><endMeas>32767</endMeas><bracket><id>"
            + std::to_string(group.bracketId) + "</id></bracket></staffGroup>";
    }
    xml += "</details><entries><entry entnum=\"1\" prev=\"0\" next=\"0\"><dura>1024</dura><numNotes>1</numNotes><isValid/><isNote/>"
           "<note id=\"1\"><harmLev>0</harmLev><harmAlt>0</harmAlt></note></entry></entries></finale>";
    return musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);
}

std::vector<StaffCmper> repeatedStavesIds(const MusxInstanceList<others::StaffUsed>& staves)
{
    std::vector<StaffCmper> result;
    for (const auto& staffUsed : staves) {
        result.push_back(staffUsed->staffId);
    }
    return result;
}

using RepeatedStavesSlots = std::vector<std::pair<size_t, size_t>>;

/// Returns the slots of the groups present in @p listId, in the order they are returned.
RepeatedStavesSlots repeatedStavesGroupSlots(const DocumentPtr& doc, Cmper listId)
{
    RepeatedStavesSlots result;
    const auto staves = doc->getOthers()->getArray<others::StaffUsed>(SCORE_PARTID, listId);
    for (const auto& group : details::StaffGroupInfo::getGroupsAtMeasure(1, SCORE_PARTID, staves)) {
        result.emplace_back(group.startSlot.value(), group.endSlot.value());
    }
    return result;
}

using StaffIds = std::vector<StaffCmper>;

} // namespace

TEST(RepeatedStavesTest, SingleStaffHasOneInstrument)
{
    for (const auto& scrollView : {StaffIds{1, 2, 3, 1}, StaffIds{1, 1, 2, 3}, StaffIds{2, 1, 3, 1}, StaffIds{1, 2, 1, 3, 1}}) {
        const auto doc = createRepeatedStavesDocument({scrollView, {}, {}, false, {}});
        ASSERT_TRUE(doc);
        EXPECT_EQ(doc->getScrollViewStaves(SCORE_PARTID).size(), scrollView.size()) << "every appearance is still listed";
        EXPECT_EQ(doc->calcUniqueScrollViewStaves(SCORE_PARTID).size(), 3u);
        const auto& instruments = doc->getInstruments();
        ASSERT_EQ(instruments.size(), 3u);
        const auto* instrument = instruments.getInstrumentForStaff(1);
        ASSERT_TRUE(instrument);
        EXPECT_EQ(instrument->getSequentialStaves(), StaffIds({1}));
    }
}

TEST(RepeatedStavesTest, UniqueStavesKeepTheFirstAppearance)
{
    const auto doc = createRepeatedStavesDocument({{3, 1, 2, 3}, {{2, 3}}, {}, false, {}});
    ASSERT_TRUE(doc);
    EXPECT_EQ(repeatedStavesIds(doc->calcUniqueScrollViewStaves(SCORE_PARTID)), StaffIds({3, 1, 2}));
}

TEST(RepeatedStavesTest, UniqueStavesKeepListWithoutRepeats)
{
    const auto doc = createRepeatedStavesDocument({{3, 1, 2}, {}, {}, false, {}});
    ASSERT_TRUE(doc);
    EXPECT_EQ(repeatedStavesIds(doc->calcUniqueScrollViewStaves(SCORE_PARTID)), StaffIds({3, 1, 2}));
}

TEST(RepeatedStavesTest, UniqueStavesOfASystem)
{
    const auto doc = createRepeatedStavesDocument({{1, 2, 3}, {}, {2, 3, 2, 1, 3}, false, {}});
    ASSERT_TRUE(doc);
    const auto systemStaves = doc->getOthers()->getArray<others::StaffUsed>(SCORE_PARTID, 1);
    const auto uniqueStaves = systemStaves.calcUniqueStaves();
    EXPECT_EQ(repeatedStavesIds(uniqueStaves), StaffIds({2, 3, 1}));
    EXPECT_EQ(uniqueStaves.getRequestedPartId(), SCORE_PARTID);
    EXPECT_EQ(uniqueStaves.getDocument(), doc);
    ASSERT_EQ(uniqueStaves.size(), 3u);
    EXPECT_EQ(uniqueStaves[0], systemStaves[0]) << "the first appearance is kept";
    EXPECT_EQ(uniqueStaves[2], systemStaves[3]);
    EXPECT_EQ(systemStaves.size(), 5u) << "the original list is unchanged";
    EXPECT_TRUE(doc->getOthers()->getArray<others::StaffUsed>(SCORE_PARTID, 99).calcUniqueStaves().empty());
}

TEST(RepeatedStavesTest, MultistaffInstrumentKeepsItsStaffOrder)
{
    for (const auto& scrollView : {StaffIds{4, 5, 1, 2, 4}, StaffIds{4, 5, 1, 2, 5}}) {
        const auto doc = createRepeatedStavesDocument({scrollView, {{4, 5, kPianoBraceBracketId}}, {}, true, {}});
        ASSERT_TRUE(doc);
        ASSERT_EQ(doc->getInstruments().size(), 3u);
        const auto it = doc->getInstruments().find(4);
        ASSERT_NE(it, doc->getInstruments().end());
        const auto& staves = it->second.staves;
        ASSERT_EQ(staves.size(), 2u);
        EXPECT_EQ(staves.at(4), 0u);
        EXPECT_EQ(staves.at(5), 1u);
    }
}

TEST(RepeatedStavesTest, MultistaffInstrumentNumbersSeparatedStavesInListOrder)
{
    const std::vector<std::pair<StaffIds, StaffIds>> cases = {{{5, 1, 2, 4, 5}, {5, 4}}, {{4, 1, 2, 4, 5}, {4, 5}}};
    for (const auto& [scrollView, expectedStaves] : cases) {
        const auto doc = createRepeatedStavesDocument({scrollView, {{4, 5, kPianoBraceBracketId}}, {}, true, {}});
        ASSERT_TRUE(doc);
        ASSERT_EQ(doc->getInstruments().size(), 3u);
        const auto* instrument = doc->getInstruments().getInstrumentForStaff(4);
        ASSERT_TRUE(instrument);
        EXPECT_EQ(instrument->getSequentialStaves(), expectedStaves);
        EXPECT_EQ(instrument->staves.at(expectedStaves[0]), 0u);
        EXPECT_EQ(instrument->staves.at(expectedStaves[1]), 1u);
    }
}

TEST(RepeatedStavesTest, PianoBraceAcceptsARepeatedStaff)
{
    for (const auto& scrollView : {StaffIds{4, 5, 1, 2, 4}, StaffIds{4, 5, 1, 2, 5}, StaffIds{4, 4, 5}}) {
        const auto doc = createRepeatedStavesDocument({scrollView, {{4, 5, kPianoBraceBracketId}}, {}});
        ASSERT_TRUE(doc);
        const auto* instrument = doc->getInstruments().getInstrumentForStaff(4);
        ASSERT_TRUE(instrument);
        EXPECT_EQ(instrument->getSequentialStaves(), StaffIds({4, 5}));
    }
}

TEST(RepeatedStavesTest, GroupRunsFromFirstStartStaffToNextEndStaff)
{
    const auto doc = createRepeatedStavesDocument({{3, 1, 2, 3, 4}, {{3, 4}, {2, 3}, {3, 3}}, {}});
    ASSERT_TRUE(doc);
    EXPECT_EQ(repeatedStavesGroupSlots(doc, 0), RepeatedStavesSlots({{0, 4}, {0, 0}, {2, 3}}));
}

TEST(RepeatedStavesTest, UniqueStavesOmitAGroupWhoseEndStaffComesFirst)
{
    const auto doc = createRepeatedStavesDocument({{3, 1, 2, 3}, {{2, 3}, {1, 2}}, {}});
    ASSERT_TRUE(doc);
    const auto groups = details::StaffGroupInfo::getGroupsAtMeasure(1, SCORE_PARTID, doc->calcUniqueScrollViewStaves(SCORE_PARTID));
    ASSERT_EQ(groups.size(), 1u);
    EXPECT_EQ(groups[0].startSlot, 1u);
    EXPECT_EQ(groups[0].endSlot, 2u);
}

TEST(RepeatedStavesTest, GroupIsPlacedOnTheStavesASystemShows)
{
    const auto calcSlots = [](const StaffIds& scrollView, const StaffIds& systemStaves) {
        const auto doc = createRepeatedStavesDocument({scrollView, {{1, 3}}, systemStaves});
        EXPECT_TRUE(doc);
        return doc ? repeatedStavesGroupSlots(doc, 1) : RepeatedStavesSlots{};
    };
    // The last scroll view repeats a staff that is not in the group.
    for (const auto& scrollView : {StaffIds{5, 1, 2, 3, 4}, StaffIds{5, 1, 2, 3, 4, 5}}) {
        EXPECT_EQ(calcSlots(scrollView, {5, 2, 3, 4}), RepeatedStavesSlots({{1, 2}})) << "start staff hidden";
        EXPECT_EQ(calcSlots(scrollView, {5, 1, 2, 4}), RepeatedStavesSlots({{1, 2}})) << "end staff hidden";
        EXPECT_EQ(calcSlots(scrollView, {5, 2, 4}), RepeatedStavesSlots({{1, 1}})) << "both hidden";
        EXPECT_EQ(calcSlots(scrollView, {5, 4}), RepeatedStavesSlots{}) << "whole group hidden";
    }
}

TEST(RepeatedStavesTest, GroupNeverEndsBeforeItStarts)
{
    // The group's last staff is above its first staff in Scroll View.
    auto doc = createRepeatedStavesDocument({{1, 2, 3}, {{3, 1}, {1, 2}}, {1, 2, 3}});
    ASSERT_TRUE(doc);
    EXPECT_EQ(repeatedStavesGroupSlots(doc, 0), RepeatedStavesSlots({{0, 1}}));
    EXPECT_EQ(repeatedStavesGroupSlots(doc, 1), RepeatedStavesSlots({{0, 1}}));

    // Only the system has the group's staves in the opposite order.
    doc = createRepeatedStavesDocument({{1, 2, 3}, {{1, 2}}, {2, 1, 3}});
    ASSERT_TRUE(doc);
    EXPECT_EQ(repeatedStavesGroupSlots(doc, 1), RepeatedStavesSlots({{0, 1}}));
}

TEST(RepeatedStavesTest, AutoNumberingCountsAStaffOnce)
{
    auto doc = createRepeatedStavesDocument({{1, 2, 1}, {}, {}, false, {}});
    ASSERT_TRUE(doc);
    auto staff = doc->getOthers()->get<others::Staff>(SCORE_PARTID, 1);
    ASSERT_TRUE(staff);
    EXPECT_FALSE(staff->autoNumberValue) << "the only staff of its instrument has no number";

    doc = createRepeatedStavesDocument({{4, 5, 4}, {}, {}, false, {}});
    ASSERT_TRUE(doc);
    EXPECT_EQ(doc->getOthers()->get<others::Staff>(SCORE_PARTID, 4)->autoNumberValue, 1);
    EXPECT_EQ(doc->getOthers()->get<others::Staff>(SCORE_PARTID, 5)->autoNumberValue, 2);
}

TEST(RepeatedStavesTest, EntriesAreIteratedOnce)
{
    const auto doc = createRepeatedStavesDocument({{1, 2, 1}, {}, {}, false, {}});
    ASSERT_TRUE(doc);
    int visits = 0;
    EXPECT_TRUE(doc->iterateEntries(SCORE_PARTID, [&](const EntryInfoPtr&) {
        visits++;
        return true;
    }));
    EXPECT_EQ(visits, 1);
}

TEST(RepeatedStavesTest, FindStaffRange)
{
    const auto doc = createRepeatedStavesDocument({{3, 1, 2, 3}, {}, {3, 1, 2, 3}});
    ASSERT_TRUE(doc);
    const auto staves = doc->getScrollViewStaves(SCORE_PARTID);
    EXPECT_EQ(staves.findStaffRange(2, 3), std::make_pair(size_t(2), size_t(3)));
    EXPECT_EQ(staves.findStaffRange(3, 1), std::make_pair(size_t(0), size_t(1)));
    EXPECT_EQ(staves.findStaffRange(3, 3), std::make_pair(size_t(0), size_t(0)));
    EXPECT_FALSE(staves.findStaffRange(2, 1));
    EXPECT_FALSE(staves.findStaffRange(1, 5));
}

TEST(RepeatedStavesTest, LinkedPart)
{
    const auto doc = createRepeatedStavesDocument({{1, 2, 3}, {}, {}, false, {2, 3, 2}});
    ASSERT_TRUE(doc);
    EXPECT_EQ(repeatedStavesIds(doc->calcUniqueScrollViewStaves(1)), StaffIds({2, 3}));
    EXPECT_EQ(doc->createInstrumentMap(1).size(), 2u);
    const auto parts = others::PartDefinition::findByStaves(doc, {2, 3});
    ASSERT_EQ(parts.size(), 1u);
    EXPECT_EQ(parts.front()->getCmper(), 1);
}
