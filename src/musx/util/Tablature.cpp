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
#include "Tablature.h"

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <stdexcept>

#include "musx/musx.h"

namespace musx {
namespace util {

namespace {

// Finale keeps a chord's frets within this many frets of each other when it can.
constexpr int TABLATURE_PREFERRED_FRET_SPAN = 3;

} // namespace

std::vector<TablaturePosition> Tablature::calcPositions(const dom::EntryInfoPtr& entryInfo)
{
    MUSX_ASSERT_IF(!entryInfo) {
        throw std::invalid_argument("Tablature::calcPositions requires a valid entry.");
    }
    std::vector<TablaturePosition> result;
    const auto entry = entryInfo->getEntry();
    if (!entry->isNote || entry->notes.empty()) {
        return result;
    }
    const auto staff = entryInfo.createCurrentStaff();
    if (!staff || staff->notationStyle != dom::others::Staff::NotationStyle::Tablature) {
        return result;
    }
    const auto fretInst = staff->getFretInstrument();
    if (!fretInst || fretInst->strings.empty()) {
        return result;
    }
    const auto key = entryInfo.getKeySignature();
    if (!key || key->calcEDODivisions() != music_theory::STANDARD_12EDO_STEPS) {
        return result;
    }

    const int numStrings = int(fretInst->strings.size());
    const int numFrets = fretInst->numFrets;
    // Any usable fret step selects the diatonic fallback below, even if the steps happen to be a half-step apart.
    const bool hasDiatonicFrets = std::any_of(fretInst->fretSteps.begin(), fretInst->fretSteps.end(), [](int step) {
        return step >= 1 && step <= dom::others::FretInstrument::MAX_DIATONIC_FRET_STEP;
    });
    const int capoOffset = fretInst->calcPitchOffsetForFret(staff->capoPos);
    const int lowestFret = staff->lowestFret;
    const auto calcStringPitch = [&](int stringNumber) {
        const auto& stringInfo = fretInst->strings[size_t(stringNumber - 1)];
        return (stringInfo ? stringInfo->pitch : 0) + capoOffset;
    };

    const size_t numNotes = entry->notes.size();
    result.resize(numNotes);
    std::vector<int> midiKeys(numNotes);
    std::vector<bool> stringUsed(size_t(numStrings) + 1, false);
    std::optional<int> lowestFretUsed;
    int highestFretUsed = 0; // 0 means none: an open string does not count.
    const auto trackFret = [&](int fret) {
        if (fret >= 0 && (!lowestFretUsed || fret < *lowestFretUsed)) {
            lowestFretUsed = fret;
        }
        if (fret > highestFretUsed && fret <= numFrets) {
            highestFretUsed = fret;
        }
    };

    // Notes whose string was set by hand are placed first, and the other notes are placed around them.
    const dom::Cmper partId = entryInfo.getFrame()->getRequestedPartId();
    for (size_t noteIndex = 0; noteIndex < numNotes; noteIndex++) {
        const dom::NoteInfoPtr noteInfo(entryInfo, noteIndex);
        auto& position = result[noteIndex];
        position.noteId = entry->notes[noteIndex]->getNoteId();
        dom::NotePropertiesOptions options;
        options.pitchMode = dom::PitchMode::Concert;
        options.alwaysUseEntryStaff = true;
        const auto noteProps = noteInfo.calcNoteProperties(options);
        midiKeys[noteIndex] = music_theory::calcMidiKey(music_theory::Pitch(noteProps.noteName, noteProps.octave, noteProps.alteration));
        if (!entry->noteDetail) {
            continue;
        }
        const auto tabMods = entry->getDocument()->getDetails()->getForNote<dom::details::TablatureNoteMods>(noteInfo, partId);
        if (!tabMods || tabMods->stringNumber < 1 || tabMods->stringNumber > numStrings) {
            continue;
        }
        const auto fret = fretInst->calcFretForPitchOffset(midiKeys[noteIndex] - calcStringPitch(tabMods->stringNumber));
        position.stringNumber = tabMods->stringNumber;
        position.fret = fret.fret;
        position.fretExact = fret.exact;
        position.stringOverridden = true;
        stringUsed[size_t(tabMods->stringNumber)] = true;
        trackFret(fret.fret);
    }

    // Finale places the remaining notes from the last note of the entry to the first.
    for (size_t noteIndex = numNotes; noteIndex-- > 0;) {
        auto& position = result[noteIndex];
        if (position.stringOverridden) {
            continue;
        }
        int chosenString = 0;
        int chosenFret = (std::numeric_limits<int>::max)();
        bool chosenExact = true;
        int bestSpanString = 0;
        int bestSpanFret = 0;
        int bestSpan = (std::numeric_limits<int>::max)();
        int lowestPitchString = 0;
        int lowestPitchFret = 0;
        bool lowestPitchExact = true;
        int lowestPitch = (std::numeric_limits<int>::max)();
        int inexactString = 0;
        int inexactFret = -1;
        bool hasInexact = false;
        for (int stringNumber = 1; stringNumber <= numStrings; stringNumber++) {
            const int stringPitch = calcStringPitch(stringNumber);
            const auto fret = fretInst->calcFretForPitchOffset(midiKeys[noteIndex] - stringPitch);
            if (stringPitch < lowestPitch) {
                lowestPitch = stringPitch;
                lowestPitchString = stringNumber;
                lowestPitchFret = fret.fret;
                lowestPitchExact = fret.exact;
            }
            if (!fret.exact) {
                if (fret.fret >= lowestFret && (!hasInexact || fret.fret < inexactFret)) {
                    hasInexact = true;
                    inexactString = stringNumber;
                    inexactFret = fret.fret;
                }
                continue;
            }
            if (stringUsed[size_t(stringNumber)] || fret.fret < lowestFret || fret.fret >= chosenFret) {
                continue;
            }
            const int lowSpan = lowestFretUsed ? std::abs(fret.fret - *lowestFretUsed) : 0;
            const int highSpan = highestFretUsed ? std::abs(fret.fret - highestFretUsed) : 0;
            const int span = (std::max)(lowSpan, highSpan);
            if (span < TABLATURE_PREFERRED_FRET_SPAN) {
                chosenString = stringNumber;
                chosenFret = fret.fret;
            } else if (span < bestSpan) {
                bestSpan = span;
                bestSpanString = stringNumber;
                bestSpanFret = fret.fret;
            }
        }
        if (!chosenString) {
            if (bestSpanString) {
                chosenString = bestSpanString;
                chosenFret = bestSpanFret;
            } else if (lowestPitchExact || !hasDiatonicFrets) {
                chosenString = lowestPitchString;
                chosenFret = lowestPitchFret;
                chosenExact = lowestPitchExact;
            } else {
                chosenString = inexactString;
                chosenFret = inexactFret;
                chosenExact = false;
            }
        }
        position.stringNumber = chosenString;
        position.fret = chosenFret;
        position.fretExact = chosenExact;
        if (chosenString) {
            stringUsed[size_t(chosenString)] = true;
        }
        trackFret(chosenFret);
    }

    for (auto& position : result) {
        position.isPlayable = position.stringNumber > 0 && position.fret >= 0 && position.fret <= numFrets && position.fretExact;
        position.sharesString = position.stringNumber > 0
            && std::count_if(result.begin(), result.end(), [&](const TablaturePosition& other) {
                   return other.stringNumber == position.stringNumber;
               }) > 1;
    }
    return result;
}

std::optional<TablaturePosition> Tablature::calcPosition(const dom::NoteInfoPtr& note)
{
    MUSX_ASSERT_IF(!note) {
        throw std::invalid_argument("Tablature::calcPosition requires a valid note.");
    }
    const auto positions = calcPositions(note.getEntryInfo());
    const auto noteId = note->getNoteId();
    const auto it = std::find_if(positions.begin(), positions.end(), [noteId](const TablaturePosition& position) {
        return position.noteId == noteId;
    });
    if (it != positions.end()) {
        return *it;
    }
    return std::nullopt;
}

} // namespace util
} // namespace musx
