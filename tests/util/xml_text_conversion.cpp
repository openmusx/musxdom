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
#include <cstdint>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "gtest/gtest.h"
#include "musx/musx.h"
#include "test_utils.h"

namespace {

class FixedTextElement : public musx::xml::IXmlElement
{
public:
    explicit FixedTextElement(std::string text) : m_text(std::move(text)) {}
    std::string getTagName() const override { return "value"; }
    std::string getText() const override { return m_text; }
    std::shared_ptr<musx::xml::IXmlAttribute> getFirstAttribute() const override { return nullptr; }
    std::shared_ptr<musx::xml::IXmlAttribute> findAttribute(const std::string&) const override { return nullptr; }
    musx::xml::XmlElementPtr getFirstChildElement(const std::string& = {}) const override { return nullptr; }
    musx::xml::XmlElementPtr getNextSibling(const std::string& = {}) const override { return nullptr; }
    musx::xml::XmlElementPtr getPreviousSibling(const std::string& = {}) const override { return nullptr; }
    musx::xml::XmlElementPtr getParent() const override { return nullptr; }

private:
    std::string m_text;
};

class FixedValueAttribute : public musx::xml::IXmlAttribute
{
public:
    explicit FixedValueAttribute(std::string value) : m_value(std::move(value)) {}
    std::string getName() const override { return "value"; }
    std::string getValue() const override { return m_value; }
    std::shared_ptr<musx::xml::IXmlAttribute> nextAttribute() const override { return nullptr; }

private:
    std::string m_value;
};

// The stream-based conversion that getTextAs and getValueAs used for every type before integers
// gained a dedicated parser. Integer results must match it exactly.
template <typename T>
std::optional<T> streamConversion(const std::string& text)
{
    std::istringstream iss(musx::xml::trim(text));
    T value{};
    if (!(iss >> value)) {
        return std::nullopt;
    }
    return value;
}

template <typename T>
std::optional<T> textConversion(const std::string& text)
{
    try {
        return FixedTextElement(text).getTextAs<T>();
    } catch (const std::invalid_argument&) {
        return std::nullopt;
    }
}

template <typename T>
std::optional<T> attributeConversion(const std::string& text)
{
    try {
        return FixedValueAttribute(text).getValueAs<T>();
    } catch (const std::invalid_argument&) {
        return std::nullopt;
    }
}

const std::vector<std::string>& conversionInputs()
{
    static const std::vector<std::string> inputs = {
        "0", "1", "-1", "+1", "007", "-007", " 42 ", "\n\t42\n", "42abc", "4 2", "1.5", "-1.5", "1e3",
        "0x10", "+", "-", "+-1", "-+1", "--1", "++1", "abc", "- 1", "+ 1",
        "127", "128", "-128", "-129", "255", "256",
        "32767", "32768", "-32768", "-32769", "65535", "65536", "-65535", "-65536",
        "2147483647", "2147483648", "-2147483648", "-2147483649", "4294967295", "4294967296", "-4294967295",
        "9223372036854775807", "9223372036854775808", "-9223372036854775808", "-9223372036854775809",
        "18446744073709551615", "18446744073709551616", "-18446744073709551615", "99999999999999999999999",
    };
    return inputs;
}

template <typename T>
void expectMatchesStreamConversion()
{
    for (const auto& input : conversionInputs()) {
        const auto expected = streamConversion<T>(input);
        EXPECT_EQ(textConversion<T>(input), expected) << "getTextAs input [" << input << "]";
        EXPECT_EQ(attributeConversion<T>(input), expected) << "getValueAs input [" << input << "]";
    }
}

} // namespace

TEST(XmlTextConversion, IntegersMatchStreamConversion)
{
    expectMatchesStreamConversion<int>();
    expectMatchesStreamConversion<unsigned>();
    expectMatchesStreamConversion<std::int16_t>();
    expectMatchesStreamConversion<std::uint16_t>();
    expectMatchesStreamConversion<std::int32_t>();
    expectMatchesStreamConversion<std::uint32_t>();
    expectMatchesStreamConversion<std::int64_t>();
    expectMatchesStreamConversion<std::uint64_t>();
    expectMatchesStreamConversion<long>();
    expectMatchesStreamConversion<unsigned long>();
    expectMatchesStreamConversion<long long>();
    expectMatchesStreamConversion<unsigned long long>();
    expectMatchesStreamConversion<std::size_t>();
    expectMatchesStreamConversion<musx::dom::Cmper>();
    expectMatchesStreamConversion<musx::dom::Inci>();
    expectMatchesStreamConversion<musx::dom::Evpu>();
    expectMatchesStreamConversion<musx::dom::Efix>();
    expectMatchesStreamConversion<musx::dom::Edu>();
    expectMatchesStreamConversion<musx::dom::EntryNumber>();
}

TEST(XmlTextConversion, CharacterTypesConvertThroughInt)
{
    for (const auto& input : conversionInputs()) {
        const auto asInt = streamConversion<int>(input);
        const auto expected = asInt ? std::optional<char32_t>(char32_t(*asInt)) : std::nullopt;
        EXPECT_EQ(textConversion<char32_t>(input), expected) << "input [" << input << "]";
        const auto expected8 = asInt ? std::optional<std::uint8_t>(std::uint8_t(*asInt)) : std::nullopt;
        EXPECT_EQ(textConversion<std::uint8_t>(input), expected8) << "input [" << input << "]";
    }
}

TEST(XmlTextConversion, EmptyTextReturnsDefault)
{
    EXPECT_EQ(FixedTextElement("").getTextAs<int>(7), 7);
    EXPECT_EQ(FixedTextElement("  \n ").getTextAs<musx::dom::Cmper>(3), 3);
    EXPECT_EQ(FixedTextElement("").getTextAs<double>(1.5), 1.5);
}

TEST(XmlTextConversion, FloatingPointAndBoolUnchanged)
{
    EXPECT_DOUBLE_EQ(FixedTextElement(" 1.25 ").getTextAs<double>(), 1.25);
    EXPECT_THROW(FixedTextElement("abc").getTextAs<double>(), std::invalid_argument);
    EXPECT_TRUE(FixedValueAttribute("TRUE").getValueAs<bool>());
    EXPECT_FALSE(FixedValueAttribute("false").getValueAs<bool>());
    EXPECT_THROW(FixedValueAttribute("1").getValueAs<bool>(), std::invalid_argument);
}
