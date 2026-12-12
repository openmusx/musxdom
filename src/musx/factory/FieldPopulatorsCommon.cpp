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
#include "musx/musx.h"
#include "musx/factory/FactoryBase.h"
#include "musx/factory/FieldPopulatorsOthers.h"

#ifndef DOXYGEN_SHOULD_IGNORE_THIS

namespace musx {
namespace factory {

using namespace ::musx::xml;
using namespace ::musx::dom::others;

MUSX_XML_ENUM_MAPPING(AlignJustify, {
    {"left", AlignJustify::Left},
    {"center", AlignJustify::Center},
    {"right", AlignJustify::Right},
});

MUSX_XML_ENUM_MAPPING(DateFormat, {
    // {"short", DateFormat::Short}, // default value may not appear in the XML
    {"long",   DateFormat::Long},
    {"abbrev", DateFormat::Abbrev}
});

MUSX_XML_ENUM_MAPPING(ShapeDirection, {
    {"automatic", ShapeDirection::Automatic},
    {"over", ShapeDirection::Over},
    {"under", ShapeDirection::Under}
});

MUSX_XML_ENUM_MAPPING(LyricTextType, {
    {"verse", LyricTextType::Verse},
    {"chorus", LyricTextType::Chorus},
    {"section", LyricTextType::Section},
});

MUSX_XML_ENUM_MAPPING(ShowClefMode, {
    // {"whenNeeded", ShowClefMode::WhenNeeded}, this is the default and may never appear in the xml
    {"hidden", ShowClefMode::Never},
    {"forced", ShowClefMode::Always}
});

MUSX_XML_ENUM_MAPPING(StemDirection, {
    // {"default", StemDirection::Default}, // this is the default and may not occur in the XML
    {"alwaysUp", StemDirection::AlwaysUp},
    {"alwaysDown", StemDirection::AlwaysDown},
});

#ifndef DOXYGEN_SHOULD_IGNORE_THIS
void populateFontEfx(ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<dom::FontInfo>& i)
{
    e->forEachChildElement([&](const XmlElementPtr& efxChild) {
        const auto efxName = efxChild->getTagNameDirect();
        if (efxName == "bold") {
            i->bold = true;
        } else if (efxName == "italic") {
            i->italic = true;
        } else if (efxName == "underline") {
            i->underline = true;
        } else if (efxName == "strikeout") {
            i->strikeout = true;
        } else if (efxName == "absolute") {
            i->absolute = true;
        } else if (efxName == "hidden") {
            i->hidden = true;
        }
    });
}
#endif // DOXYGEN_SHOULD_IGNORE_THIS

} // namespace factory

namespace dom {

using namespace musx::xml;
using namespace ::musx::factory;

MUSX_XML_ELEMENT_ARRAY(FontInfo, {
    {"fontID", [](ConstructionContext& c, const XmlElementPtr& e, const std::shared_ptr<dom::FontInfo>& i) { populateFontId(c, e, i->fontId); }},
    {"fontSize", [](ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<dom::FontInfo>& i) { i->fontSize = e->getTextAs<int>(); }},
    {"efx", factory::populateFontEfx },
});

MUSX_XML_ELEMENT_ARRAY(KeySignature, {
    {"key", [](ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<KeySignature>& i) { i->key = e->getTextAs<Cmper>(); }},
    {"keyless", [](ConstructionContext& c, const XmlElementPtr& e, const std::shared_ptr<KeySignature>& i) { i->keyless = populateBoolean(c, e, i); }},
    {"hideKeySigShowAccis", [](ConstructionContext& c, const XmlElementPtr& e, const std::shared_ptr<KeySignature>& i) { i->hideKeySigShowAccis = populateBoolean(c, e, i); }},
});

MUSX_XML_ELEMENT_ARRAY(OthersName, {
    {"name", [](ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<OthersName>& i) { i->name = e->getText(); }},
});

namespace others {

MUSX_XML_ELEMENT_ARRAY(Enclosure, {
    {"xAdd", [](ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<Enclosure>& i) { i->xAdd = e->getTextAs<Evpu>(); }},
    {"yAdd", [](ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<Enclosure>& i) { i->yAdd = e->getTextAs<Evpu>(); }},
    {"xMargin", [](ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<Enclosure>& i) { i->xMargin = e->getTextAs<Evpu>(); }},
    {"yMargin", [](ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<Enclosure>& i) { i->yMargin = e->getTextAs<Evpu>(); }},
    {"lineWidth", [](ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<Enclosure>& i) { i->lineWidth = e->getTextAs<Efix>(); }},
    {"sides", [](ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<Enclosure>& i) { i->shape = toEnum<Enclosure::Shape>(e->getTextAs<uint8_t>()); }},
    {"cornerRadius", [](ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<Enclosure>& i) { i->cornerRadius = e->getTextAs<Efix>(); }},
    {"fixedSize", [](ConstructionContext& c, const XmlElementPtr& e, const std::shared_ptr<Enclosure>& i) { i->fixedSize = populateBoolean(c, e, i); }},
    {"equalAspect", [](ConstructionContext& c, const XmlElementPtr& e, const std::shared_ptr<Enclosure>& i) { i->equalAspect = populateBoolean(c, e, i); }},
    {"notTall", [](ConstructionContext& c, const XmlElementPtr& e, const std::shared_ptr<Enclosure>& i) { i->notTall = populateBoolean(c, e, i); }},
    {"opaque", [](ConstructionContext& c, const XmlElementPtr& e, const std::shared_ptr<Enclosure>& i) { i->opaque = populateBoolean(c, e, i); }},
    {"roundCorners", [](ConstructionContext& c, const XmlElementPtr& e, const std::shared_ptr<Enclosure>& i) { i->roundCorners = populateBoolean(c, e, i); }},
});

MUSX_XML_ELEMENT_ARRAY(EnigmaMusicRange, {
    {"startMeas", [](ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<EnigmaMusicRange>& i) { i->startMeas = e->getTextAs<MeasCmper>(); }},
    {"startEdu", [](ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<EnigmaMusicRange>& i) { i->startEdu = e->getTextAs<Edu>(); }},
    {"endMeas", [](ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<EnigmaMusicRange>& i) { i->endMeas = e->getTextAs<MeasCmper>(); }},
    {"endEdu", [](ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<EnigmaMusicRange>& i) { i->endEdu = e->getTextAs<Edu>(); }},
});

MUSX_XML_ELEMENT_ARRAY(NamePositioning, {
    {"horzOff", [](ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<NamePositioning>& i) { i->horzOff = e->getTextAs<Evpu>(); }},
    {"vertOff", [](ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<NamePositioning>& i) { i->vertOff = e->getTextAs<Evpu>(); }},
    {"justify", [](ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<NamePositioning>& i) { i->justify = toEnum<AlignJustify>(e); }},
    {"indivPos", [](ConstructionContext& c, const XmlElementPtr& e, const std::shared_ptr<NamePositioning>& i) { i->indivPos = populateBoolean(c, e, i); }},
    {"halign", [](ConstructionContext&, const XmlElementPtr& e, const std::shared_ptr<NamePositioning>& i) { i->hAlign = toEnum<AlignJustify>(e); }},
    {"expand", [](ConstructionContext& c, const XmlElementPtr& e, const std::shared_ptr<NamePositioning>& i) { i->expand = populateBoolean(c, e, i); }},
    {"hidden", [](ConstructionContext& c, const XmlElementPtr& e, const std::shared_ptr<NamePositioning>& i) { i->hidden = populateBoolean(c, e, i); }},
});

} // namespace others
} // namespace dom
} // namespace musx

#endif // DOXYGEN_SHOULD_IGNORE_THIS
