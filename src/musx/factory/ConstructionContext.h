#pragma once

#include <optional>
#include <set>

#include "musx/dom/DocumentElement.h"
#include "musx/dom/Options.h"

namespace musx {
namespace factory {

/// @brief State shared by all factories during one document construction.
class ConstructionContext
{
public:
    /// @brief Records @p fontId if it is non-default, then returns it unchanged.
    [[nodiscard]] dom::Cmper assignFontId(dom::Cmper fontId)
    {
        registerFontId(fontId);
        return fontId;
    }

    /// @brief Records a non-default font definition ID referenced during construction.
    void registerFontId(dom::Cmper fontId)
    {
        if (fontId != dom::DEFAULT_MUSIC_FONT_ID) {
            m_referencedFontIds.insert(fontId);
        }
    }

    /// @brief Records the SMPTE start time from the "playDefs" node for use by @ref dom::options::PlaybackOptions.
    void registerSmpteStartTime(int smpteStartTime) { m_smpteStartTime = smpteStartTime; }

    /// @brief Records the SMPTE frame rate from the "playDefs" node for use by @ref dom::options::PlaybackOptions.
    void registerSmpteTimeType(dom::options::PlaybackOptions::SmpteTimeType smpteTimeType) { m_smpteTimeType = smpteTimeType; }

    /// @brief Returns the recorded SMPTE start time, if any.
    [[nodiscard]] const std::optional<int>& smpteStartTime() const { return m_smpteStartTime; }

    /// @brief Returns the recorded SMPTE frame rate, if any.
    [[nodiscard]] const std::optional<dom::options::PlaybackOptions::SmpteTimeType>& smpteTimeType() const { return m_smpteTimeType; }

private:
    friend void resolveFontDefinitions(const dom::DocumentPtr&, const ConstructionContext&);

    /// @brief Returns the recorded non-default font definition IDs.
    [[nodiscard]] const std::set<dom::Cmper>& referencedFontIds() const { return m_referencedFontIds; }

    std::set<dom::Cmper> m_referencedFontIds;
    std::optional<int> m_smpteStartTime;
    std::optional<dom::options::PlaybackOptions::SmpteTimeType> m_smpteTimeType;
};

} // namespace factory
} // namespace musx
