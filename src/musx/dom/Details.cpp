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
#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <vector>
#include <cstdlib>
#include <exception>
#include <type_traits>
#include <unordered_set>

#include "musx/dom/Fundamentals.h"
#include "musx/musx.h"

namespace musx {
namespace dom {

void PartContextRebinder<details::MeasureNumberIndividualPositioning>::rebind(
    const std::shared_ptr<details::MeasureNumberIndividualPositioning>& positioning)
{
    if (positioning->enclosure) {
        positioning->enclosure = PartContextCloner::copyWithPartId<others::Enclosure>(
            positioning->enclosure, positioning->getRequestedPartId());
    }
}

// ****************************
// ***** EntryDetailsBase *****
// ****************************

template <typename EDUP, typename EDDOWN, typename EDBASE>
MusxInstance<EDBASE> EntryDetailsBase::getStemDependentDetail(const EntryInfoPtr& entryInfo, StemSelection stemSelection)
{
    static_assert(std::is_base_of_v<EntryDetailsBase, EDBASE>, "EDBASE must be derived from EntryDetailsBase.");
    static_assert(std::is_base_of_v<EDBASE, EDUP>, "EDUP must be derived from EDBASE");
    static_assert(std::is_base_of_v<EDBASE, EDDOWN>, "EDDOWN must be derived from EDBASE");

    const auto frame = entryInfo.getFrame();
    const auto entry = entryInfo->getEntry();

    switch (stemSelection) {
    case StemSelection::UpStem:
        return frame->getDocument()->getDetails()->get<EDUP>(frame->getRequestedPartId(), entry->getEntryNumber());
    case StemSelection::DownStem:
        return frame->getDocument()->getDetails()->get<EDDOWN>(frame->getRequestedPartId(), entry->getEntryNumber());
    case StemSelection::MatchEntry:
        if (entryInfo.calcUpStem()) {
            return frame->getDocument()->getDetails()->get<EDUP>(frame->getRequestedPartId(), entry->getEntryNumber());
        } else {
            return frame->getDocument()->getDetails()->get<EDDOWN>(frame->getRequestedPartId(), entry->getEntryNumber());
        }
    case StemSelection::Any:
        if (auto upStem = frame->getDocument()->getDetails()->get<EDUP>(frame->getRequestedPartId(), entry->getEntryNumber())) {
            return upStem;
        } else {
            return frame->getDocument()->getDetails()->get<EDDOWN>(frame->getRequestedPartId(), entry->getEntryNumber());
        }
    }
    return nullptr;
}

namespace details {

// ******************************
// ***** ArticulationAssign *****
// ******************************

bool details::ArticulationAssign::calcPlacementAbove(const MusxInstance<others::ArticulationDef>& definition,
    const EntryInfoPtr& entryInfo) const
{
    if (!definition->autoVert) {
        return vertOffset >= 0;
    }
    if (overridePlacement) {
        return aboveEntry;
    }

    const bool stemUp = entryInfo.calcUpStem();

    using AD = others::ArticulationDef;
    switch (definition->autoVertMode) {
    case AD::AutoVerticalMode::AboveEntry: {
        const bool stemSideInMultiLayer = definition->isStemSideWhenMultipleLayers
            && entryInfo.getFrame()->getContext()->calcIsMultiLayer();
        return !(stemSideInMultiLayer && entryInfo.calcStemDirectionForced() == StemDirection::AlwaysDown);
    }
    case AD::AutoVerticalMode::BelowEntry:
        return false;
    case AD::AutoVerticalMode::StemSide:
        return stemUp;
    case AD::AutoVerticalMode::AlwaysNoteheadSide:
        return !stemUp;
    case AD::AutoVerticalMode::AutoNoteStem:
        switch (entryInfo.calcStemDirectionForced()) {
        case StemDirection::AlwaysUp:
            return true;
        case StemDirection::AlwaysDown:
            return false;
        case StemDirection::Default:
            return !stemUp;
        }
        assert(false && "invalid enum value");
        // defensive break should be unreachable
        break;
    case AD::AutoVerticalMode::AlwaysOnStem:
        return stemUp;
    }
    assert(false && "invalid enum value");
    return stemUp; // defensive fallback should be unreachable
}

VerticalPlacement details::ArticulationAssign::calcVerticalPlacement(
    const MusxInstance<others::ArticulationDef>& definition,
    const EntryInfoPtr& entryInfo) const
{
    if (overridePlacement) {
        return aboveEntry ? VerticalPlacement::Above : VerticalPlacement::Below;
    }
    if (!definition->autoVert) {
        return vertOffset >= 0 ? VerticalPlacement::Above : VerticalPlacement::Below;
    }

    using AD = others::ArticulationDef;
    switch (definition->autoVertMode) {
    case AD::AutoVerticalMode::AboveEntry: {
        const bool stemSideInMultiLayer = definition->isStemSideWhenMultipleLayers
            && entryInfo.getFrame()->getContext()->calcIsMultiLayer();
        return stemSideInMultiLayer ? VerticalPlacement::Float : VerticalPlacement::Above;
    }
    case AD::AutoVerticalMode::BelowEntry:
        return VerticalPlacement::Below;
    case AD::AutoVerticalMode::AlwaysNoteheadSide:
    case AD::AutoVerticalMode::AutoNoteStem:
        return VerticalPlacement::Float;
    default:
        return VerticalPlacement::NotApplicable;
    }
}

/// @brief Estimates the vertical extent of a full-size rest glyph, in staff positions relative to the rest's staff position.
/// @details Estimated from the glyph bounds typical of SMuFL music fonts, rounded to a quarter space. A rest's staff
/// position coincides with its SMuFL glyph origin, except that a whole rest hangs one space above its staff position.
/// @return The bottom and top of the rest.
static std::pair<double, double> estimateRestExtent(NoteType restType)
{
    constexpr double space = STAFF_POSITIONS_PER_SPACE;
    switch (restType) {
    case NoteType::Maxima:
    case NoteType::Longa:
        return { -space, space };
    case NoteType::Breve:
        return { 0, space };
    case NoteType::Whole:
        return { space / 2, space };
    case NoteType::Half:
        return { 0, space / 2 };
    case NoteType::Quarter:
        return { -1.5 * space, 1.5 * space };
    default: {
        // An eighth rest spans a space either side of its position. Each further flag adds a space, alternately
        // below and above.
        int flags = 1;
        for (auto edu = static_cast<Edu>(NoteType::Eighth); edu > static_cast<Edu>(restType) && edu > 1; edu /= 2) {
            ++flags;
        }
        return { -(1 + flags / 2) * space, (1 + (flags - 1) / 2) * space };
    }
    }
}

std::optional<details::ArticulationAssign::VerticalHandleReference>
details::ArticulationAssign::calcVerticalHandleReference(const MusxInstance<others::ArticulationDef>& definition,
    const EntryInfoPtr& entryInfo) const
{
    using AD = others::ArticulationDef;
    const auto entry = entryInfo->getEntry();
    const auto document = getDocument();
    if (definition->copyMode != AD::CopyMode::None || avoidSlur || definition->insideSlur
        || definition->slurInteractionMode != AD::SlurInteractionMode::Ignore
        || (entry->isNote && entry->notes.empty()) || entry->crossStaff
        || entryInfo.getFrame()->getContext().getPolicyPartVoicing()) {
        return std::nullopt;
    }
    const auto staff = entryInfo.createCurrentStaff();
    if (!staff || staff->lineSpace <= 0 || staff->notationStyle != others::Staff::NotationStyle::Standard
        || staff->altNotation != others::Staff::AlternateNotation::Normal) {
        return std::nullopt;
    }
    // Grace note and entry reductions scale the entry's body but not the articulation offsets.
    double entryScale = static_cast<double>(entryInfo.calcEntrySize()) / FULL_SIZE_PERCENT;
    if (entry->graceNote) {
        const auto graceOptions = document->getOptions()->get<options::GraceNoteOptions>();
        if (!graceOptions) {
            return std::nullopt;
        }
        entryScale *= static_cast<double>(graceOptions->gracePerc) / FULL_SIZE_PERCENT;
    }

    // The body edges are where automatic positioning is measured from. A notehead is approximated as one space tall
    // at full size. A rest uses an estimate of its glyph's extent.
    const auto [topPosition, bottomPosition] = entryInfo.calcTopBottomStaffPositions();
    double noteheadTop = (std::numeric_limits<double>::lowest)();
    double noteheadBottom = (std::numeric_limits<double>::max)();
    if (!entry->isNote) {
        const auto [restBottom, restTop] = estimateRestExtent(std::get<0>(entry->calcDurationInfo()));
        noteheadTop = topPosition + restTop * entryScale;
        noteheadBottom = topPosition + restBottom * entryScale;
    }
    for (size_t noteIndex = 0; noteIndex < entry->notes.size(); ++noteIndex) {
        const NoteInfoPtr note(entryInfo, noteIndex);
        if (note->crossStaff) {
            return std::nullopt;
        }
        const auto notehead = note.calcNoteheadInfo();
        if (notehead.vertOffset != 0) {
            return std::nullopt;
        }
        const double noteScale = entryScale * static_cast<double>(notehead.percent) / FULL_SIZE_PERCENT;
        if (entry->isNote) {
            NotePropertiesOptions options;
            options.alwaysUseEntryStaff = true;
            const double position = note.calcNoteProperties(options).staffPosition;
            noteheadTop = (std::max)(noteheadTop, position + STAFF_POSITIONS_PER_HALF_SPACE * noteScale);
            noteheadBottom = (std::min)(noteheadBottom, position - STAFF_POSITIONS_PER_HALF_SPACE * noteScale);
        }
    }

    // The entry's body on its stem side includes the stem, so only the side away from the stem is known without
    // layout. A reversed stem may be on either side.
    const bool hasStem = entry->isNote && entry->hasStem();
    const bool stemUp = hasStem && entryInfo.calcUpStem();
    const bool bodyEdgesAreKnown = !hasStem || (!entry->reverseUpStem && !entry->reverseDownStem);
    const auto isNoteheadSide = [&](bool above) {
        return bodyEdgesAreKnown && (!hasStem || above != stemUp);
    };

    const double evpuPerPosition = static_cast<double>(staff->lineSpace) / STAFF_POSITIONS_PER_SPACE;

    VerticalHandleReference result;
    result.referencePosition = definition->useTopNote ? topPosition : bottomPosition;
    if (definition->autoVert) {
        if (definition->autoVertMode == AD::AutoVerticalMode::AlwaysOnStem) {
            return std::nullopt;
        }
        const bool above = calcPlacementAbove(definition, entryInfo);
        if (!isNoteheadSide(above)) {
            return std::nullopt;
        }
        if (definition->autoStack && !neverStack) {
            // Stacked positions depend on the other articulations' glyph bounds.
            const auto assignments = document->getDetails()->getArray<ArticulationAssign>(getRequestedPartId(), getEntryNumber());
            if (std::any_of(assignments.begin(), assignments.end(),
                    [&](const auto& assignment) { return assignment->getInci() != getInci(); })) {
                return std::nullopt;
            }
        }
        const double offset = (static_cast<double>(definition->defVertPos) + static_cast<double>(vertOffset)) / evpuPerPosition;
        result.position = above ? noteheadTop + offset : noteheadBottom - offset;
    } else {
        if (overridePlacement) {
            return std::nullopt;
        }
        result.position = result.referencePosition + static_cast<double>(vertOffset) / evpuPerPosition;
    }

    if (definition->outsideStaff || definition->avoidStaffLines) {
        if (staff->calcNumberOfStafflines() == 0) {
            return std::nullopt;
        }
        const int staffTop = staff->calcTopLinePosition();
        const int staffBottom = staff->calcBottomLinePosition();
        // Only positions closer than half a space beyond the outer staff lines are adjusted.
        if (staffBottom - STAFF_POSITIONS_PER_HALF_SPACE < result.position && result.position < staffTop + STAFF_POSITIONS_PER_HALF_SPACE) {
            if (definition->outsideStaff) {
                // Comparing with the notehead midpoint is exact on the notehead side, where the stem cannot move
                // the entry's midpoint across the position.
                const bool above = result.position > (noteheadTop + noteheadBottom) / 2;
                if (!isNoteheadSide(above)) {
                    return std::nullopt;
                }
                result.position = above
                    ? (std::max)(noteheadTop, static_cast<double>(staffTop)) + STAFF_POSITIONS_PER_HALF_SPACE
                    : (std::min)(noteheadBottom, static_cast<double>(staffBottom)) - STAFF_POSITIONS_PER_HALF_SPACE;
            } else {
                const int middle = staff->calcMiddleStaffPosition();
                if ((staffTop - middle) % static_cast<int>(STAFF_POSITIONS_PER_SPACE) != 0) {
                    return std::nullopt;
                }
                // Move to the center of the containing space. A position on a line moves away from the middle
                // line, or above it when on the middle line itself.
                const double spaces = (result.position - middle) / STAFF_POSITIONS_PER_SPACE;
                const double space = spaces >= 0 ? std::floor(spaces) : std::ceil(spaces) - 1;
                result.position = middle + space * STAFF_POSITIONS_PER_SPACE + STAFF_POSITIONS_PER_HALF_SPACE;
            }
        }
    }
    return result;
}

std::optional<details::ArticulationAssign::SelectedSymbolContext>
details::ArticulationAssign::calcSelectedSymbolContext(const EntryInfoPtr& entryInfo) const
{
    std::optional<VerticalHandleReference> handleReference;
    return calcSelectedSymbolContext(entryInfo, handleReference);
}

std::optional<details::ArticulationAssign::SelectedSymbolContext>
details::ArticulationAssign::calcSelectedSymbolContext(const EntryInfoPtr& entryInfo,
    std::optional<VerticalHandleReference>& handleReference) const
{
    SelectedSymbolContext result;
    handleReference.reset();
    MUSX_ASSERT_IF(!entryInfo) {
        return std::nullopt;
    }

    result.definition = getDocument()->getOthers()->get<others::ArticulationDef>(getRequestedPartId(), articDef);
    if (!result.definition) {
        return std::nullopt;
    }

    const auto& definition = result.definition;
    if (definition->copyMode != others::ArticulationDef::CopyMode::None) {
        // Copied symbols always use the main symbol, whichever side the articulation is on.
        result.symbol.character = definition->charMain;
        result.symbol.font = definition->fontMain;
        result.symbol.xOffset = definition->xOffsetMain;
        result.symbol.yOffset = definition->yOffsetMain;
        result.symbolIsEstimate = false;
    } else if ((handleReference = calcVerticalHandleReference(definition, entryInfo))) {
        result.symbol = definition->calcSelectedSymbol(handleReference->position >= handleReference->referencePosition);
        result.symbolIsEstimate = false;
    } else {
        result.symbol = definition->calcSelectedSymbol(calcPlacementAbove(definition, entryInfo));
        result.symbolIsEstimate = definition->aboveSymbolAlt != definition->belowSymbolAlt
            && (definition->autoVert || definition->outsideStaff || definition->avoidStaffLines);
    }
    result.placement = calcVerticalPlacement(result.definition, entryInfo);

    return result;
}

std::optional<double> details::ArticulationAssign::calcHandleStaffPosition(const EntryInfoPtr& entryInfo) const
{
    MUSX_ASSERT_IF(!entryInfo) {
        throw std::logic_error("ArticulationAssign::calcHandleStaffPosition requires an entry context.");
    }
    const auto entry = entryInfo->getEntry();
    const auto document = getDocument();
    MUSX_ASSERT_IF(entry->getEntryNumber() != getEntryNumber() || entry->getDocument() != document
        || entryInfo.getFrame()->getRequestedPartId() != getRequestedPartId()) {
        throw std::logic_error("ArticulationAssign::calcHandleStaffPosition called with a mismatched entry context.");
    }
    std::optional<double> result{};
    std::optional<VerticalHandleReference> handleReference;
    if (const auto context = calcSelectedSymbolContext(entryInfo, handleReference)) {
        const auto staff = entryInfo.createCurrentStaff();
        if (staff && staff->lineSpace > 0) {
            if (handleReference) {
                const double evpuPerPosition = static_cast<double>(staff->lineSpace) / STAFF_POSITIONS_PER_SPACE;
                result = handleReference->position + static_cast<double>(context->symbol.yOffset) / evpuPerPosition;
            }
        } else {
            MUSX_INTEGRITY_ERROR("Articulation handle position requires a staff with positive line spacing.");
        }
    } else {
        MUSX_INTEGRITY_ERROR("Articulation assignment references missing definition " + std::to_string(articDef));
    }
    return result;
}

std::optional<details::ArticulationAssign::HorizontalOffset>
details::ArticulationAssign::calcHorizontalOffset(const EntryInfoPtr& entryInfo) const
{
    MUSX_ASSERT_IF(!entryInfo) {
        throw std::logic_error("ArticulationAssign::calcHorizontalOffset requires an entry context.");
    }
    const auto entry = entryInfo->getEntry();
    const auto document = getDocument();
    MUSX_ASSERT_IF(entry->getEntryNumber() != getEntryNumber() || entry->getDocument() != document
        || entryInfo.getFrame()->getRequestedPartId() != getRequestedPartId()) {
        throw std::logic_error("ArticulationAssign::calcHorizontalOffset called with a mismatched entry context.");
    }
    std::optional<HorizontalOffset> result{};
    if (const auto context = calcSelectedSymbolContext(entryInfo)) {
        const auto& definition = context->definition;
        if (definition->copyMode != others::ArticulationDef::CopyMode::None || definition->centerOnStem) {
            return std::nullopt;
        }
        if (context->symbolIsEstimate && definition->xOffsetMain != definition->xOffsetAlt) {
            return std::nullopt;
        }
        HorizontalOffset horizontal;
        horizontal.offset = static_cast<double>(horzOffset) + static_cast<double>(context->symbol.xOffset);
        if (definition->autoHorz) {
            horizontal.anchor = HorizontalOffset::Anchor::NoteheadCenter;
        }
        result = horizontal;
    } else {
        MUSX_INTEGRITY_ERROR("Articulation assignment references missing definition " + std::to_string(articDef));
    }
    return result;
}

std::optional<details::ArticulationAssign::PseudoTieShapeContext>
details::ArticulationAssign::calcPseudoTieShapeContext(const EntryInfoPtr& forStartEntry) const
{
    PseudoTieShapeContext result;
    const auto selectedSymbolContext = calcSelectedSymbolContext(forStartEntry);
    if (!selectedSymbolContext) {
        return std::nullopt;
    }
    const auto doc = getDocument();
    result.definition = selectedSymbolContext->definition;
    result.selectedSymbol = selectedSymbolContext->symbol;
    const auto def = result.definition;

    using AD = others::ArticulationDef;
    if (def->copyMode != AD::CopyMode::None || def->centerOnStem) {
        return std::nullopt;
    }
    if (def->autoVert && def->autoVertMode == AD::AutoVerticalMode::AlwaysOnStem) {
        return std::nullopt;
    }
    if (!result.selectedSymbol.isShape) {
        return std::nullopt;
    }
    if (!result.selectedSymbol.shapeId) {
        return std::nullopt;
    }
    result.info.shape = doc->getOthers()->get<others::ShapeDef>(getRequestedPartId(), result.selectedSymbol.shapeId);
    if (!result.info.shape) {
        return std::nullopt;
    }
    auto knownType = result.info.shape->recognize();
    if (knownType != KnownShapeDefType::SlurTieCurveRight
        && knownType != KnownShapeDefType::SlurTieCurveLeft) {
        return std::nullopt;
    }
    result.info.shapeType = knownType;

    return result;
}

std::optional<utils::PseudoTieShapeInfo> details::ArticulationAssign::calcIsPseudoTie(
    utils::PseudoTieMode mode, const EntryInfoPtr& forStartEntry) const
{
    const auto tieShapeContext = calcPseudoTieShapeContext(forStartEntry);
    if (!tieShapeContext) {
        return std::nullopt;
    }
    const auto& tieShapeInfo = tieShapeContext->info;
    if (mode == utils::PseudoTieMode::TieEnd && tieShapeInfo.shapeType == KnownShapeDefType::SlurTieCurveLeft) {
        return tieShapeInfo;
    }
    if (tieShapeInfo.shapeType != KnownShapeDefType::SlurTieCurveRight) {
        return std::nullopt;
    }

    const auto offset = tieShapeContext->selectedSymbol.xOffset + horzOffset;
    const auto endOffset = offset + tieShapeContext->info.calcWidthOffset();
    switch (mode) {
    case utils::PseudoTieMode::LaissezVibrer:
        if (!utils::calcIsPseudoForwardTie(offset, endOffset)) {
            return std::nullopt;
        }
        break;
    case utils::PseudoTieMode::TieEnd:
        if (!utils::calcIsPseudoBackwardTie(offset, endOffset)) {
            return std::nullopt;
        }
        break;
    }

    return tieShapeInfo;
}

// ***************************
// ***** BeamAlterations *****
// ***************************

template <typename T,
          std::enable_if_t<std::is_base_of_v<BeamAlterations, T>, int>>
void BeamAlterations::calcAllActiveFlags(const DocumentPtr& document)
{
    if (const auto beamOptions = document->getOptions()->get<options::BeamOptions>()) {
        const auto values = document->getDetails()->getArray<T>(SCORE_PARTID);
        for (const auto& value : values) {
            T* mutableValue = const_cast<T*>(value.get());
            mutableValue->m_active = (value->flattenStyle == beamOptions->beamingStyle);
        }
    } else {
        MUSX_INTEGRITY_ERROR("Unable to retrieve beaming options. Active indicators for beam alterations were not set.");
    }
}

#ifndef DOXYGEN_SHOULD_IGNORE_THIS
template void BeamAlterations::calcAllActiveFlags<BeamAlterationsUpStem>(const DocumentPtr&);
template void BeamAlterations::calcAllActiveFlags<BeamAlterationsDownStem>(const DocumentPtr&);
template void BeamAlterations::calcAllActiveFlags<SecondaryBeamAlterationsUpStem>(const DocumentPtr&);
template void BeamAlterations::calcAllActiveFlags<SecondaryBeamAlterationsDownStem>(const DocumentPtr&);
#endif // DOXYGEN_SHOULD_IGNORE_THIS

Efix BeamAlterations::calcEffectiveBeamWidth() const
{
    if (getInci().has_value()) { // secondary beams have incis; primary beams do not
        MusxInstance<BeamAlterations> primary;
        if (dynamic_cast<const SecondaryBeamAlterationsDownStem*>(this)) {
            primary = getDocument()->getDetails()->get<BeamAlterationsDownStem>(getRequestedPartId(), getEntryNumber());
        } else {
            primary = getDocument()->getDetails()->get<BeamAlterationsUpStem>(getRequestedPartId(), getEntryNumber());
        }
        if (primary) {
            return primary->calcEffectiveBeamWidth();
        }
    } else if (m_active) {
        if (beamWidth >= 0) {
            return beamWidth;
        }
    }
    Efix result = 0;
    if (const auto beamOptions = getDocument()->getOptions()->get<options::BeamOptions>()) {
        result = beamOptions->beamWidth;
    } else {
        MUSX_INTEGRITY_ERROR("Unable to retrieve beaming options. Beam width value returned is zero.");
    }
    return result;
}

template <typename SecondaryBeamType>
bool BeamAlterations::calcIsFeatheredBeamImpl(const EntryInfoPtr& entryInfo, Evpu& outLeftY, Evpu& outRightY)
{
    static_assert(std::is_same_v<SecondaryBeamType, SecondaryBeamAlterationsDownStem>
               || std::is_same_v<SecondaryBeamType, SecondaryBeamAlterationsUpStem>,
        "SecondaryBeamType must be a secondary beam type.");
    constexpr bool isDownstem = std::is_same_v<SecondaryBeamType, SecondaryBeamAlterationsDownStem>;
    constexpr int direction = isDownstem ? 1 : -1;

    const auto& frame = entryInfo.getFrame();
    const auto& doc = frame->getDocument();
    const auto& secondaries = doc->getDetails()->getArray<SecondaryBeamType>(
        frame->getRequestedPartId(), entryInfo->getEntry()->getEntryNumber());

    const auto beamOptions = doc->getOptions()->get<options::BeamOptions>();
    if (!beamOptions) {
        MUSX_INTEGRITY_ERROR("Unable to retrieve BeamOptions for determining feathered beaming.");
    }

    const Evpu beamSpacing = beamOptions ? beamOptions->beamSepar : 18;
    const Evpu beamWidth   = beamOptions ? Evpu(std::round(beamOptions->beamWidth / EFIX_PER_EVPU)) : 12;

    Evpu leftY = direction * beamWidth;
    Evpu rightY = leftY;
    Evpu extremeLeft = leftY;
    Evpu extremeRight = rightY;

    for (const auto& sec : secondaries) {
        if (!sec->isActive()) continue;

        const Evpu dyL = sec->leftOffsetY + direction * beamSpacing;
        const Evpu dyR = (sec->leftOffsetY + sec->rightOffsetY) + direction * beamSpacing;

        leftY += dyL;
        rightY += dyR;

        if constexpr (isDownstem) {
            extremeLeft  = (std::max)(extremeLeft, leftY);
            extremeRight = (std::max)(extremeRight, rightY);
        } else {
            extremeLeft  = (std::min)(extremeLeft, leftY);
            extremeRight = (std::min)(extremeRight, rightY);
        }
    }

    const Evpu spanLeft  = direction * extremeLeft;
    const Evpu spanRight = direction * extremeRight;

    if (spanLeft != spanRight) {
        outLeftY = spanLeft;
        outRightY = spanRight;
        return true;
    }

    return false;
}

#ifndef DOXYGEN_SHOULD_IGNORE_THIS
template bool BeamAlterations::calcIsFeatheredBeamImpl<SecondaryBeamAlterationsUpStem>(const EntryInfoPtr& entryInfo, Evpu& outLeftY, Evpu& outRightY);
template bool BeamAlterations::calcIsFeatheredBeamImpl<SecondaryBeamAlterationsDownStem>(const EntryInfoPtr& entryInfo, Evpu& outLeftY, Evpu& outRightY);
#endif // DOXYGEN_SHOULD_IGNORE_THIS

template <typename SecondaryBeamType>
MusxInstanceList<SecondaryBeamType> BeamAlterations::getSecondaryBeamArray(const EntryInfoPtr& entryInfo)
{
    static_assert(std::is_same_v<SecondaryBeamType, SecondaryBeamAlterationsDownStem>
               || std::is_same_v<SecondaryBeamType, SecondaryBeamAlterationsUpStem>,
        "SecondaryBeamType must be a secondary beam type.");

    auto frame = entryInfo.getFrame();
    return frame->getDocument()->getDetails()->getArray<SecondaryBeamType>(frame->getRequestedPartId(), entryInfo->getEntry()->getEntryNumber());
}

#ifndef DOXYGEN_SHOULD_IGNORE_THIS
template MusxInstanceList<SecondaryBeamAlterationsUpStem> BeamAlterations::getSecondaryBeamArray<SecondaryBeamAlterationsUpStem>(const EntryInfoPtr& entryInfo);
template MusxInstanceList<SecondaryBeamAlterationsDownStem> BeamAlterations::getSecondaryBeamArray<SecondaryBeamAlterationsDownStem>(const EntryInfoPtr& entryInfo);
#endif // DOXYGEN_SHOULD_IGNORE_THIS

MusxInstance<BeamAlterations> BeamAlterations::getPrimaryForStem(const EntryInfoPtr& entryInfo, StemSelection stemSelection)
{
    if (entryInfo->getEntry()->stemDetail) {
        return getStemDependentDetail<BeamAlterationsUpStem, BeamAlterationsDownStem, BeamAlterations>(entryInfo, stemSelection);
    }
    return nullptr;
}

MusxInstance<BeamAlterations> BeamAlterations::getSecondaryForStem(const EntryInfoPtr& entryInfo, Edu dura, StemSelection stemSelection)
{
    auto searchArray = [&](auto beamAlts) -> MusxInstance<BeamAlterations> {
        auto it = std::find_if(beamAlts.begin(), beamAlts.end(), [&](const auto& beamAlt) {
            return beamAlt->dura == dura;
        });
        if (it != beamAlts.end()) {
            return *it;
        }
        return nullptr;
    };
    if (entryInfo->getEntry()->stemDetail) {
        switch (stemSelection) {
        case StemSelection::UpStem:
            return searchArray(getSecondaryBeamArray<SecondaryBeamAlterationsUpStem>(entryInfo));
        case StemSelection::DownStem:
            return searchArray(getSecondaryBeamArray<SecondaryBeamAlterationsDownStem>(entryInfo));
        case StemSelection::MatchEntry:
            if (entryInfo.calcUpStem()) {
                return searchArray(getSecondaryBeamArray<SecondaryBeamAlterationsUpStem>(entryInfo));
            } else {
                return searchArray(getSecondaryBeamArray<SecondaryBeamAlterationsDownStem>(entryInfo));
            }
        case StemSelection::Any:
            if (auto upStem = searchArray(getSecondaryBeamArray<SecondaryBeamAlterationsUpStem>(entryInfo))) {
                return upStem;
            } else {
                return searchArray(getSecondaryBeamArray<SecondaryBeamAlterationsDownStem>(entryInfo));
            }
        }
    }
    return {};
}

// *************************
// ***** BeamExtension *****
// *************************

unsigned BeamExtension::calcMaxExtension() const
{
    // Legacy behavior: only the 8th-note beam is extended.
    // Regardless of mask contents, Finale would extend only the first beam.
    if (!extBeyond8th) {
        return 1U;
    }

    if (mask) {
        unsigned maxExtension = 10;      // 1 = 8th, ..., 10 = 4096th
        unsigned workingMask  = mask;
        while ((workingMask & 0x01U) == 0U && maxExtension > 0U) {
            workingMask >>= 1U;
            maxExtension--;
        }
        return maxExtension;             // always 1–10 for nonzero mask
    }

    // Fallback: treat as 8th.
    return 0U;
}

MusxInstance<BeamExtension> BeamExtension::getForStem(const EntryInfoPtr& entryInfo, StemSelection stemSelection) {
    if (entryInfo->getEntry()->beamExt) {
        return getStemDependentDetail<BeamExtensionUpStem, BeamExtensionDownStem, BeamExtension>(entryInfo, stemSelection);
    }
    return nullptr;
}

// ***********************
// ***** ChordAssign *****
// ***********************

Cmper ChordAssign::calcFretboardGroupCmper() const
{
    if (suffixId != 0) {
        return suffixId;
    } else if (rootLowerCase) {
        return 65533; // hard-coded minor triad fretboard group
    }
    return 65534; // hard-coded major triad fretboard group
}

MusxInstanceList<others::ChordSuffixElement> ChordAssign::getChordSuffix() const
{
    return getDocument()->getOthers()->getArray<others::ChordSuffixElement>(getRequestedPartId(), suffixId);
}

MusxInstance<others::FretboardGroup> ChordAssign::getFretboardGroup() const
{
    const Cmper groupCmper = calcFretboardGroupCmper();
    if (!useFretboardFont && groupCmper != 0) {
        return getDocument()->getOthers()->get<others::FretboardGroup>(getRequestedPartId(), groupCmper, fretboardGroupInci);
    }
    return nullptr;
}

MusxInstance<others::FretboardStyle> ChordAssign::getFretboardStyle() const
{
    if (!useFretboardFont && fbStyleId != 0) {
        return getDocument()->getOthers()->get<others::FretboardStyle>(getRequestedPartId(), fbStyleId);
    }
    return nullptr;
}

// **********************
// ***** CustomStem *****
// **********************

bool CustomStem::calcIsHiddenStem() const
{
    if (shapeDef != 0) {
        if (const auto shape = getDocument()->getOthers()->get<others::ShapeDef>(getRequestedPartId(), shapeDef)) {
            return shape->isBlank();
        }
    }
    return true;
}

MusxInstance<CustomStem> CustomStem::getForStem(const EntryInfoPtr& entryInfo, StemSelection stemSelection)
{
    if (entryInfo->getEntry()->stemDetail) {
        return getStemDependentDetail<CustomUpStem, CustomDownStem, CustomStem>(entryInfo, stemSelection);
    }
    return nullptr;
}

// **********************
// ***** GFrameHold *****
// **********************

std::pair<MusxInstance<others::Frame>, Edu> details::GFrameHold::findLayerFrame(LayerIndex layerIndex) const
{
    MusxInstance<others::Frame> layerFrame;
    Edu startEdu = 0;
    if (layerIndex < frames.size() && frames[layerIndex]) {
        auto frameIncis = getDocument()->getOthers()->getArray<others::Frame>(getRequestedPartId(), frames[layerIndex]);
        for (const auto& frame : frameIncis) {
            if (frame->startEntry) {
                if (layerFrame) {
                    MUSX_INTEGRITY_ERROR("More than one entry frame inci with startEntry exists for frame " + std::to_string(frames[layerIndex]));
                }
                layerFrame = frame;
            }
            if (frame->startTime > startEdu) {
                startEdu = frame->startTime;
            }
        }
    }
    return std::make_pair(layerFrame, startEdu);
}

bool GFrameHold::iterateRawEntries(std::function<bool(const MusxInstance<Entry>&, LayerIndex)> iterator) const
{
    for (size_t layerIndex = 0; layerIndex < frames.size(); layerIndex++) {
        auto [frame, startEdu] = findLayerFrame(static_cast<LayerIndex>(layerIndex));
        if (frame) {
            if (!frame->iterateRawEntries([&](const MusxInstance<Entry>& entry) {
                    return iterator(entry, static_cast<LayerIndex>(layerIndex));
                })) {
                return false;
            }
        }
    }
    return true;
}

// ***********************************
// ***** IndependentStaffDetails *****
// ***********************************

MusxInstance<TimeSignature> IndependentStaffDetails::createTimeSignature() const
{
   return MusxInstance<TimeSignature>(new TimeSignature(getDocument(), beats, divBeat, altNumTsig, altDenTsig));
}

MusxInstance<TimeSignature> IndependentStaffDetails::createDisplayTimeSignature() const
{
    if (!hasDispTime) {
        return createTimeSignature();
    }
    return MusxInstance<TimeSignature>(new TimeSignature(getDocument(), dispBeats, dispDivBeat, displayAltNumTsig, displayAltDenTsig,
        displayAbbrvTime ? TimeSignature::Abbreviation::Abbreviated : TimeSignature::Abbreviation::Numeric));
}

// ************************
// ***** LyricsAssign *****
// ************************

MusxInstance<texts::LyricsTextBase> LyricAssignVerse::getLyricText() const
{
    return getDocument()->getTexts()->get<TextType>(lyricNumber);
}

MusxInstance<texts::LyricsTextBase> LyricAssignChorus::getLyricText() const
{
    return getDocument()->getTexts()->get<TextType>(lyricNumber);
}

MusxInstance<texts::LyricsTextBase> LyricAssignSection::getLyricText() const
{
    return getDocument()->getTexts()->get<TextType>(lyricNumber);
}

LyricTextType LyricAssignVerse::getLyricTextType() const
{
    return TextType::lyricTextType;
}

LyricTextType LyricAssignChorus::getLyricTextType() const
{
    return TextType::lyricTextType;
}

LyricTextType LyricAssignSection::getLyricTextType() const
{
    return TextType::lyricTextType;
}

util::EnigmaParsingContext LyricAssign::getRawTextCtx() const
{
    // note that lyrics do not have text inserts. The UI doesn't permit them.
    if (auto rawText = getLyricText()) {
        return rawText->getRawTextCtx(rawText, SCORE_PARTID);
    }
    return {};
}

/// @brief Calculates a lyric line's baseline on a staff.
static Evpu calcLyricBaseline(const others::StaffComposite& staff, SystemCmper systemId, LyricTextType lyricType, Cmper lyricNumber)
{
    switch (lyricType) {
        case LyricTextType::Verse: return staff.calcBaselinePosition<BaselineLyricsVerse>(systemId, lyricNumber);
        case LyricTextType::Chorus: return staff.calcBaselinePosition<BaselineLyricsChorus>(systemId, lyricNumber);
        case LyricTextType::Section: return staff.calcBaselinePosition<BaselineLyricsSection>(systemId, lyricNumber);
    }
    return 0;
}

/// @brief Whether the entry carries a syllable that ends a word extension on @p assignment's lyric line, as Finale
/// decides it: a syllable of the same line, or a syllable of a lyric line of another type whose baseline and vertical
/// offset both equal those of @p assignment.
static bool entryEndsWordExtension(const EntryInfoPtr& entryInfo, const LyricAssign& assignment)
{
    const auto doc = assignment.getDocument();
    const Cmper partId = assignment.getRequestedPartId();
    const EntryNumber entryNumber = entryInfo->getEntry()->getEntryNumber();
    const LyricTextType lyricType = assignment.getLyricTextType();
    const auto verses = doc->getDetails()->getArray<LyricAssignVerse>(partId, entryNumber);
    const auto choruses = doc->getDetails()->getArray<LyricAssignChorus>(partId, entryNumber);
    const auto sections = doc->getDetails()->getArray<LyricAssignSection>(partId, entryNumber);
    const auto sameLine = [&](const auto& candidates) {
        return std::any_of(candidates.begin(), candidates.end(), [&](const auto& candidate) {
            return candidate->getLyricTextType() == lyricType && candidate->lyricNumber == assignment.lyricNumber;
        });
    };
    if (sameLine(verses) || sameLine(choruses) || sameLine(sections)) {
        return true;
    }
    const auto hasOtherType = [&](const auto& candidates) {
        return !candidates.empty() && candidates.front()->getLyricTextType() != lyricType;
    };
    if (!hasOtherType(verses) && !hasOtherType(choruses) && !hasOtherType(sections)) {
        return false;
    }
    const auto staff = others::StaffComposite::createCurrent(doc, partId, entryInfo.getStaff(), entryInfo.getMeasure(), 0);
    if (!staff) {
        return false;
    }
    // Lyric baselines may be adjusted per system. Without a calculated layout no system holds the measure.
    SystemCmper systemId = 0;
    for (const auto& system : doc->getOthers()->getArray<others::StaffSystem>(partId)) {
        if (entryInfo.getMeasure() >= system->startMeas && entryInfo.getMeasure() < system->endMeas) {
            systemId = system->getCmper();
            break;
        }
    }
    const Evpu baseline = calcLyricBaseline(*staff, systemId, lyricType, assignment.lyricNumber);
    const auto atSameHeight = [&](const auto& candidates) {
        return std::any_of(candidates.begin(), candidates.end(), [&](const auto& candidate) {
            return candidate->getLyricTextType() != lyricType && candidate->vertOffset == assignment.vertOffset
                && calcLyricBaseline(*staff, systemId, candidate->getLyricTextType(), candidate->lyricNumber) == baseline;
        });
    };
    return atSameHeight(verses) || atSameHeight(choruses) || atSameHeight(sections);
}

EntryInfoPtr LyricAssign::calcInferredWordExtensionEndpoint() const
{
    const auto doc = getDocument();
    const auto lyricOptions = doc->getOptions()->get<options::LyricOptions>();
    const auto lyricText = getLyricText();
    if (!lyricText || syllable == 0 || syllable > lyricText->syllables.size()) {
        return {};
    }
    // Finale's eligibility rules for a word extension.
    const auto& syllableInfo = lyricText->syllables[syllable - 1];
    if (syllableInfo->hasHyphenAfter) {
        return {};
    }
    const bool hasUnderscore = syllableInfo->strippedUnderscores > 0 || syllableInfo->syllable.find('_') != std::string::npos;
    if (lyricOptions && lyricOptions->wordExtNeedUnderscore && !hasUnderscore) {
        return {};
    }

    const auto start = EntryInfoPtr::fromEntryNumber(doc, getRequestedPartId(), getEntryNumber());
    if (!start) {
        return {};
    }
    const auto endsWordExtensions = [&](const EntryInfoPtr& entryInfo) {
        if (entryInfo.getNextInFrame()) {
            return false;
        }
        const auto measure = doc->getOthers()->get<others::Measure>(getRequestedPartId(), entryInfo.getMeasure());
        return measure && measure->breakWordExt;
    };
    if (endsWordExtensions(start)) {
        return start;
    }
    EntryInfoPtr endpoint = start;
    for (auto next = start.getNextInLayer(); next; next = next.getNextInLayer()) {
        const auto entry = next->getEntry();
        if (entryEndsWordExtension(next, *this) || !entry->isNote) {
            break;
        }
        if (!entry->graceNote) {
            endpoint = next;
        }
        if (endsWordExtensions(next)) {
            return next;
        }
    }
    return endpoint;
}

EntryInfoPtr LyricAssign::calcWordExtensionEndpoint() const
{
    if (!wext) {
        return {};
    }
    const auto doc = getDocument();
    const auto lyricOptions = doc->getOptions()->get<options::LyricOptions>();
    if (!lyricOptions || !lyricOptions->useSmartWordExtensions) {
        return calcInferredWordExtensionEndpoint();
    }
    auto wordExtShapeAssigns = doc->getDetails()->getArray<SmartShapeEntryAssign>(getRequestedPartId(), getEntryNumber());
    for (const auto& assign : wordExtShapeAssigns) {
        if (auto shape = doc->getOthers()->get<others::SmartShape>(getRequestedPartId(), assign->shapeNum)) {
            if (shape->shapeType == others::SmartShape::ShapeType::WordExtension && shape->startLyricType == getLyricTextType() && shape->startLyricNum == lyricNumber) {
                if (auto endpoint = shape->endTermSeg->endPoint->calcAssociatedEntry()) {
                    return endpoint;
                }
                break;
            }
        }
    }
    // The shape is unreachable without its entry assignment, which Finale does not always save, or its end names an
    // entry that no longer exists. The inference agrees with Finale's stored shapes wherever Finale recomputes them.
    return calcInferredWordExtensionEndpoint();
}

std::optional<std::string> LyricAssign::calcDisplayNumberText() const
{
    bool showNumber = displayVerseNum;
    if (!showNumber && syllable == 1) {
        if (auto lyricOptions = getDocument()->getOptions()->get<options::LyricOptions>()) {
            switch (getLyricTextType()) {
                case LyricTextType::Verse:
                    showNumber = lyricOptions->showAutoNumbersOnVerses;
                    break;
                case LyricTextType::Chorus:
                    showNumber = lyricOptions->showAutoNumbersOnChoruses;
                    break;
                case LyricTextType::Section:
                    showNumber = lyricOptions->showAutoNumbersOnSections;
                    break;
            }
        }
    }
    if (!showNumber) {
        return std::nullopt;
    }
    return std::to_string(lyricNumber) + ".";
}

// *****************************
// ***** MeasureTextAssign *****
// *****************************

MusxInstance<others::TextBlock> MeasureTextAssign::getTextBlock() const
{
    return getDocument()->getOthers()->get<others::TextBlock>(getRequestedPartId(), block);
}

util::EnigmaParsingContext MeasureTextAssign::getRawTextCtx(Cmper forPartId) const
{
    if (auto textBlock = getTextBlock()) {
        if (const auto page = getDocument()->calcPageFromMeasure(forPartId, getCmper2())) {
            return textBlock->getRawTextCtx(forPartId, page->getCmper());
        }
    }
    return {};
}

// **********************
// ***** StaffGroup *****
// **********************

util::EnigmaParsingContext StaffGroup::getFullNameCtx() const
{
    if (auto textBlock = getDocument()->getOthers()->get<others::TextBlock>(getRequestedPartId(), fullNameId)) {
        return textBlock->getRawTextCtx(getRequestedPartId());
    }
    return {};
}

std::string StaffGroup::getFullName(util::EnigmaString::AccidentalStyle accidentalStyle) const
{
    if (auto ctx = getFullNameCtx()) {
        return ctx.getText(true, accidentalStyle);
    }
    return {};
}

util::EnigmaParsingContext StaffGroup::getAbbreviatedNameCtx() const
{
    if (auto textBlock = getDocument()->getOthers()->get<others::TextBlock>(getRequestedPartId(), abbrvNameId)) {
        return textBlock->getRawTextCtx(getRequestedPartId());
    }
    return {};
}

std::string StaffGroup::getAbbreviatedName(util::EnigmaString::AccidentalStyle accidentalStyle) const
{
    if (auto ctx = getAbbreviatedNameCtx()) {
        return ctx.getText(true, accidentalStyle);
    }
    return {};
}

MusxInstance<others::MultiStaffInstrumentGroup> StaffGroup::getMultiStaffInstGroup() const
{
    if (multiStaffGroupId) {
        if (auto retval = getDocument()->getOthers()->get<others::MultiStaffInstrumentGroup>(SCORE_PARTID, multiStaffGroupId)) {
            return retval;
        }
        MUSX_INTEGRITY_ERROR("StaffGroup " + std::to_string(getCmper2()) + " points to non-existent MultiStaffInstrumentGroup " + std::to_string(multiStaffGroupId));
    }
    return nullptr;
}

util::EnigmaParsingContext StaffGroup::getFullInstrumentNameCtx() const
{
    if (auto multiStaffGroup = getMultiStaffInstGroup()) {
        if (auto staff = multiStaffGroup->getFirstStaffInstance()) {
            return staff->getFullInstrumentNameCtx(getRequestedPartId());
        }
    }
    return getFullNameCtx();
}

std::string StaffGroup::getFullInstrumentName(util::EnigmaString::AccidentalStyle accidentalStyle) const
{
    if (auto ctx = getFullInstrumentNameCtx()) {
        return ctx.getText(true, accidentalStyle);
    }
    return {};
}

util::EnigmaParsingContext StaffGroup::getAbbreviatedInstrumentNameCtx() const
{
    if (auto multiStaffGroup = getMultiStaffInstGroup()) {
        if (auto staff = multiStaffGroup->getFirstStaffInstance()) {
            return staff->getAbbreviatedInstrumentNameCtx(getRequestedPartId());
        }
    }
    return getAbbreviatedNameCtx();
}

std::string StaffGroup::getAbbreviatedInstrumentName(util::EnigmaString::AccidentalStyle accidentalStyle) const
{
    if (auto ctx = getAbbreviatedInstrumentNameCtx()) {
        return ctx.getText(true, accidentalStyle);
    }
    return {};
}

// **************************
// ***** StaffGroupInfo *****
// **************************

StaffGroupInfo::StaffGroupInfo(const MusxInstance<StaffGroup>& staffGroup,
    const MusxInstanceList<others::StaffUsed>& inpSysStaves) : group(staffGroup), systemStaves(inpSysStaves)
{
    if (inpSysStaves.empty()) {
        throw std::logic_error("Attempt to create StaffGroupInfo with no system staves (StaffGroup " + std::to_string(staffGroup->getCmper2()) + ")");
    }
    if (const auto range = inpSysStaves.findStaffRange(group->startInst, group->endInst)) {
        startSlot = range->first;
        endSlot = range->second;
        return;
    }
    // A system omits the staves it hides, which may include the group's first or last staff. The group's
    // members are the staves from startInst through endInst in Scroll view order, so place the group on
    // the members this list contains.
    const auto scrollView = inpSysStaves.getDocument()->calcUniqueScrollViewStaves(staffGroup->getRequestedPartId());
    const auto scrollRange = scrollView.findStaffRange(group->startInst, group->endInst);
    if (!scrollRange) {
        return;
    }
    for (size_t slot = 0; slot < inpSysStaves.size(); slot++) {
        const auto scrollIndex = scrollView.getIndexForStaff(inpSysStaves[slot]->staffId);
        if (scrollIndex && *scrollIndex >= scrollRange->first && *scrollIndex <= scrollRange->second) {
            if (!startSlot) {
                startSlot = slot;
            }
            endSlot = slot;
        }
    }
}

void StaffGroupInfo::iterateStaves(MeasCmper measId, Edu eduPosition, std::function<bool(const MusxInstance<others::StaffComposite>&)> iterator) const
{
    MUSX_ASSERT_IF (!startSlot || !endSlot) {
        throw std::logic_error("StaffGroupInfo::iterateStaves called with invalid start or end slot for system staves.");
    }
    for (size_t slot = startSlot.value(); slot <= endSlot.value(); slot++) {
        MUSX_ASSERT_IF (slot >= systemStaves.size()) {
            throw std::logic_error("StaffGroupInfo::iterateStaves encounted invalid slot (" + std::to_string(slot) + ") for system staves.");
        }
        const auto& iUsed = systemStaves[slot];
        if (auto staff = others::StaffComposite::createCurrent(iUsed->getDocument(), iUsed->getRequestedPartId(), iUsed->staffId, measId, eduPosition)) {
            if (!iterator(staff)) {
                break;
            }
        } else {
            MUSX_INTEGRITY_ERROR("StaffGroupInfo::iterateStaves could not find staff " + std::to_string(iUsed->staffId) + " in slot " + std::to_string(slot));
        }
    }
}

bool StaffGroupInfo::calcIsSingleInstrumentSection(MeasCmper measureId) const
{
    const auto numGroupStaves = numStaves();
    if (!numGroupStaves || numGroupStaves.value() < 2) {
        return false;
    }

    bool hasUuid = false;
    bool isSection = true;
    std::string sectionUuid;
    std::unordered_set<StaffCmper> groupStaffIds;

    iterateStaves(measureId, 0, [&](const MusxInstance<others::StaffComposite>& staff) {
        if (!staff->hasInstrumentAssigned()) {
            isSection = false;
            return false;
        }
        if (!hasUuid) {
            sectionUuid = staff->instUuid;
            hasUuid = true;
        } else if (staff->instUuid != sectionUuid) {
            isSection = false;
            return false;
        }
        groupStaffIds.insert(staff->getCmper());
        return true;
    });

    if (!isSection || !hasUuid || groupStaffIds.size() < 2) {
        return false;
    }

    const auto doc = group->getDocument();
    const auto partId = group->getRequestedPartId();
    DeferredReference<InstrumentMap> instrumentMap;

    if (partId == SCORE_PARTID) {
        instrumentMap.bind(doc->getInstruments());
    } else {
        instrumentMap.emplace(doc->createInstrumentMap(partId));
    }

    for (const auto& instrument : *instrumentMap) {
        const auto& instInfo = instrument.second;
        if (instInfo.staves.size() != groupStaffIds.size()) {
            continue;
        }
        bool matchesInstrument = true;
        for (const auto& staff : instInfo.staves) {
            const auto staffId = staff.first;
            if (groupStaffIds.find(staffId) == groupStaffIds.end()) {
                matchesInstrument = false;
                break;
            }
        }
        if (matchesInstrument) {
            return false;
        }
    }

    return true;
}

std::vector<StaffGroupInfo> StaffGroupInfo::getGroupsAtMeasure(MeasCmper measureId, Cmper linkedPartId,
    const MusxInstanceList<others::StaffUsed>& systemStaves)
{
    if (systemStaves.empty()) {
        util::Logger::log(util::Logger::LogLevel::Info, "Attempted to find groups for empty system staves. [measure " + std::to_string(measureId)
            + ", part " + std::to_string(linkedPartId) +"] Returning an empty vector.");
        return {};
    }
    const auto doc = systemStaves.getDocument();
    auto rawGroups = doc->getDetails()->getArray<StaffGroup>(linkedPartId, doc->calcScrollViewCmper(linkedPartId));
    std::vector<StaffGroupInfo> retval;
    for (const auto& rawGroup : rawGroups) {
        if (rawGroup->startMeas <= measureId && rawGroup->endMeas >= measureId) {
            StaffGroupInfo group(rawGroup, systemStaves);
            if (group.startSlot && group.endSlot) {
                retval.emplace_back(std::move(group));
            }
        }
    }
    const auto calcBracketOffset = [](const StaffGroupInfo& info) { return info.group->bracket ? info.group->bracket->horzAdjLeft : 0; };
    std::stable_sort(retval.begin(), retval.end(), [&](const StaffGroupInfo& lhs, const StaffGroupInfo& rhs) {
        if (lhs.startSlot != rhs.startSlot) {
            return lhs.startSlot < rhs.startSlot;
        }
        if (lhs.endSlot != rhs.endSlot) {
            return lhs.endSlot > rhs.endSlot;
        }
        return calcBracketOffset(lhs) < calcBracketOffset(rhs);
    });
    return retval;
}

// ************************
// ***** TieAlterBase *****
// ************************

MusxInstance<TieAlterBase> TieAlterBase::fromNoteInfo(const NoteInfoPtr& noteInfoPtr, bool forTieEnd)
{
    const auto entry = noteInfoPtr.getEntryInfo()->getEntry();
    if (forTieEnd) {
        return entry->getDocument()->getDetails()->getForNote<TieAlterEnd>(noteInfoPtr);
    }
    return entry->getDocument()->getDetails()->getForNote<TieAlterStart>(noteInfoPtr);
}

} // namespace details
} // namespace dom
} // namespace musx
