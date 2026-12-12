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
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "gtest/gtest.h"
#include "musx/musx.h"
#include "test_utils.h"

using namespace musx::dom;

namespace {

// A backend that implements only the pure virtual members of the XML interfaces, by forwarding to
// the pugixml backend. Every optional member therefore runs its default implementation.
class PlainAttribute : public musx::xml::IXmlAttribute
{
public:
    explicit PlainAttribute(std::shared_ptr<musx::xml::IXmlAttribute> inner) : m_inner(std::move(inner)) {}

    static std::shared_ptr<musx::xml::IXmlAttribute> wrap(std::shared_ptr<musx::xml::IXmlAttribute> inner)
    {
        return inner ? std::make_shared<PlainAttribute>(std::move(inner)) : nullptr;
    }

    std::string getName() const override { return m_inner->getName(); }
    std::string getValue() const override { return m_inner->getValue(); }
    std::shared_ptr<musx::xml::IXmlAttribute> nextAttribute() const override { return wrap(m_inner->nextAttribute()); }

private:
    std::shared_ptr<musx::xml::IXmlAttribute> m_inner;
};

class PlainElement : public musx::xml::IXmlElement
{
public:
    explicit PlainElement(musx::xml::XmlElementPtr inner) : m_inner(std::move(inner)) {}

    static musx::xml::XmlElementPtr wrap(musx::xml::XmlElementPtr inner)
    {
        return inner ? std::make_shared<PlainElement>(std::move(inner)) : nullptr;
    }

    std::string getTagName() const override { return m_inner->getTagName(); }
    std::string getText() const override { return m_inner->getText(); }
    std::shared_ptr<musx::xml::IXmlAttribute> getFirstAttribute() const override
    {
        return PlainAttribute::wrap(m_inner->getFirstAttribute());
    }
    std::shared_ptr<musx::xml::IXmlAttribute> findAttribute(const std::string& name) const override
    {
        return PlainAttribute::wrap(m_inner->findAttribute(name));
    }
    musx::xml::XmlElementPtr getFirstChildElement(const std::string& tagName = {}) const override
    {
        return wrap(m_inner->getFirstChildElement(tagName));
    }
    musx::xml::XmlElementPtr getNextSibling(const std::string& tagName = {}) const override
    {
        return wrap(m_inner->getNextSibling(tagName));
    }
    musx::xml::XmlElementPtr getPreviousSibling(const std::string& tagName = {}) const override
    {
        return wrap(m_inner->getPreviousSibling(tagName));
    }
    musx::xml::XmlElementPtr getParent() const override { return wrap(m_inner->getParent()); }

private:
    musx::xml::XmlElementPtr m_inner;
};

class PlainDocument : public musx::xml::IXmlDocument
{
public:
    void loadFromBuffer(const char* data, size_t size) override { m_inner.loadFromBuffer(data, size); }
    void loadFromString(const std::string& xmlContent) override { m_inner.loadFromString(xmlContent); }
    musx::xml::XmlElementPtr getRootElement() const override { return PlainElement::wrap(m_inner.getRootElement()); }

private:
    musx::xml::pugi::Document m_inner;
};

constexpr const char* kSampleXml =
    R"(<root a="1" b=" 2 "><first>text</first><second/><third c="x">5</third><fourth><inner/></fourth></root>)";

std::vector<std::string> childTagsBySibling(const musx::xml::XmlElementPtr& parent)
{
    std::vector<std::string> result;
    for (auto child = parent->getFirstChildElement(); child; child = child->getNextSibling()) {
        result.push_back(child->getTagName());
    }
    return result;
}

std::vector<std::string> childTagsByCallback(const musx::xml::XmlElementPtr& parent)
{
    std::vector<std::string> result;
    parent->forEachChildElement([&](const musx::xml::XmlElementPtr& child) {
        result.push_back(child->getTagName());
    });
    return result;
}

template <typename XmlDocumentType>
void expectOptionalMembersMatchRequiredMembers()
{
    SCOPED_TRACE(typeid(XmlDocumentType).name());
    XmlDocumentType document;
    document.loadFromString(std::string(kSampleXml));
    const auto root = document.getRootElement();
    ASSERT_TRUE(root);

    EXPECT_EQ(childTagsByCallback(root), childTagsBySibling(root));
    for (auto child = root->getFirstChildElement(); child; child = child->getNextSibling()) {
        EXPECT_EQ(childTagsByCallback(child), childTagsBySibling(child)) << child->getTagName();
        EXPECT_EQ(child->getTagNameDirect(), child->getTagName());
        EXPECT_EQ(child->getTextDirect(), child->getText()) << child->getTagName();
    }

    // A returned StringResult remains valid after the element that produced it is destroyed.
    const musx::xml::StringResult firstTag = root->getFirstChildElement()->getTagNameDirect();
    const musx::xml::StringResult firstText = root->getFirstChildElement()->getTextDirect();
    EXPECT_EQ(firstTag, "first");
    EXPECT_EQ(firstText, "text");

    const auto a = root->findAttributeValue("a");
    ASSERT_TRUE(a.has_value());
    EXPECT_EQ(*a, "1");
    const auto b = root->findAttributeValue("b");
    ASSERT_TRUE(b.has_value());
    EXPECT_EQ(*b, " 2 ");
    EXPECT_FALSE(root->findAttributeValue("missing").has_value());

    const auto attribute = root->findAttribute("b");
    ASSERT_TRUE(attribute);
    EXPECT_EQ(attribute->getValueDirect(), attribute->getValue());
    EXPECT_EQ(attribute->template getValueAs<int>(), 2);
    EXPECT_EQ(root->getFirstChildElement("third")->template getTextAs<int>(), 5);
}

struct EntrySummary
{
    Edu duration{};
    size_t noteCount{};
    bool operator==(const EntrySummary& other) const
    {
        return duration == other.duration && noteCount == other.noteCount;
    }
};

std::map<EntryNumber, EntrySummary> summarizeEntries(const DocumentPtr& document)
{
    std::map<EntryNumber, EntrySummary> result;
    document->getEntries()->iterateRawEntries([&](const auto& entry) {
        result.emplace(entry->getEntryNumber(), EntrySummary{entry->duration, entry->notes.size()});
        return true;
    });
    return result;
}

std::vector<Evpu> measureWidths(const DocumentPtr& document)
{
    std::vector<Evpu> result;
    for (const auto& measure : document->getOthers()->getAllSources<others::Measure>()) {
        result.push_back(measure->width);
    }
    return result;
}

} // namespace

TEST(XmlInterfaceDefaults, OptionalMembersMatchRequiredMembers)
{
    expectOptionalMembersMatchRequiredMembers<PlainDocument>();
    expectOptionalMembersMatchRequiredMembers<musx::xml::pugi::Document>();
    expectOptionalMembersMatchRequiredMembers<musx::xml::tinyxml2::Document>();
    expectOptionalMembersMatchRequiredMembers<musx::xml::rapidxml::Document>();
}

TEST(XmlInterfaceDefaults, ImportThroughDefaultsMatchesBackendOverrides)
{
    for (const char* fileName : {"part_page.enigmaxml", "entrypart.enigmaxml", "voiced-parts.enigmaxml"}) {
        SCOPED_TRACE(fileName);
        std::vector<char> xml;
        musxtest::readFile(musxtest::getInputPath() / fileName, xml);
        const auto viaDefaults = musx::factory::DocumentFactory::create<PlainDocument>(xml);
        const auto viaOverrides = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);
        ASSERT_TRUE(viaDefaults);
        ASSERT_TRUE(viaOverrides);

        EXPECT_FALSE(measureWidths(viaOverrides).empty());
        EXPECT_EQ(measureWidths(viaDefaults), measureWidths(viaOverrides));
        EXPECT_EQ(viaDefaults->getOthers()->getAllSources<others::StaffUsed>().size(),
            viaOverrides->getOthers()->getAllSources<others::StaffUsed>().size());
        EXPECT_EQ(viaDefaults->getOthers()->getAllSources<others::PartDefinition>().size(),
            viaOverrides->getOthers()->getAllSources<others::PartDefinition>().size());
        EXPECT_EQ(viaDefaults->getDetails()->getAllSources<details::GFrameHold>().size(),
            viaOverrides->getDetails()->getAllSources<details::GFrameHold>().size());
        EXPECT_FALSE(summarizeEntries(viaOverrides).empty());
        EXPECT_EQ(summarizeEntries(viaDefaults), summarizeEntries(viaOverrides));
    }
}
