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

#include <vector>

using namespace musx::dom;

// tablature.musx was made in Finale. Every expected string and fret below is what Finale displays.
// Staves 1-3 are 6-string guitar tablature with Finale choosing every string: staff 1 has no capo,
// staff 2 has a capo at fret 2, and staff 3 has a default lowest fret of 5. Staff 4 is a dulcimer with
// diatonic frets whose strings were all set to string 1. Staff 5 is a guitar instrument with an octave
// clef. Staff 6 is standard notation in measures 1-2, and a staff style makes it guitar tablature in
// measures 3-4.

namespace {

struct Expected
{
    int stringNumber{};
    int fret{};
};

DocumentPtr loadTablatureDocument()
{
    std::vector<char> xml;
    musxtest::readFile(musxtest::getInputPath() / "tablature.enigmaxml", xml);
    return musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);
}

std::vector<EntryInfoPtr> getEntries(const DocumentPtr& doc, StaffCmper staffId, MeasCmper measureId)
{
    std::vector<EntryInfoPtr> result;
    const details::GFrameHoldContext gfhold(doc, SCORE_PARTID, staffId, measureId);
    EXPECT_TRUE(gfhold) << "staff " << staffId << " measure " << measureId;
    if (gfhold) {
        gfhold.iterateEntries([&](const EntryInfoPtr& entryInfo) {
            result.push_back(entryInfo);
            return true;
        });
    }
    return result;
}

void checkPositions(const EntryInfoPtr& entryInfo, const std::vector<Expected>& expected)
{
    const auto positions = musx::util::Tablature::calcPositions(entryInfo);
    const auto entry = entryInfo->getEntry();
    ASSERT_EQ(positions.size(), expected.size()) << "entry " << entry->getEntryNumber();
    for (size_t index = 0; index < expected.size(); index++) {
        EXPECT_EQ(positions[index].noteId, entry->notes[index]->getNoteId()) << "entry " << entry->getEntryNumber() << " note " << index;
        EXPECT_EQ(positions[index].stringNumber, expected[index].stringNumber) << "entry " << entry->getEntryNumber() << " note " << index;
        EXPECT_EQ(positions[index].fret, expected[index].fret) << "entry " << entry->getEntryNumber() << " note " << index;
    }
}

void checkMeasure(const DocumentPtr& doc, StaffCmper staffId, MeasCmper measureId, const std::vector<std::vector<Expected>>& expected)
{
    const auto entries = getEntries(doc, staffId, measureId);
    ASSERT_EQ(entries.size(), expected.size()) << "staff " << staffId << " measure " << measureId;
    for (size_t index = 0; index < expected.size(); index++) {
        checkPositions(entries[index], expected[index]);
    }
}

// Staff 1 in all four measures. Staves 5 and 6 (measures 3-4) display the same.
const std::vector<std::vector<Expected>> guitarMeasure1 = { { { 6, 0 } }, { { 5, 0 } }, { { 4, 2 } }, { { 2, 0 } } };
const std::vector<std::vector<Expected>> guitarMeasure2 = {
    { { 5, 3 }, { 4, 2 }, { 3, 0 }, { 2, 1 }, { 1, 0 } },
    { { 6, 3 }, { 6, 7 }, { 5, 5 }, { 4, 5 }, { 3, 4 }, { 2, 3 }, { 1, 3 } },
};
const std::vector<std::vector<Expected>> guitarMeasure3 = {
    { { 4, 7 }, { 3, 6 }, { 2, 5 }, { 1, 5 } },
    { { 5, 2 }, { 4, 4 }, { 3, 4 }, { 2, 3 }, { 1, 2 } },
};
const std::vector<std::vector<Expected>> guitarMeasure4 = {
    { { 6, 0 }, { 6, 5 }, { 5, 5 }, { 4, 5 }, { 3, 4 }, { 2, 5 }, { 1, 3 } },
    { { 6, -2 } },
    { { 1, 25 } },
};

} // namespace

TEST(TablaturePositions, GuitarStringsChosenByFinale)
{
    auto doc = loadTablatureDocument();
    ASSERT_TRUE(doc);

    checkMeasure(doc, 1, 1, guitarMeasure1);
    checkMeasure(doc, 1, 2, guitarMeasure2);
    checkMeasure(doc, 1, 3, guitarMeasure3);
    checkMeasure(doc, 1, 4, guitarMeasure4);

    // Finale places a chord's notes from the top, so the bottom notes of the G chord end up sharing string 6.
    const auto gChord = musx::util::Tablature::calcPositions(getEntries(doc, 1, 2).at(1));
    ASSERT_EQ(gChord.size(), 7u);
    EXPECT_TRUE(gChord[0].sharesString);
    EXPECT_TRUE(gChord[1].sharesString);
    EXPECT_FALSE(gChord[2].sharesString);
    for (const auto& position : gChord) {
        EXPECT_FALSE(position.stringOverridden);
        EXPECT_TRUE(position.fretExact);
        EXPECT_TRUE(position.isPlayable);
    }

    // D2 is below the lowest string and F6 is above the last fret.
    const auto measure4 = getEntries(doc, 1, 4);
    ASSERT_EQ(measure4.size(), 3u);
    EXPECT_FALSE(musx::util::Tablature::calcPositions(measure4[1]).at(0).isPlayable);
    EXPECT_FALSE(musx::util::Tablature::calcPositions(measure4[2]).at(0).isPlayable);
}

TEST(TablaturePositions, Capo)
{
    auto doc = loadTablatureDocument();
    ASSERT_TRUE(doc);

    // Frets count from the capo, so the open low E string is below it.
    checkMeasure(doc, 2, 1, { { { 6, -2 } }, { { 6, 3 } }, { { 4, 0 } }, { { 3, 2 } } });
    checkMeasure(doc, 2, 2, {
        { { 6, 6 }, { 5, 5 }, { 4, 3 }, { 3, 3 }, { 2, 3 } },
        { { 6, 1 }, { 6, 5 }, { 5, 3 }, { 4, 3 }, { 3, 2 }, { 2, 1 }, { 1, 1 } },
    });
    const auto measure1 = getEntries(doc, 2, 1);
    ASSERT_FALSE(measure1.empty());
    EXPECT_FALSE(musx::util::Tablature::calcPositions(measure1[0]).at(0).isPlayable);

    const auto chord = musx::util::Tablature::calcPositions(getEntries(doc, 2, 4).at(0));
    ASSERT_FALSE(chord.empty());
    EXPECT_EQ(chord[0].stringNumber, 6);
    EXPECT_EQ(chord[0].fret, -2);
    EXPECT_FALSE(chord[0].isPlayable);
}

TEST(TablaturePositions, LowestFret)
{
    auto doc = loadTablatureDocument();
    ASSERT_TRUE(doc);

    // Open strings are still used for notes no other string can play at fret 5 or higher.
    checkMeasure(doc, 3, 1, { { { 6, 0 } }, { { 6, 5 } }, { { 5, 7 } }, { { 4, 9 } } });
    checkMeasure(doc, 3, 2, {
        { { 6, 8 }, { 5, 7 }, { 4, 5 }, { 3, 5 }, { 2, 5 } },
        { { 6, 3 }, { 6, 7 }, { 6, 10 }, { 5, 10 }, { 4, 9 }, { 3, 7 }, { 2, 8 } },
    });
}

TEST(TablaturePositions, DiatonicFretsWithStringsSetByHand)
{
    auto doc = loadTablatureDocument();
    ASSERT_TRUE(doc);

    checkMeasure(doc, 4, 1, { { { 1, 0 } }, { { 1, 4 } }, { { 1, 7 } }, { { 1, 9 } } });

    // Eb4, C4, and the F3 of the chord fall between frets, so each gets the fret below it.
    const auto measure2 = getEntries(doc, 4, 2);
    ASSERT_EQ(measure2.size(), 4u);
    checkPositions(measure2[0], { { 1, 7 } });
    checkPositions(measure2[1], { { 1, 5 } });
    EXPECT_TRUE(musx::util::Tablature::calcPositions(measure2[2]).empty()) << "rest";
    checkPositions(measure2[3], { { 1, 0 }, { 1, 1 }, { 1, 4 } });

    const auto eFlat = musx::util::Tablature::calcPositions(measure2[0]).at(0);
    EXPECT_TRUE(eFlat.stringOverridden);
    EXPECT_FALSE(eFlat.fretExact);
    EXPECT_FALSE(eFlat.isPlayable);

    const auto chord = musx::util::Tablature::calcPositions(measure2[3]);
    ASSERT_EQ(chord.size(), 3u);
    EXPECT_TRUE(chord[0].fretExact);
    EXPECT_FALSE(chord[1].fretExact);
    EXPECT_TRUE(chord[2].fretExact);
    for (const auto& position : chord) {
        EXPECT_TRUE(position.stringOverridden);
        EXPECT_TRUE(position.sharesString);
    }
}

TEST(TablaturePositions, GuitarWithOctaveClef)
{
    auto doc = loadTablatureDocument();
    ASSERT_TRUE(doc);

    checkMeasure(doc, 5, 1, guitarMeasure1);
    checkMeasure(doc, 5, 2, guitarMeasure2);
}

TEST(TablaturePositions, StaffStyleChangesToTablature)
{
    auto doc = loadTablatureDocument();
    ASSERT_TRUE(doc);

    for (MeasCmper measureId : { MeasCmper(1), MeasCmper(2) }) {
        for (const auto& entryInfo : getEntries(doc, 6, measureId)) {
            EXPECT_TRUE(musx::util::Tablature::calcPositions(entryInfo).empty()) << "measure " << measureId;
        }
    }
    checkMeasure(doc, 6, 3, guitarMeasure3);
    checkMeasure(doc, 6, 4, guitarMeasure4);
}

TEST(TablaturePositions, NotePosition)
{
    auto doc = loadTablatureDocument();
    ASSERT_TRUE(doc);

    const auto cChord = getEntries(doc, 1, 2).at(0);
    const auto position = musx::util::Tablature::calcPosition(NoteInfoPtr(cChord, 3));
    ASSERT_TRUE(position.has_value());
    EXPECT_EQ(position->noteId, cChord->getEntry()->notes[3]->getNoteId());
    EXPECT_EQ(position->stringNumber, 2);
    EXPECT_EQ(position->fret, 1);

    const auto standardEntry = getEntries(doc, 6, 1).at(0);
    EXPECT_FALSE(musx::util::Tablature::calcPosition(NoteInfoPtr(standardEntry, 0)).has_value());
}
