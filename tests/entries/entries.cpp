/*
 * Copyright (C) 2025, Robert Patterson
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
#include <array>

using namespace musx::dom;

TEST(EntryTest, EntryFrameSkipsUnusableEntries)
{
    constexpr EntryNumber kBothEntryNumber = 5;
    constexpr EntryNumber kInvalidEntryNumber = 6;
    constexpr EntryNumber kZeroDurationEntryNumber = 7;
    constexpr size_t kExpectedWarningCount = 7;
    std::vector<char> xml;
    musxtest::readFile(musxtest::getInputPath() / "enharmonic_unlinked.enigmaxml", xml);
    auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);
    ASSERT_TRUE(doc);

    auto both = std::const_pointer_cast<Entry>(doc->getEntries()->get(kBothEntryNumber));
    auto invalid = std::const_pointer_cast<Entry>(doc->getEntries()->get(kInvalidEntryNumber));
    auto zeroDuration = std::const_pointer_cast<Entry>(doc->getEntries()->get(kZeroDurationEntryNumber));
    ASSERT_TRUE(both && invalid && zeroDuration);
    const auto originalDuration = zeroDuration->duration;
    both->duration = 0;
    both->isValid = false;
    invalid->isValid = false;
    zeroDuration->duration = 0;

    auto previousLogger = musx::util::Logger::getCallback();
    struct LoggerRestorer {
        musx::util::Logger::LogCallback callback;
        ~LoggerRestorer() { musx::util::Logger::setCallback(std::move(callback)); }
    } loggerRestorer{previousLogger};
    std::vector<std::pair<musx::util::Logger::LogLevel, std::string>> diagnostics;
    musx::util::Logger::setCallback([&](musx::util::Logger::LogLevel level, const std::string& message) {
        diagnostics.emplace_back(level, message);
    });

    const details::GFrameHoldContext hold(doc, SCORE_PARTID, 1, 1);
    ASSERT_TRUE(hold);
    EXPECT_FALSE(hold.createEntryFrame(0));
    zeroDuration->duration = originalDuration;
    auto mixedFrame = hold.createEntryFrame(0);
    ASSERT_TRUE(mixedFrame);
    ASSERT_EQ(mixedFrame->getEntries().size(), 1);
    EXPECT_EQ(mixedFrame->getEntries().front()->getEntry()->getEntryNumber(), kZeroDurationEntryNumber);
    EXPECT_EQ(doc->getEntries()->get(kBothEntryNumber)->duration, 0);
    EXPECT_FALSE(doc->getEntries()->get(kInvalidEntryNumber)->isValid);
    EXPECT_EQ(diagnostics.size(), kExpectedWarningCount);
    EXPECT_TRUE(std::all_of(diagnostics.begin(), diagnostics.end(), [](const auto& diagnostic) {
        return diagnostic.first == musx::util::Logger::LogLevel::Warning;
    }));
    EXPECT_TRUE(std::any_of(diagnostics.begin(), diagnostics.end(), [&](const auto& diagnostic) {
        return diagnostic.second.find("entry " + std::to_string(kBothEntryNumber) + " with zero symbolic duration") != std::string::npos;
    }));
    EXPECT_TRUE(std::any_of(diagnostics.begin(), diagnostics.end(), [&](const auto& diagnostic) {
        return diagnostic.second.find("invalid entry " + std::to_string(kBothEntryNumber)) != std::string::npos;
    }));
}

TEST(EntryTest, PopulateFields)
{
    constexpr static musxtest::string_view xml = R"xml(
<?xml version="1.0" encoding="UTF-8"?>
<finale>
  <entries>
    <entry entnum="1001" prev="1000" next="1002">
      <dura>896</dura>
      <numNotes>2</numNotes>
      <isValid/>
      <isNote/>
      <splitStem/>
      <crossStaff/>
      <smartShapeDetail/>
      <graceNote/>
      <floatRest/>
      <noLeger/>
      <sorted/>
      <note id="1">
        <harmLev>-4</harmLev>
        <harmAlt>0</harmAlt>
        <isValid/>
        <upStemSecond/>
        <upSplitStem/>
      </note>
      <note id="2">
        <harmLev>-2</harmLev>
        <harmAlt>1</harmAlt>
        <isValid/>
        <crossStaff/>
        <tieStart/>
        <tieEnd/>
        <showAcci/>
        <parenAcci/>
        <freezeAcci/>
      </note>
    </entry>
    <entry entnum="1002" prev="1001" next="1003">
      <dura>256</dura>
      <numNotes>0</numNotes>
      <isValid/>
      <doubleStem/>
      <slashGrace/>
      <floatRest/>
      <ignore/>
      <sorted/>
    </entry>
  </entries>
</finale>
    )xml";

    auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);
    ASSERT_TRUE(doc);

    auto entries = doc->getEntries();
    ASSERT_TRUE(entries);

    // Test Entry 1001
    {
        auto entry = entries->get(1001);
        ASSERT_TRUE(entry);

        EXPECT_EQ(entry->getEntryNumber(), 1001);
        EXPECT_EQ(entry->duration, 896);
        EXPECT_EQ(entry->numNotes, 2);
        EXPECT_TRUE(entry->isValid);
        EXPECT_TRUE(entry->isNote);
        EXPECT_TRUE(entry->crossStaff);
        EXPECT_TRUE(entry->smartShapeDetail);
        EXPECT_TRUE(entry->graceNote);
        EXPECT_TRUE(entry->floatRest);
        EXPECT_FALSE(entry->isHidden);
        EXPECT_TRUE(entry->noLeger);
        EXPECT_FALSE(entry->slashGrace);
        EXPECT_TRUE(entry->sorted);

        ASSERT_EQ(entry->notes.size(), 2);

        auto note = entry->notes[0];
        ASSERT_TRUE(note);

        EXPECT_TRUE(note->upStemSecond);
        EXPECT_TRUE(note->upSplitStem);
        EXPECT_FALSE(note->showAcci);
        EXPECT_FALSE(note->parenAcci);
        EXPECT_FALSE(note->freezeAcci);

        note = entry->notes[1];
        ASSERT_TRUE(note);

        EXPECT_EQ(note->getNoteId(), 2);
        EXPECT_EQ(note->harmLev, -2);
        EXPECT_EQ(note->harmAlt, 1);
        EXPECT_TRUE(note->isValid);
        EXPECT_FALSE(entry->doubleStem);
        EXPECT_TRUE(entry->splitStem);
        EXPECT_TRUE(note->crossStaff);
        EXPECT_TRUE(note->tieStart);
        EXPECT_TRUE(note->tieEnd);
        EXPECT_FALSE(note->upSplitStem);
        EXPECT_FALSE(note->upSplitStem);
        EXPECT_TRUE(note->showAcci);
        EXPECT_TRUE(note->parenAcci);
        EXPECT_TRUE(note->freezeAcci);

        auto [noteType, numDots] = entry->calcDurationInfo();
        EXPECT_EQ(noteType, NoteType::Eighth);
        EXPECT_EQ(numDots, 2);
    }

    // Test Entry 1002
    {
        auto entry = entries->get(1002);
        ASSERT_TRUE(entry);

        EXPECT_EQ(entry->getEntryNumber(), 1002);
        EXPECT_EQ(entry->duration, 256);
        EXPECT_EQ(entry->numNotes, 0);
        EXPECT_TRUE(entry->isValid);
        EXPECT_FALSE(entry->isNote);
        EXPECT_TRUE(entry->doubleStem);
        EXPECT_FALSE(entry->splitStem);
        EXPECT_FALSE(entry->crossStaff);
        EXPECT_FALSE(entry->smartShapeDetail);
        EXPECT_TRUE(entry->floatRest);
        EXPECT_TRUE(entry->isHidden);
        EXPECT_FALSE(entry->noLeger);
        EXPECT_TRUE(entry->slashGrace);
        EXPECT_TRUE(entry->sorted);

        EXPECT_EQ(entry->notes.size(), 0);

        auto [noteType, numDots] = entry->calcDurationInfo();
        EXPECT_EQ(noteType, NoteType::Note16th);
        EXPECT_EQ(numDots, 0);
    }
}

TEST(EntryTest, IntegrityCheck)
{
    constexpr static musxtest::string_view xmlWrongNumNotes = R"xml(
<?xml version="1.0" encoding="UTF-8"?>
<finale>
  <entries>
    <entry entnum="1001" prev="1000" next="1002">
      <dura>896</dura>
      <numNotes>3</numNotes>
      <isValid/>
      <isNote/>
      <floatRest/>
      <sorted/>
      <note id="1">
        <harmLev>-4</harmLev>
        <harmAlt>0</harmAlt>
        <isValid/>
      </note>
      <note id="2">
        <harmLev>-2</harmLev>
        <harmAlt>1</harmAlt>
        <isValid/>
        <showAcci/>
      </note>
    </entry>
  </entries>
</finale>
    )xml";

    EXPECT_THROW(
        auto doc = musx::factory::DocumentFactory::create<musx::xml::tinyxml2::Document>(xmlWrongNumNotes),
        musx::dom::integrity_error
    ) << "number of notes does not match numNotes";

    constexpr static musxtest::string_view xmlMissingPrevNext = R"xml(
<?xml version="1.0" encoding="UTF-8"?>
<finale>
  <entries>
    <entry entnum="1001" prev="1000" next="1002">
      <dura>896</dura>
      <numNotes>2</numNotes>
      <isValid/>
      <isNote/>
      <floatRest/>
      <sorted/>
      <note id="1">
        <harmLev>-4</harmLev>
        <harmAlt>0</harmAlt>
        <isValid/>
      </note>
      <note id="2">
        <harmLev>-2</harmLev>
        <harmAlt>1</harmAlt>
        <isValid/>
        <showAcci/>
      </note>
    </entry>
  </entries>
</finale>
    )xml";

    auto doc = musx::factory::DocumentFactory::create<musx::xml::rapidxml::Document>(xmlMissingPrevNext);
    ASSERT_TRUE(doc);

    auto entries = doc->getEntries();
    ASSERT_TRUE(entries);

    auto entry = entries->get(1001);
    ASSERT_TRUE(entry);

    EXPECT_EQ(entry->getPreviousEntryNumber(), 1000) << "stored previous entry number is returned even though it does not exist";
    EXPECT_EQ(entry->getNextEntryNumber(), 1002) << "stored next entry number is returned even though it does not exist";

    EXPECT_THROW(
        static_cast<void>(entry->getNext()),
        musx::dom::integrity_error
    ) << "next entry does not exist";

    EXPECT_THROW(
        static_cast<void>(entry->getPrevious()),
        musx::dom::integrity_error
    ) << "previous entry does not exist";
}

namespace {

struct EntryLinks
{
    EntryNumber entryNumber{};
    EntryNumber previous{};
    EntryNumber next{};
};

// Creates a document with a single frame that starts at entry 1.
DocumentPtr makeLinkedFrameDocument(const std::vector<EntryLinks>& links, EntryNumber endEntry)
{
    std::string entries;
    for (const auto& link : links) {
        entries += "<entry entnum=\"" + std::to_string(link.entryNumber) + "\" prev=\"" + std::to_string(link.previous)
            + "\" next=\"" + std::to_string(link.next) + "\"><dura>1024</dura><numNotes>0</numNotes><isValid/></entry>";
    }
    const std::string xml = "<finale><others><frameSpec cmper=\"1\" inci=\"0\"><startEntry>1</startEntry><endEntry>"
        + std::to_string(endEntry) + "</endEntry></frameSpec></others><details>"
        + "<gfhold cmper1=\"1\" cmper2=\"1\"><clefID>0</clefID><frame1>1</frame1></gfhold></details><entries>"
        + entries + "</entries></finale>";
    return musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);
}

void expectFrameEntries(const DocumentPtr& document, const std::vector<EntryNumber>& expected)
{
    ASSERT_TRUE(document);
    const auto frame = document->getOthers()->get<others::Frame>(SCORE_PARTID, 1, 0);
    ASSERT_TRUE(frame);
    std::vector<EntryNumber> actual;
    EXPECT_TRUE(frame->iterateRawEntries([&](const MusxInstance<Entry>& entry) {
        actual.push_back(entry->getEntryNumber());
        return true;
    }));
    EXPECT_EQ(actual, expected);
}

} // namespace

TEST(EntryTest, CircularEntryListIsIntegrityError)
{
    struct TestCase
    {
        std::string description;
        std::vector<EntryLinks> links;
        std::vector<EntryNumber> visitedEntries; // entries passed to the iterator before the repetition
        EntryNumber repeatedEntry{};
    };
    const std::vector<TestCase> testCases = {
        {"back to first entry", {{1, 0, 2}, {2, 1, 1}, {3, 2, 4}, {4, 3, 0}}, {1, 2}, 1},
        {"back to first entry with matching previous link", {{1, 2, 2}, {2, 1, 1}, {3, 2, 4}, {4, 3, 0}}, {1, 2}, 1},
        {"back to middle entry", {{1, 0, 2}, {2, 1, 3}, {3, 2, 2}, {4, 3, 0}}, {1, 2, 3}, 2},
        {"back to middle entry with matching previous link", {{1, 0, 2}, {2, 3, 3}, {3, 2, 2}, {4, 3, 0}}, {1, 2, 3}, 2},
        {"first entry to itself", {{1, 0, 1}, {4, 0, 0}}, {1}, 1},
        {"middle entry to itself", {{1, 0, 2}, {2, 1, 2}, {4, 0, 0}}, {1, 2}, 2},
        {"no usable previous links", {{1, 0, 2}, {2, 0, 3}, {3, 0, 2}, {4, 0, 0}}, {1, 2, 3}, 2},
    };
    constexpr EntryNumber kFirstEntry = 1;
    constexpr EntryNumber kUnreachedEndEntry = 4;
    for (const auto& testCase : testCases) {
        SCOPED_TRACE(testCase.description);
        EXPECT_THROW(static_cast<void>(makeLinkedFrameDocument(testCase.links, kUnreachedEndEntry)), integrity_error);

        // Load a frame that ends before the repetition, then extend it to iterate the circular list directly.
        const auto document = makeLinkedFrameDocument(testCase.links, kFirstEntry);
        ASSERT_TRUE(document);
        const auto frame = std::const_pointer_cast<others::Frame>(document->getOthers()->get<others::Frame>(SCORE_PARTID, 1, 0));
        ASSERT_TRUE(frame);
        frame->endEntry = kUnreachedEndEntry;
        std::vector<EntryNumber> visited;
        try {
            frame->iterateRawEntries([&](const MusxInstance<Entry>& entry) {
                visited.push_back(entry->getEntryNumber());
                return true;
            });
            ADD_FAILURE() << "circular entry list was accepted";
        } catch (const integrity_error& error) {
            EXPECT_NE(std::string(error.what()).find("repeats entry " + std::to_string(testCase.repeatedEntry) + "."), std::string::npos)
                << error.what();
        }
        EXPECT_EQ(visited, testCase.visitedEntries);
    }
}

TEST(EntryTest, NoncircularEntryListsAreIteratedInFull)
{
    {
        SCOPED_TRACE("end entry links into another frame");
        expectFrameEntries(makeLinkedFrameDocument({{1, 0, 2}, {2, 1, 3}, {3, 2, 4}, {4, 3, 0}}, 3), {1, 2, 3});
    }
    {
        SCOPED_TRACE("end entry links back to the first entry");
        expectFrameEntries(makeLinkedFrameDocument({{1, 3, 2}, {2, 1, 3}, {3, 2, 1}}, 3), {1, 2, 3});
    }
    {
        SCOPED_TRACE("incorrect previous links");
        expectFrameEntries(makeLinkedFrameDocument({{1, 3, 2}, {2, 3, 3}, {3, 1, 4}, {4, 3, 0}}, 4), {1, 2, 3, 4});
    }
}

TEST(EntryTest, UnlinkedEnharmonicSpelling)
{
    std::vector<char> xml;
    musxtest::readFile(musxtest::getInputPath() / "enharmonic_unlinked.enigmaxml", xml);
    auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);
    ASSERT_TRUE(doc);

    auto details = doc->getDetails();
    ASSERT_TRUE(details);

    auto checkEntry = [](bool forWrittenPitch, const EntryInfoPtr& entryInfo, music_theory::NoteName expectedNoteName, int expectedOctave, int expectedAlteration,
                            EnharmonicOverride enharmonicOverride = EnharmonicOverride::None) {
        NoteInfoPtr noteInfo(entryInfo, 0); // assume 1st note
        ASSERT_TRUE(noteInfo);
        NotePropertiesOptions options;
        options.pitchMode = forWrittenPitch ? PitchMode::Written : PitchMode::Concert;
        options.enharmonicOverride = enharmonicOverride;
        auto [noteName, octave, alteration, staffLine] = noteInfo.calcNoteProperties(options);
        EXPECT_EQ(noteName, expectedNoteName);
        EXPECT_EQ(octave, expectedOctave);
        EXPECT_EQ(alteration, expectedAlteration);
    };

    {
        auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, 1);
        ASSERT_TRUE(gfhold);
        auto entryFrame = gfhold.createEntryFrame(0);
        checkEntry(false, EntryInfoPtr(entryFrame, 0), music_theory::NoteName::E, 4, 1);
        checkEntry(false, EntryInfoPtr(entryFrame, 1), music_theory::NoteName::E, 4, 1);
        checkEntry(true, EntryInfoPtr(entryFrame, 0), music_theory::NoteName::F, 4, 2);
        checkEntry(true, EntryInfoPtr(entryFrame, 1), music_theory::NoteName::F, 4, 2);
    }

    {
        auto gfhold = details::GFrameHoldContext(doc, 1, 1, 1);
        ASSERT_TRUE(gfhold);
        auto entryFrame = gfhold.createEntryFrame(0);
        checkEntry(false, EntryInfoPtr(entryFrame, 0), music_theory::NoteName::F, 4, 0);
        checkEntry(false, EntryInfoPtr(entryFrame, 1), music_theory::NoteName::E, 4, 1);
        checkEntry(true, EntryInfoPtr(entryFrame, 0), music_theory::NoteName::G, 4, 0);
        checkEntry(true, EntryInfoPtr(entryFrame, 1), music_theory::NoteName::F, 4, 2);
    }

    {
        auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, 1);
        ASSERT_TRUE(gfhold);
        auto entryFrame = gfhold.createEntryFrame(0);
        NoteInfoPtr firstNote(EntryInfoPtr(entryFrame, 0), 0);
        auto noteAlts = details->getForNote<details::NoteAlterations>(firstNote);
        ASSERT_TRUE(noteAlts);
        EXPECT_FALSE(noteAlts->enharmonic) << "Score is not enharmonically respelled";
        noteAlts = details->getForNote<details::NoteAlterations>(firstNote, 1);
        ASSERT_TRUE(noteAlts);
        EXPECT_TRUE(noteAlts->enharmonic) << "Part is enharmonically respelled";
        checkEntry(false, firstNote.getEntryInfo(), music_theory::NoteName::E, 4, 1, EnharmonicOverride::NoRespell);
        checkEntry(false, firstNote.getEntryInfo(), music_theory::NoteName::F, 4, 0, EnharmonicOverride::Respell);
        checkEntry(true, firstNote.getEntryInfo(), music_theory::NoteName::F, 4, 2, EnharmonicOverride::NoRespell);
        checkEntry(true, firstNote.getEntryInfo(), music_theory::NoteName::G, 4, 0, EnharmonicOverride::Respell);
    }
}

TEST(EntryTest, EnharmonicSpellingDefault)
{
    std::vector<char> xml;
    musxtest::readFile(musxtest::getInputPath() / "enharmonics_test.enigmaxml", xml);
    auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);
    ASSERT_TRUE(doc);

    struct PitchExpectation
    {
        Cmper measure{};
        size_t noteIndex{};
        music_theory::NoteName noteName{};
        int octave{};
        int alteration{};
    };

    // Fill in the expected pitch values once they are provided.
    constexpr std::array<PitchExpectation, 16> expectedPitches = {{
        { 1, 0, music_theory::NoteName::B, 4, -2 },
        { 1, 1, music_theory::NoteName::C, 5, -1 },
        { 1, 2, music_theory::NoteName::D, 5, -1 },
        { 1, 3, music_theory::NoteName::E, 5, -2 },
        { 2, 0, music_theory::NoteName::F, 5, -1 },
        { 2, 1, music_theory::NoteName::G, 5, -1 },
        { 2, 2, music_theory::NoteName::A, 5, -1 },
        { 2, 3, music_theory::NoteName::B, 5, -2 },
        { 3, 0, music_theory::NoteName::D, 4, +1 },
        { 3, 1, music_theory::NoteName::E, 4, +1 },
        { 3, 2, music_theory::NoteName::A, 4, -2 },
        { 3, 3, music_theory::NoteName::G, 4, +1 },
        { 4, 0, music_theory::NoteName::A, 4, +1 },
        { 4, 1, music_theory::NoteName::B, 4, +1 },
        { 4, 2, music_theory::NoteName::E, 5, -2 },
        { 4, 3, music_theory::NoteName::D, 5, +1 },
    }};

    for (const auto& testCase : expectedPitches) {
        SCOPED_TRACE(testing::Message() << "measure " << testCase.measure << ", note " << testCase.noteIndex);

        auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, testCase.measure);
        ASSERT_TRUE(gfhold);

        auto entryFrame = gfhold.createEntryFrame(0);
        ASSERT_TRUE(entryFrame);
        ASSERT_GE(entryFrame->getEntries().size(), testCase.noteIndex + 1);

        auto noteInfo = NoteInfoPtr(EntryInfoPtr(entryFrame, testCase.noteIndex), 0);
        ASSERT_TRUE(noteInfo);

        const auto [disp, alt] = noteInfo.calcDefaultEnharmonic();
        const auto key = noteInfo.getEntryInfo().getFrame()->keySignature;
        ASSERT_TRUE(key);

        const auto pitch = key->calcPitch(disp, alt, KeySignature::KeyContext::Concert);
        EXPECT_EQ(pitch.noteName, testCase.noteName);
        EXPECT_EQ(pitch.octave, testCase.octave);
        EXPECT_EQ(pitch.alteration, testCase.alteration);
    }
}

TEST(EntryTest, EnharmonicSpellingDefault31Edo)
{
    std::vector<char> xml;
    musxtest::readFile(musxtest::getInputPath() / "enharmonics_test_31edo.enigmaxml", xml);
    auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);
    ASSERT_TRUE(doc);

    struct PitchExpectation
    {
        Cmper measure{};
        size_t noteIndex{};
        music_theory::NoteName noteName{};
        int octave{};
        int alteration{};
    };

    /// @note Some of Finale's behavior enharmonically respelling notes in microtonal
    /// scales is inconsistent or plain wrong. These values guarantee consistency with their
    /// equivalent values in 12edo. We can add special-casing for microtonal scales to
    /// calcDefaultEnharmonic if and when we ever have to reproduce Finale's erratic behavior.
    constexpr std::array<PitchExpectation, 16> expectedPitches = { {
        { 1, 0, music_theory::NoteName::B, 4, -5 },
        { 1, 1, music_theory::NoteName::C, 5, -3 },
        { 1, 2, music_theory::NoteName::D, 5, -3 },
        { 1, 3, music_theory::NoteName::E, 5, -5 },
        { 2, 0, music_theory::NoteName::F, 5, -3 },
        { 2, 1, music_theory::NoteName::G, 5, -3 },
        { 2, 2, music_theory::NoteName::A, 5, -3 },
        { 2, 3, music_theory::NoteName::B, 5, -5 },
        { 3, 0, music_theory::NoteName::D, 4, +3 },
        { 3, 1, music_theory::NoteName::E, 4, +3 },
        { 3, 2, music_theory::NoteName::A, 4, -5 },
        { 3, 3, music_theory::NoteName::G, 4, +3 },
        { 4, 0, music_theory::NoteName::A, 4, +3 },
        { 4, 1, music_theory::NoteName::B, 4, +3 },
        { 4, 2, music_theory::NoteName::E, 5, -5 },
        { 4, 3, music_theory::NoteName::D, 5, +3 },
    }};

    for (const auto& testCase : expectedPitches) {
        SCOPED_TRACE(testing::Message() << "measure " << testCase.measure << ", note " << testCase.noteIndex);

        auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, testCase.measure);
        ASSERT_TRUE(gfhold);

        auto entryFrame = gfhold.createEntryFrame(0);
        ASSERT_TRUE(entryFrame);
        ASSERT_GE(entryFrame->getEntries().size(), testCase.noteIndex + 1);

        auto noteInfo = NoteInfoPtr(EntryInfoPtr(entryFrame, testCase.noteIndex), 0);
        ASSERT_TRUE(noteInfo);

        const auto [disp, alt] = noteInfo.calcDefaultEnharmonic();
        const auto key = noteInfo.getEntryInfo().getFrame()->keySignature;
        ASSERT_TRUE(key);

        const auto pitch = key->calcPitch(disp, alt, KeySignature::KeyContext::Concert);
        EXPECT_EQ(pitch.noteName, testCase.noteName);
        EXPECT_EQ(pitch.octave, testCase.octave);
        EXPECT_EQ(pitch.alteration, testCase.alteration);
    }
}

TEST(EntryTest, TransposedConcert)
{
    std::vector<char> xml;
    musxtest::readFile(musxtest::getInputPath() / "hidden_keysigs.enigmaxml", xml);
    auto doc = musx::factory::DocumentFactory::create<musx::xml::tinyxml2::Document>(xml);
    ASSERT_TRUE(doc);

    auto details = doc->getDetails();
    ASSERT_TRUE(details);

    auto checkEntry = [](const EntryInfoPtr& entryInfo, music_theory::NoteName expectedNoteName, int expectedOctave, int expectedAlteration,
                            music_theory::NoteName expectedConcertNoteName, int expectedConcertOctave, int expectedConcertAlteration) {
        NoteInfoPtr noteInfo(entryInfo, 0); // assume 1st note
        ASSERT_TRUE(noteInfo);
        NotePropertiesOptions writtenOptions;
        writtenOptions.pitchMode = PitchMode::Written;
        auto [noteName, octave, alteration, staffLine] = noteInfo.calcNoteProperties(writtenOptions);
        EXPECT_EQ(noteName, expectedNoteName);
        EXPECT_EQ(octave, expectedOctave);
        EXPECT_EQ(alteration, expectedAlteration);
        NotePropertiesOptions concertOptions;
        concertOptions.pitchMode = PitchMode::Concert;
        auto [noteNameConcert, octaveConcert, alterationConcert, staffLineConcert] = noteInfo.calcNoteProperties(concertOptions);
        EXPECT_EQ(noteNameConcert, expectedConcertNoteName);
        EXPECT_EQ(octaveConcert, expectedConcertOctave);
        EXPECT_EQ(alterationConcert, expectedConcertAlteration);
    };

    {
        auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, 1);  // Clarinet in A bar 1
        ASSERT_TRUE(gfhold);
        auto entryFrame = gfhold.createEntryFrame(0);
        checkEntry(EntryInfoPtr(entryFrame, 0), music_theory::NoteName::D, 5, -1, music_theory::NoteName::B, 4, -1);
        checkEntry(EntryInfoPtr(entryFrame, 1), music_theory::NoteName::F, 5, 0, music_theory::NoteName::D, 5, 0);
        checkEntry(EntryInfoPtr(entryFrame, 2), music_theory::NoteName::G, 5, -1, music_theory::NoteName::E, 5, -1);
    }

    {
        auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, 3);  // Clarinet in A bar 3
        ASSERT_TRUE(gfhold);
        auto entryFrame = gfhold.createEntryFrame(0);
        checkEntry(EntryInfoPtr(entryFrame, 0), music_theory::NoteName::A, 5, 0, music_theory::NoteName::F, 5, 1);
        checkEntry(EntryInfoPtr(entryFrame, 1), music_theory::NoteName::C, 6, 1, music_theory::NoteName::A, 5, 1);
        checkEntry(EntryInfoPtr(entryFrame, 2), music_theory::NoteName::D, 6, 0, music_theory::NoteName::B, 5, 0);
    }

    {
        auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 2, 1);  // Clarinet in Bb bar 1
        ASSERT_TRUE(gfhold);
        auto entryFrame = gfhold.createEntryFrame(0);
        checkEntry(EntryInfoPtr(entryFrame, 0), music_theory::NoteName::C, 5, 0, music_theory::NoteName::B, 4, -1);
        checkEntry(EntryInfoPtr(entryFrame, 1), music_theory::NoteName::E, 5, 0, music_theory::NoteName::D, 5, 0);
        checkEntry(EntryInfoPtr(entryFrame, 2), music_theory::NoteName::F, 5, 0, music_theory::NoteName::E, 5, -1);
    }

    {
        auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 2, 3);  // Clarinet in Bb bar 3
        ASSERT_TRUE(gfhold);
        auto entryFrame = gfhold.createEntryFrame(0);
        checkEntry(EntryInfoPtr(entryFrame, 0), music_theory::NoteName::A, 5, -1, music_theory::NoteName::F, 5, 1);
        checkEntry(EntryInfoPtr(entryFrame, 1), music_theory::NoteName::C, 6, 0, music_theory::NoteName::A, 5, 1);
        checkEntry(EntryInfoPtr(entryFrame, 2), music_theory::NoteName::D, 6, -1, music_theory::NoteName::B, 5, 0);
    }

    {
        auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 4, 1);  // Horn in F bar 1
        ASSERT_TRUE(gfhold);
        auto entryFrame = gfhold.createEntryFrame(0);
        checkEntry(EntryInfoPtr(entryFrame, 0), music_theory::NoteName::F, 4, 0, music_theory::NoteName::B, 3, -1);
        checkEntry(EntryInfoPtr(entryFrame, 1), music_theory::NoteName::A, 4, 0, music_theory::NoteName::D, 4, 0);
        checkEntry(EntryInfoPtr(entryFrame, 2), music_theory::NoteName::B, 4, -1, music_theory::NoteName::E, 4, -1);
    }

    {
        auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 4, 3);  // Horn in F bar 3
        ASSERT_TRUE(gfhold);
        auto entryFrame = gfhold.createEntryFrame(0);
        checkEntry(EntryInfoPtr(entryFrame, 0), music_theory::NoteName::C, 5, 1, music_theory::NoteName::F, 4, 1);
        checkEntry(EntryInfoPtr(entryFrame, 1), music_theory::NoteName::E, 5, 1, music_theory::NoteName::A, 4, 1);
        checkEntry(EntryInfoPtr(entryFrame, 2), music_theory::NoteName::F, 5, 1, music_theory::NoteName::B, 4, 0);
    }
}

TEST(EntryTest, IsTrillToNote)
{
    std::vector<char> xml;
    musxtest::readFile(musxtest::getInputPath() / "trill-to.enigmaxml", xml);
    auto doc = musx::factory::DocumentFactory::create<musx::xml::rapidxml::Document>(xml);
    ASSERT_TRUE(doc);

    auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, 1);
    ASSERT_TRUE(gfhold);
    auto entryFrame = gfhold.createEntryFrame(0);
    ASSERT_TRUE(entryFrame);
    ASSERT_GE(entryFrame->getEntries().size(), 3);
    EXPECT_TRUE(EntryInfoPtr(entryFrame, 1).calcIsTrillToGraceEntry());
    EXPECT_FALSE(EntryInfoPtr(entryFrame, 1).calcIsGlissToGraceEntry());
    EXPECT_FALSE(EntryInfoPtr(entryFrame, 2).calcIsTrillToGraceEntry());
}

TEST(EntryTest, IsGlissToNote)
{
    std::vector<char> xml;
    musxtest::readFile(musxtest::getInputPath() / "trill-to.enigmaxml", xml);
    auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);
    ASSERT_TRUE(doc);

    auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, 2);
    ASSERT_TRUE(gfhold);
    auto entryFrame = gfhold.createEntryFrame(0);
    ASSERT_TRUE(entryFrame);
    ASSERT_GE(entryFrame->getEntries().size(), 3);
    EXPECT_FALSE(EntryInfoPtr(entryFrame, 1).calcIsTrillToGraceEntry());
    EXPECT_TRUE(EntryInfoPtr(entryFrame, 1).calcIsGlissToGraceEntry());
    EXPECT_FALSE(EntryInfoPtr(entryFrame, 2).calcIsTrillToGraceEntry());
}

TEST(EntryTest, EntryPartFieldDetail)
{
    std::vector<char> xml;
    musxtest::readFile(musxtest::getInputPath() / "entrypart.enigmaxml", xml);
    auto doc = musx::factory::DocumentFactory::create<musx::xml::tinyxml2::Document>(xml);
    ASSERT_TRUE(doc);

    {
        auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, 1);
        ASSERT_TRUE(gfhold);
        auto entryFrame = gfhold.createEntryFrame(0);
        ASSERT_TRUE(entryFrame);
        ASSERT_GE(entryFrame->getEntries().size(), 1);
        auto entryInfo = EntryInfoPtr(entryFrame, 0);
        EXPECT_EQ(entryInfo.calcManuaOffset(), 0);
        EXPECT_EQ(entryInfo.calcEntryStemSettings(), std::make_pair(false, false));
    }
    {
        auto gfhold = details::GFrameHoldContext(doc, 1, 1, 1);
        ASSERT_TRUE(gfhold);
        auto entryFrame = gfhold.createEntryFrame(0);
        ASSERT_TRUE(entryFrame);
        ASSERT_GE(entryFrame->getEntries().size(), 1);
        auto entryInfo = EntryInfoPtr(entryFrame, 0);
        EXPECT_EQ(entryInfo.calcManuaOffset(), 28);
        EXPECT_EQ(entryInfo.calcEntryStemSettings(), std::make_pair(true, true));
    }
    {
        auto gfhold = details::GFrameHoldContext(doc, 2, 1, 1);
        ASSERT_TRUE(gfhold);
        auto entryFrame = gfhold.createEntryFrame(0);
        ASSERT_TRUE(entryFrame);
        ASSERT_GE(entryFrame->getEntries().size(), 1);
        auto entryInfo = EntryInfoPtr(entryFrame, 0);
        EXPECT_EQ(entryInfo.calcManuaOffset(), 0);
        EXPECT_EQ(entryInfo.calcEntryStemSettings(), std::make_pair(false, false));
    }
    {
        auto gfhold = details::GFrameHoldContext(doc, 3, 1, 1);
        ASSERT_TRUE(gfhold);
        auto entryFrame = gfhold.createEntryFrame(0);
        ASSERT_TRUE(entryFrame);
        ASSERT_GE(entryFrame->getEntries().size(), 1);
        auto entryInfo = EntryInfoPtr(entryFrame, 0);
        EXPECT_EQ(entryInfo.calcManuaOffset(), 0);
        EXPECT_EQ(entryInfo.calcEntryStemSettings(), std::make_pair(true, false));
    }
}

TEST(EntryTest, FullMeasureRestV1V2)
{
    std::vector<char> xml;
    musxtest::readFile(musxtest::getInputPath() / "measurerests_v1v2.enigmaxml", xml);
    auto doc = musx::factory::DocumentFactory::create<musx::xml::rapidxml::Document>(xml);
    ASSERT_TRUE(doc);

    {
        auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, 1);
        ASSERT_TRUE(gfhold);
        auto entryFrame = gfhold.createEntryFrame(0);
        ASSERT_TRUE(entryFrame);

        auto entryInfoPtr = EntryInfoPtr(entryFrame, 0);
        EXPECT_TRUE(entryInfoPtr->getEntry()->isPossibleFullMeasureRest());
        EXPECT_FALSE(entryInfoPtr.calcIsFullMeasureRest());
    }
    {
        auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, 2);
        ASSERT_TRUE(gfhold);
        auto entryFrame = gfhold.createEntryFrame(0);
        ASSERT_TRUE(entryFrame);

        auto entryInfoPtr = EntryInfoPtr(entryFrame, 1);
        EXPECT_TRUE(entryInfoPtr->getEntry()->isPossibleFullMeasureRest());
        EXPECT_FALSE(entryInfoPtr.calcIsFullMeasureRest());
    }
    {
        auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, 3);
        ASSERT_TRUE(gfhold);
        auto entryFrame = gfhold.createEntryFrame(0);
        ASSERT_TRUE(entryFrame);

        auto entryInfoPtr = EntryInfoPtr(entryFrame, 0);
        EXPECT_TRUE(entryInfoPtr->getEntry()->isPossibleFullMeasureRest());
        EXPECT_TRUE(entryInfoPtr.calcIsFullMeasureRest());
    }
    {
        auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, 4);
        ASSERT_TRUE(gfhold);
        auto entryFrame = gfhold.createEntryFrame(0);
        ASSERT_TRUE(entryFrame);

        auto entryInfoPtr = EntryInfoPtr(entryFrame, 1);
        EXPECT_TRUE(entryInfoPtr->getEntry()->isPossibleFullMeasureRest());
        EXPECT_TRUE(entryInfoPtr.calcIsFullMeasureRest());
    }
}

TEST(EntryTest, HiddenFullMeasureRest)
{
    std::vector<char> xml;
    musxtest::readFile(musxtest::getInputPath() / "hidden_full_measure_rests.enigmaxml", xml);
    auto doc = musx::factory::DocumentFactory::create<musx::xml::rapidxml::Document>(xml);
    ASSERT_TRUE(doc);

    // Measure 6 is in 3/4 and measure 7 in 4/2. Each holds only a hidden whole rest.
    for (MeasCmper measureId : {MeasCmper(6), MeasCmper(7)}) {
        auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, measureId);
        ASSERT_TRUE(gfhold);
        auto entryFrame = gfhold.createEntryFrame(0);
        ASSERT_TRUE(entryFrame);
        ASSERT_EQ(entryFrame->getEntries().size(), 1u);

        auto entryInfoPtr = EntryInfoPtr(entryFrame, 0);
        EXPECT_TRUE(entryInfoPtr->getEntry()->isHidden) << "measure " << measureId;
        EXPECT_TRUE(entryInfoPtr->getEntry()->isPossibleFullMeasureRest()) << "measure " << measureId;
        EXPECT_TRUE(entryInfoPtr.calcIsFullMeasureRest()) << "measure " << measureId;
    }
}

TEST(EntryTest, CalcPitchFromStaffPositionWithoutNotes)
{
    std::vector<char> xml;
    musxtest::readFile(musxtest::getInputPath() / "beam_stubs.enigmaxml", xml);
    auto doc = musx::factory::DocumentFactory::create<musx::xml::rapidxml::Document>(xml);
    ASSERT_TRUE(doc);

    auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, 6);
    ASSERT_TRUE(gfhold);
    auto entryFrame = gfhold.createEntryFrame(0);
    ASSERT_TRUE(entryFrame);

    EntryInfoPtr entryInfo;
    for (size_t index = 0; index < entryFrame->getEntries().size(); ++index) {
        auto candidate = EntryInfoPtr(entryFrame, index);
        if (candidate->getEntry()->notes.empty()) {
            entryInfo = candidate;
            break;
        }
    }
    ASSERT_TRUE(entryInfo);
    ASSERT_TRUE(entryInfo->getEntry()->notes.empty());

    const auto pitch = entryInfo.calcPitchFromStaffPosition(0);
    EXPECT_EQ(pitch.noteName, music_theory::NoteName::F);
    EXPECT_EQ(pitch.octave, 5);
    EXPECT_EQ(pitch.alteration, 0);

    StaffPositionPitchOptions options;
    options.actualAlteration = 1;
    const auto alteredPitch = entryInfo.calcPitchFromStaffPosition(0, options);
    EXPECT_EQ(alteredPitch.noteName, music_theory::NoteName::F);
    EXPECT_EQ(alteredPitch.octave, 5);
    EXPECT_EQ(alteredPitch.alteration, 1);
}

TEST(NoteheadInfoTest, DefaultByDuration)
{
    std::vector<char> xml;
    musxtest::readFile(musxtest::getInputPath() / "enharmonic_unlinked.enigmaxml", xml);
    auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);
    ASSERT_TRUE(doc);

    auto symbolOptions = doc->getOptions()->get<options::MusicSymbolOptions>();
    ASSERT_TRUE(symbolOptions);
    auto fontOptions = doc->getOptions()->get<options::FontOptions>();
    ASSERT_TRUE(fontOptions);
    auto noteheadFont = fontOptions->getFontInfo(options::FontOptions::FontType::Noteheads);
    ASSERT_TRUE(noteheadFont);

    auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, 1);
    ASSERT_TRUE(gfhold);
    auto entryFrame = gfhold.createEntryFrame(0);
    ASSERT_TRUE(entryFrame);

    NoteInfoPtr noteInfo(EntryInfoPtr(entryFrame, 0), 0);
    ASSERT_TRUE(noteInfo);
    ASSERT_EQ(noteInfo.getEntryInfo()->getEntry()->duration, 1024); // quarter note: below the "half" threshold

    auto noteheadInfo = noteInfo.calcNoteheadInfo();
    EXPECT_EQ(noteheadInfo.source, NoteInfoPtr::NoteheadInfo::Source::Default);
    EXPECT_EQ(noteheadInfo.character, symbolOptions->noteheadQuarter);
    ASSERT_TRUE(noteheadInfo.font);
    EXPECT_EQ(noteheadInfo.font->fontId, noteheadFont->fontId);
    EXPECT_EQ(noteheadInfo.percent, 100);
    EXPECT_EQ(noteheadInfo.horzOffset, 0);
    EXPECT_EQ(noteheadInfo.vertOffset, 0);
}

TEST(NoteheadInfoTest, NoteAlterationsResizeWithoutCharacterOverride)
{
    std::vector<char> xml;
    musxtest::readFile(musxtest::getInputPath() / "enharmonic_unlinked.enigmaxml", xml);
    auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);
    ASSERT_TRUE(doc);
    auto symbolOptions = doc->getOptions()->get<options::MusicSymbolOptions>();
    ASSERT_TRUE(symbolOptions);

    auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, 1);
    ASSERT_TRUE(gfhold);
    auto entryFrame = gfhold.createEntryFrame(0);
    ASSERT_TRUE(entryFrame);
    NoteInfoPtr noteInfo(EntryInfoPtr(entryFrame, 0), 0);
    ASSERT_TRUE(noteInfo);
    auto entry = std::const_pointer_cast<Entry>(noteInfo.getEntryInfo()->getEntry());

    // An alteration that only resizes and offsets the notehead keeps the default character.
    constexpr int reducedPercent = 65;
    constexpr Evpu horzOffset = 9;
    constexpr Evpu vertOffset = -6;
    ASSERT_TRUE(entry->noteDetail);
    auto noteAlteration = std::const_pointer_cast<details::NoteAlterations>(
        doc->getDetails()->getForNote<details::NoteAlterations>(noteInfo));
    ASSERT_TRUE(noteAlteration);
    ASSERT_EQ(noteAlteration->altNhead, char32_t{});
    noteAlteration->percent = reducedPercent;
    noteAlteration->nxdisp = horzOffset;
    noteAlteration->nydisp = vertOffset;
    noteAlteration->allowVertPos = false;

    auto noteheadInfo = noteInfo.calcNoteheadInfo();
    EXPECT_EQ(noteheadInfo.source, NoteInfoPtr::NoteheadInfo::Source::Default);
    EXPECT_EQ(noteheadInfo.character, symbolOptions->noteheadQuarter);
    EXPECT_EQ(noteheadInfo.percent, reducedPercent);
    EXPECT_EQ(noteheadInfo.horzOffset, horzOffset);
    EXPECT_EQ(noteheadInfo.vertOffset, 0); // Vertical positioning is not enabled.
    noteAlteration->allowVertPos = true;
    EXPECT_EQ(noteInfo.calcNoteheadInfo().vertOffset, vertOffset);
}

TEST(NoteheadInfoTest, NoteAlterationsOverrideTakesPrecedence)
{
    std::vector<char> xml;
    musxtest::readFile(musxtest::getInputPath() / "tremolos.enigmaxml", xml);
    auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);
    ASSERT_TRUE(doc);

    auto fontOptions = doc->getOptions()->get<options::FontOptions>();
    ASSERT_TRUE(fontOptions);
    auto noteheadFont = fontOptions->getFontInfo(options::FontOptions::FontType::Noteheads);
    ASSERT_TRUE(noteheadFont);

    // Staff 1, measure 2, voice 1: entry 14 has a noteAlter with altNhead=250 but no useOwnFont,
    // so the font should still resolve to the document's default Noteheads font, not fontID 17.
    auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, 2);
    ASSERT_TRUE(gfhold);
    auto entryFrame = gfhold.createEntryFrame(0);
    ASSERT_TRUE(entryFrame);

    NoteInfoPtr noteInfo(EntryInfoPtr(entryFrame, 0), 0);
    ASSERT_TRUE(noteInfo);
    ASSERT_EQ(noteInfo.getEntryInfo()->getEntry()->getEntryNumber(), 14);

    auto noteheadInfo = noteInfo.calcNoteheadInfo();
    EXPECT_EQ(noteheadInfo.source, NoteInfoPtr::NoteheadInfo::Source::NoteAlteration);
    EXPECT_EQ(noteheadInfo.character, char32_t(250));
    ASSERT_TRUE(noteheadInfo.font);
    EXPECT_EQ(noteheadInfo.font->fontId, noteheadFont->fontId);
    EXPECT_NE(noteheadInfo.font->fontId, 17);
}

TEST(NoteheadInfoTest, PercussionNoteOverride)
{
    std::vector<char> xml;
    musxtest::readFile(musxtest::getInputPath() / "drumset.enigmaxml", xml);
    auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);
    ASSERT_TRUE(doc);

    auto fontOptions = doc->getOptions()->get<options::FontOptions>();
    ASSERT_TRUE(fontOptions);
    auto percussionFont = fontOptions->getFontInfo(options::FontOptions::FontType::Percussion);
    ASSERT_TRUE(percussionFont);

    // Staff 1 (percussion), measure 1, voice 1: entries 125/126 are mapped percussion notes
    // (noteCode 2 and 11 respectively, in drum library 8), each shorter than a half note.
    auto gfhold = details::GFrameHoldContext(doc, SCORE_PARTID, 1, 1);
    ASSERT_TRUE(gfhold);
    auto entryFrame = gfhold.createEntryFrame(0);
    ASSERT_TRUE(entryFrame);

    NoteInfoPtr firstNote(EntryInfoPtr(entryFrame, 0), 0);
    ASSERT_TRUE(firstNote);
    ASSERT_EQ(firstNote.getEntryInfo()->getEntry()->getEntryNumber(), 125);
    auto firstNoteheadInfo = firstNote.calcNoteheadInfo();
    EXPECT_EQ(firstNoteheadInfo.source, NoteInfoPtr::NoteheadInfo::Source::PercussionMap);
    EXPECT_EQ(firstNoteheadInfo.character, char32_t(57508));
    ASSERT_TRUE(firstNoteheadInfo.font);
    EXPECT_EQ(firstNoteheadInfo.font->fontId, percussionFont->fontId);

    NoteInfoPtr secondNote(EntryInfoPtr(entryFrame, 1), 0);
    ASSERT_TRUE(secondNote);
    ASSERT_EQ(secondNote.getEntryInfo()->getEntry()->getEntryNumber(), 126);
    auto secondNoteheadInfo = secondNote.calcNoteheadInfo();
    EXPECT_EQ(secondNoteheadInfo.character, char32_t(57534));
}
