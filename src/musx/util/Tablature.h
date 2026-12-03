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
#pragma once

#include <optional>
#include <vector>

#include "musx/dom/Fundamentals.h"

namespace musx {
namespace dom {
class EntryInfoPtr;
class NoteInfoPtr;
} // namespace dom

namespace util {

/// @brief The string and fret on which Finale displays a note on a tablature staff.
/// @details See Tablature::calcPositions.
struct TablaturePosition
{
    dom::NoteNumber noteId{};   ///< The note this position is for.
    int stringNumber{};         ///< The 1-based string, counted from the top of the tablature staff. Zero if no string could be chosen.
                                ///< Subtract 1 for an index into dom::others::FretInstrument::strings.
    int fret{};                 ///< The fret number Finale displays, counted from the capo. Zero is the open string (or the capo).
    bool stringOverridden{};    ///< True if the string comes from a dom::details::TablatureNoteMods rather than from Finale's own choice.
    bool fretExact{ true };     ///< False if no fret of a diatonic fret instrument produces the pitch. #fret is then the fret below it.
    bool sharesString{};        ///< True if another note of the same entry is on the same string.
    bool isPlayable{};          ///< True if #stringNumber is not 0, #fret is from 0 through the instrument's fret count, and #fretExact is true.
};

/// @brief Calculates the strings and frets on which Finale displays notes on tablature staves.
/// @details Finale does not store fret numbers. It stores a string only for a note whose string was set by hand,
/// as a dom::details::TablatureNoteMods, and it chooses strings for the other notes each time it draws the entry.
/// This class reproduces that choice. It uses the staff's settings at the entry, including staff styles:
/// the dom::others::FretInstrument, dom::others::Staff::capoPos, and dom::others::Staff::lowestFret. The pitch
/// of each note is its concert pitch.
class Tablature
{
public:
    /// @brief Calculates the strings and frets of all the notes of an entry. Finale places them together.
    /// @param entry The entry to place. Must be valid.
    /// @return One position for each note of the entry, in the entry's note order. The result is empty if the
    /// entry is a rest, the staff is not a tablature staff at the entry, the staff has no fret instrument or the fret
    /// instrument has no strings, or the entry's key signature does not use 12-EDO.
    [[nodiscard]]
    static std::vector<TablaturePosition> calcPositions(const dom::EntryInfoPtr& entry);

    /// @brief Calculates the string and fret of one note. See #calcPositions.
    /// @param note The note to place. Must be valid.
    /// @return The note's position, or no value in the cases where #calcPositions returns no positions.
    [[nodiscard]]
    static std::optional<TablaturePosition> calcPosition(const dom::NoteInfoPtr& note);
};

} // namespace util
} // namespace musx
