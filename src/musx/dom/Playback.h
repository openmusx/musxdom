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

#include <array>
#include <memory>
#include <string>
#include <string_view>

#include "BaseClasses.h"

namespace musx {
namespace dom {
namespace others {

/**
 * @class HumanPlaybackOptions
 * @brief The Human Playback style selected for the document, and the settings of a custom style.
 *
 * The document's instance has cmper 1. The members other than #selectedPreset are the settings of
 * #Preset::Custom. Quoted names are labels from the "Custom Style" dialog.
 *
 * This class is identified by the XML node name "hpOptions".
 */
class HumanPlaybackOptions : public OthersBase
{
public:
    /** @brief Constructor function. */
    explicit HumanPlaybackOptions(const DocumentWeakPtr& document, Cmper partId, ShareMode shareMode, Cmper cmper)
        : OthersBase(document, partId, shareMode, cmper) {}

    /**
     * @enum Preset
     * @brief The Human Playback styles.
     */
    enum class Preset
    {
        None,               ///< Human Playback is off.
        Classical,          ///< (xml value is "classical")
        Romantic,           ///< (xml value is "romantic")
        Baroque,            ///< (xml value is "baroque")
        Jazz,               ///< (xml value is "jazz")
        Rock,               ///< (xml value is "rock")
        Blues,              ///< (xml value is "blues")
        TwentyFirstCentury, ///< (xml value is "21stCentury")
        Custom,             ///< The style is defined by the other members of this class. (xml value is "custom")
        LightWaltz,         ///< (xml value is "lightWaltz")
        VienneseWaltz,      ///< (xml value is "vienneseWaltz")
        Latin,              ///< (xml value is "latin")
        Samba,              ///< (xml value is "samba")
        Funk,               ///< (xml value is "funk")
        Ballad,             ///< (xml value is "ballad")
        Reggae,             ///< (xml value is "reggae")
        Pop,                ///< (xml value is "pop")
        Standard,           ///< (xml value is "standard")
        MarchingBand        ///< (xml value is "marchingBand")
    };

    Preset selectedPreset{};             ///< The selected Human Playback style.
    bool pedalMarkings{};                ///< "Pedal Markings"
    bool interpretSlurs{};               ///< "Slurs"
    bool interpretHairpins{};            ///< "Hairpins & Dynamics"
    bool interpretGlissandiAndBends{};   ///< "Glissandi & Bends"
    bool interpretAccRallTexts{};        ///< "Tempo Changes"
    bool interpretFermatas{};            ///< "Fermatas"
    bool interpretFinalBars{};           ///< "Final Bars"
    bool interpretOrnaments{};           ///< "Ornaments & Tremolos"
    bool emphasizeShortSyncops{};        ///< "Short Syncopation & Off Beats"
    bool automaticPedaling{};            ///< "Automatic Piano Pedaling"
    bool automaticPanning{};             ///< Whether panning is automatic.
    bool stringHarmonics{};              ///< "Play String Harmonics"
    bool adjustDottedEighth{};           ///< "Adjust Dotted 8th-16th / Triplet"
    bool adjustLonger{};                 ///< Whether #adjustDottedEighth lengthens the dotted note rather than shortening it.
    bool baroqueStyle{};                 ///< "Baroque Ornaments & Grace Notes"
    bool automaticEspressivo{};          ///< "Automatic Expression"
    bool detectAccompaniment{};          ///< "Soften Accompaniment"
    bool adjustChordBalance{};           ///< "Chord Balance"
    bool softenBasses{};                 ///< "Soften Piano Basses"
    bool autoDetectSolo{};               ///< "Detect Solo Instruments"
    bool vienneseWaltzFeel{};            ///< "Viennese Waltz Feel"
    bool interpretCadences{};            ///< "Interpret Harmonic Cadences"
    bool strumChords{};                  ///< "Strum Plucked String Chords"
    bool exactDrumRolls{};               ///< "Play 32nd Note Rolls Exactly"
    int rhythmicFeel{};                  ///< "Rhythmic Feel"
    int rhythmicAccents{};               ///< "Rhythmic Accents"
    int rubato{};                        ///< "Rubato"
    int reverb{};                        ///< The reverb setting.
    int swing{};                         ///< "Swing"
    int mood{};                          ///< "Mood"

    constexpr static Cmper DocumentCmper = 1; ///< The cmper of the instance that applies to the document.

    constexpr static std::string_view XmlNodeName = "hpOptions"; ///< The XML node name for this type.
    static const xml::XmlElementArray<HumanPlaybackOptions>& xmlMappingArray(); ///< Required for musx::factory::FieldPopulator.
};

/**
 * @class PlaybackDataOptions
 * @brief Options controlling which kinds of data are played back, and how playback is synchronized.
 *
 * The document's instance has cmper 0. The xml nodes `<smpteTimeType>` and `<smpteStartTime>` are not represented here.
 * They supply @ref options::PlaybackOptions::smpteTimeType and @ref options::PlaybackOptions::smpteStartTime when the
 * "playbackOptions" node omits them.
 *
 * This class is identified by the XML node name "playDefs".
 */
class PlaybackDataOptions : public OthersBase
{
public:
    /** @brief Constructor function. */
    explicit PlaybackDataOptions(const DocumentWeakPtr& document, Cmper partId, ShareMode shareMode, Cmper cmper)
        : OthersBase(document, partId, shareMode, cmper) {}

    /**
     * @enum ExpressionState
     * @brief How the expression state is established when playback starts.
     */
    enum class ExpressionState
    {
        Chase,      ///< (Default value may not appear in xml.)
        New,        ///< (xml value is "new")
        UseBuffer   ///< (xml value is "useBuf")
    };

    /**
     * @enum TimeFormat
     * @brief The time format displayed in the Playback Controls.
     */
    enum class TimeFormat
    {
        Real,   ///< Real time. (Default value may not appear in xml.)
        Smpte   ///< SMPTE time.
    };

    /**
     * @enum SyncMode
     * @brief The source to which playback is synchronized.
     */
    enum class SyncMode
    {
        Internal,           ///< Internal synchronization. (Default value may not appear in xml.)
        None,               ///< No synchronization.
        ExternalMidiClock,  ///< External MIDI clock.
        ExternalMtc,        ///< External MIDI time code.
        ExternalTap         ///< External tap.
    };

    ExpressionState expressionState{};  ///< How the expression state is established. (xml node is `<exprState>`)
    TimeFormat timeFormat{};            ///< Time format of the Playback Controls. (xml node is `<pbcTimeFormat>`)
    SyncMode syncMode{};                ///< Synchronization source. (xml node is `<playSyncMode>`)
    bool sendMidiSyncPatchChanges{};    ///< Whether to send patch changes with MIDI sync.
    bool sendMidiSyncContinuousData{};  ///< Whether to send continuous data with MIDI sync.
    bool resetRepeats{};                ///< Whether to reset repeats when playback starts.
    bool scrollingPlayback{};           ///< Whether the view scrolls during playback.
    bool midiExpressions{};             ///< Whether to play continuous data captured in the MIDI tool.
    bool tempoChanges{};                ///< Whether to play @ref TempoChange values.
    bool sendPatchesBeforePlay{};       ///< Whether to send patches before playback starts.
    bool noteDurations{};               ///< Whether to play captured note durations.
    bool keyVelocities{};               ///< Whether to play captured key velocities.
    int movieStartTimeInMovie{};        ///< Start time within the movie.
    int movieStartTimeInDoc{};          ///< Start time of the movie within the document.

    constexpr static Cmper DocumentCmper = 0; ///< The cmper of the instance that applies to the document.

    constexpr static std::string_view XmlNodeName = "playDefs"; ///< The XML node name for this type.
    static const xml::XmlElementArray<PlaybackDataOptions>& xmlMappingArray(); ///< Required for musx::factory::FieldPopulator.
};

/**
 * @class PlaybackRoute
 * @brief Defines the playback destination assigned to one or more staff playback streams.
 *
 * The cmper is the one-based playback route ID. @ref StaffPlayData::PlaybackSettings stores
 * the corresponding route as a zero-based index.
 *
 * This class is identified by the XML node name "playbackRoute".
 */
class PlaybackRoute : public OthersBase
{
public:
    /** @brief Constructor function. */
    explicit PlaybackRoute(const DocumentWeakPtr& document, Cmper partId, ShareMode shareMode, Cmper cmper)
        : OthersBase(document, partId, shareMode, cmper) {}

    int virtualChannel{};                       ///< The zero-based virtual MIDI channel. (xml node is `<virtChannel>`)
    std::string patchType;                      ///< The encoding used for the MIDI bank and patch values.
    int patch{};                                ///< The MIDI patch or program value.
    int midiBankSelectLeastSignificantByte{};   ///< The MIDI Bank Select least-significant-byte value. (xml node is `<lsb>`)
    int midiBankSelectMostSignificantByte{};    ///< The MIDI Bank Select most-significant-byte value. (xml node is `<msb>`)
    Cmper percussionMapId{};                    ///< The percussion map reference ID. (xml node is `<percMapRefID>`)
    std::string soundUuid;                      ///< The UUID of the sound assigned to the route. (xml node is `<soundUUID>`)

    constexpr static std::string_view XmlNodeName = "playbackRoute"; ///< The XML node name for this type.
    static const xml::XmlElementArray<PlaybackRoute>& xmlMappingArray(); ///< Required for musx::factory::FieldPopulator.
};

/**
 * @class PlaybackRouteName
 * @brief Contains the display name of a playback route.
 *
 * The cmper is the one-based playback route ID and identifies the corresponding @ref PlaybackRoute.
 * Finale commonly stores the name of the playback device or software instrument, such as an audio-unit
 * or VST player, rather than the name of the musical instrument on the staff.
 *
 * This class is identified by the XML node name "playbackRouteName".
 */
class PlaybackRouteName : public OthersBase
{
public:
    /** @brief Constructor function. */
    explicit PlaybackRouteName(const DocumentWeakPtr& document, Cmper partId, ShareMode shareMode, Cmper cmper)
        : OthersBase(document, partId, shareMode, cmper) {}

    std::string name; ///< The playback route display name.

    constexpr static std::string_view XmlNodeName = "playbackRouteName"; ///< The XML node name for this type.
    static const xml::XmlElementArray<PlaybackRouteName>& xmlMappingArray(); ///< Required for musx::factory::FieldPopulator.
};

/**
 * @class StaffPlayData
 * @brief Defines playback routing, velocity control, and enablement for a staff's playback streams.
 *
 * The cmper is the staff ID. Separate settings are stored for chords, MIDI expressions, and each
 * supported notation layer.
 *
 * This class is identified by the XML node name "staffPlayData".
 */
class StaffPlayData : public OthersBase
{
public:
    /**
     * @enum VelocityControlFunction
     * @brief Specifies how a playback stream's velocity-control level is applied.
     */
    enum class VelocityControlFunction
    {
        Absolute, ///< Replaces the existing playback velocity with the configured level.
        Relative, ///< Adjusts the existing playback velocity by the configured level.
    };

    /**
     * @class VelocityControl
     * @brief Defines whether and how velocity control is applied to a playback stream.
     */
    class VelocityControl : public ContainedClassBase
    {
    public:
        using ContainedClassBase::ContainedClassBase;

        bool controlOn{};                   ///< Whether velocity control is enabled.
        VelocityControlFunction function{}; ///< How the velocity-control level is applied.

        static const xml::XmlElementArray<VelocityControl>& xmlMappingArray(); ///< Required for musx::factory::FieldPopulator.
    };

    /**
     * @class PlaybackSettings
     * @brief Defines the route and playback behavior for one staff playback stream.
     */
    class PlaybackSettings : public ContainedClassBase
    {
    public:
        using ContainedClassBase::ContainedClassBase;

        int playbackRouteIndex{};                    ///< Zero-based index of the route; the corresponding route cmper is this value plus one. (xml node is `<playbackRouteNum>`)
        int velocityControlLevel{};                  ///< The velocity-control level. (xml node is `<velControlLevel>`)
        std::shared_ptr<VelocityControl> velocityControl; ///< The velocity-control behavior, if present. (xml node is `<velControlSaveFlags>`)
        bool play{};                                 ///< Whether this playback stream is enabled.
        bool solo{};                                 ///< Whether this playback stream is soloed.

        /// @brief Returns the one-based cmper of the playback route referenced by #playbackRouteIndex.
        Cmper getPlaybackRouteId() const
        { return static_cast<Cmper>(playbackRouteIndex + 1); }

        static const xml::XmlElementArray<PlaybackSettings>& xmlMappingArray(); ///< Required for musx::factory::FieldPopulator.
    };

    /** @brief Constructor function. */
    explicit StaffPlayData(const DocumentWeakPtr& document, Cmper partId, ShareMode shareMode, Cmper cmper)
        : OthersBase(document, partId, shareMode, cmper) {}

    std::shared_ptr<PlaybackSettings> chords;          ///< Playback settings for chord symbols, if present.
    std::shared_ptr<PlaybackSettings> midiExpressions; ///< Playback settings for MIDI expressions, if present.
    std::array<std::shared_ptr<PlaybackSettings>, MAX_LAYERS> layers; ///< Playback settings for each supported notation layer.

    constexpr static std::string_view XmlNodeName = "staffPlayData"; ///< The XML node name for this type.
    static const xml::XmlElementArray<StaffPlayData>& xmlMappingArray(); ///< Required for musx::factory::FieldPopulator.
};

} // namespace others
} // namespace dom
} // namespace musx
