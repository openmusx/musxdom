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
#pragma once

#include <string>
#include <string_view>
#include <memory>
#include <vector>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <charconv>
#include <cctype>
#include <functional>
#include <limits>
#include <optional>
#include <system_error>
#include <type_traits>
#include <utility>
#include <variant>

// Do not add header dependencies from musx.

namespace musx {

namespace factory {
class ConstructionContext;
} // factory

/**
 * @namespace musx::xml
 * @brief Provides interfaces and optional implementations for traversing XML.
 */
namespace xml {

/**
 * @brief Exception for load xml error.
 */
class load_error : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

#ifndef DOXYGEN_SHOULD_IGNORE_THIS
/** @brief trims whitespace from a string */
inline std::string trim(const std::string& str)
{
    auto start = std::find_if_not(str.begin(), str.end(), ::isspace);
    auto end = std::find_if_not(str.rbegin(), str.rend(), ::isspace).base();
    return (start < end) ? std::string(start, end) : std::string();
}

namespace detail {

/** @brief Returns a view of @p str without leading or trailing whitespace. */
inline std::string_view trimView(std::string_view str)
{
    const auto isSpace = [](char ch) { return std::isspace(static_cast<unsigned char>(ch)) != 0; };
    std::size_t start = 0;
    while (start < str.size() && isSpace(str[start])) {
        ++start;
    }
    std::size_t end = str.size();
    while (end > start && isSpace(str[end - 1])) {
        --end;
    }
    return str.substr(start, end - start);
}

/** @brief True for integer types converted by @ref parseInteger rather than by a stream. */
template <typename T>
inline constexpr bool isFastIntegerV = std::is_integral_v<T>
    && !std::is_same_v<T, bool>
    && !std::is_same_v<T, char> && !std::is_same_v<T, signed char> && !std::is_same_v<T, unsigned char>
    && !std::is_same_v<T, wchar_t> && !std::is_same_v<T, char16_t> && !std::is_same_v<T, char32_t>;

/**
 * @brief Parses a decimal integer the way `std::istream >> value` does for trimmed input.
 * @details An optional leading `+` or `-` is followed by at least one digit. Parsing stops at
 * the first character that is not a digit. For an unsigned @p T, a leading `-` negates the
 * parsed magnitude in @p T, as the standard stream extraction does.
 * @return false if there is no digit or the value does not fit in @p T.
 */
template <typename T>
bool parseInteger(std::string_view text, T& result)
{
    static_assert(isFastIntegerV<T>);
    const char* first = text.data();
    const char* const last = first + text.size();
    const bool negate = first != last && *first == '-';
    if (first != last && (*first == '+' || *first == '-')) {
        ++first;
    }
    if (first == last || *first < '0' || *first > '9') {
        return false;
    }
    if constexpr (std::is_signed_v<T>) {
        long long value = 0;
        // Re-include the minus sign so that the most negative value parses without overflow.
        const char* const start = negate ? first - 1 : first;
        const auto [ptr, ec] = std::from_chars(start, last, value);
        (void)ptr;
        if (ec != std::errc()
            || value < static_cast<long long>((std::numeric_limits<T>::min)())
            || value > static_cast<long long>((std::numeric_limits<T>::max)())) {
            return false;
        }
        result = static_cast<T>(value);
    } else {
        unsigned long long magnitude = 0;
        const auto [ptr, ec] = std::from_chars(first, last, magnitude);
        (void)ptr;
        if (ec != std::errc() || magnitude > static_cast<unsigned long long>((std::numeric_limits<T>::max)())) {
            return false;
        }
        result = static_cast<T>(magnitude);
        if (negate) {
            result = static_cast<T>(T(0) - result);
        }
    }
    return true;
}

/**
 * @brief Converts an attribute value to the integer type @p T exactly as @ref IXmlAttribute::getValueAs does.
 * @throws std::invalid_argument if the conversion fails.
 */
template <typename T>
T convertAttributeValue(std::string_view value)
{
    const std::string_view trimmed = trimView(value);
    T result{};
    if (!parseInteger(trimmed, result)) {
        throw std::invalid_argument("Failed to convert attribute value [" + std::string(trimmed) + "] to the specified type");
    }
    return result;
}

} // namespace detail
#endif // DOXYGEN_SHOULD_IGNORE_THIS

/**
 * @brief A string returned by the XML interfaces, which either refers to text in the XML document or owns a copy of it.
 *
 * Use it like a returned @c std::string: its text stays valid while the StringResult is alive and, if it
 * refers to the document, while the document is alive. A @c std::string_view taken from a temporary
 * StringResult is valid only until the end of the full expression.
 */
class StringResult
{
public:
    /// @brief Constructs an empty string.
    StringResult() = default;

    /// @brief Constructs a string that refers to @p text without copying it. The text must outlive this object.
    StringResult(std::string_view text) : m_text(text) {}

    /// @brief Constructs a string that refers to the null-terminated @p text without copying it.
    /// @param text The text, which must outlive this object. A null pointer gives an empty string.
    StringResult(const char* text) : m_text(text ? std::string_view(text) : std::string_view()) {}

    /// @brief Constructs a string that owns @p text.
    StringResult(std::string text) : m_text(std::move(text)) {}

    /// @brief Gets the text.
    std::string_view view() const
    {
        if (const auto* text = std::get_if<std::string_view>(&m_text)) {
            return *text;
        }
        return std::get<std::string>(m_text);
    }

    /// @brief Gets the text.
    operator std::string_view() const { return view(); }

    /// @brief Returns a copy of the text.
    std::string str() const { return std::string(view()); }

    /// @brief Returns true if the text is empty.
    bool empty() const { return view().empty(); }

    /// @brief Returns true if the texts are equal.
    friend bool operator==(const StringResult& lhs, std::string_view rhs) { return lhs.view() == rhs; }
    /// @brief Returns true if the texts are equal.
    friend bool operator==(std::string_view lhs, const StringResult& rhs) { return lhs == rhs.view(); }
    /// @brief Returns true if the texts differ.
    friend bool operator!=(const StringResult& lhs, std::string_view rhs) { return lhs.view() != rhs; }
    /// @brief Returns true if the texts differ.
    friend bool operator!=(std::string_view lhs, const StringResult& rhs) { return lhs != rhs.view(); }

private:
    std::variant<std::string_view, std::string> m_text; ///< A reference into the document, or an owned copy.
};

/**
 * @brief Interface for an XML attribute.
 */
class IXmlAttribute
{
public:
    virtual ~IXmlAttribute() = default;

    /**
     * @brief Gets the name of the attribute.
     * @return The name of the attribute.
     */
    virtual std::string getName() const = 0;

    /**
     * @brief Gets the value of the attribute.
     * @return The value of the attribute.
     */
    virtual std::string getValue() const = 0;

    /**
     * @brief Gets the value of the attribute, without copying it if the implementation allows.
     * @return The value. The default implementation returns a copy of @ref getValue.
     */
    virtual StringResult getValueDirect() const
    {
        return getValue();
    }

    /**
     * @brief Gets the text content of the attribute with whitespace trimmed.
     */
    std::string getValueTrimmed() const { return trim(getValue()); }

    /**
     * @brief Gets the value of the attribute, converted to the specified type.
     * @tparam T The type to which the value should be converted.
     * @return The value converted to the specified type.
     * @throws std::invalid_argument if the conversion fails.
     */
    template <typename T>
    T getValueAs() const {
        if constexpr (detail::isFastIntegerV<T>) {
            return detail::convertAttributeValue<T>(getValueDirect());
        } else {
            std::istringstream iss(getValueTrimmed());
            T value;
            if constexpr (std::is_same_v<T, bool>) {
                std::string str;
                iss >> str;
                std::transform(str.begin(), str.end(), str.begin(), ::tolower); // Ensure case insensitivity
                if (str == "true") {
                    return true;
                }
                else if (str == "false") {
                    return false;
                }
            }
            if (!(iss >> value)) {
                throw std::invalid_argument("Failed to convert attribute value [" + iss.str() + "] to the specified type");
            }
            return value;
        }
    }

    /**
     * @brief Advances to the next attribute.
     * @return A shared pointer to the next attribute, or nullptr if there are no more attributes.
     */
    virtual std::shared_ptr<IXmlAttribute> nextAttribute() const = 0;
};

class IXmlElement;
using XmlElementPtr = std::shared_ptr<IXmlElement>; ///< shared pointer to @ref IXmlElement
template <typename T>
using XmlElementPopulator = std::function<void(factory::ConstructionContext&, const XmlElementPtr&, const std::shared_ptr<T>&)>; ///< function type for populating a field from an @ref IXmlElement
template <typename T>
using XmlElementDescriptor = std::tuple<const std::string_view, XmlElementPopulator<T>>; ///< associates an xml node name with and @ref XmlElementPopulator
template <typename T>
using XmlElementArray = std::vector<XmlElementDescriptor<T>>; ///< an array type for @ref XmlElementDescriptor instances.

/**
 * @brief Interface for an XML element.
 */
class IXmlElement
{
public:
    virtual ~IXmlElement() = default;

    /**
     * @brief Gets the tag name of the element.
     * @return The tag name of the element.
     */
    virtual std::string getTagName() const = 0;

    /**
     * @brief Gets the text content of the element.
     * @return The text content of the element.
     */
    virtual std::string getText() const = 0;

    /**
     * @brief Gets the tag name of the element, without copying it if the implementation allows.
     * @return The tag name. The default implementation returns a copy of @ref getTagName.
     */
    virtual StringResult getTagNameDirect() const
    {
        return getTagName();
    }

    /**
     * @brief Gets the text content of the element, without copying it if the implementation allows.
     * @return The text. The default implementation returns a copy of @ref getText.
     */
    virtual StringResult getTextDirect() const
    {
        return getText();
    }

    /**
     * @brief Finds an attribute and gets its value, without copying it if the implementation allows.
     * @param name The name of the attribute to find.
     * @return The value, or std::nullopt if the attribute does not exist. The default
     * implementation returns a copy of the value from @ref findAttribute.
     */
    virtual std::optional<StringResult> findAttributeValue(const std::string& name) const
    {
        const auto attribute = findAttribute(name);
        if (!attribute) {
            return std::nullopt;
        }
        return StringResult(attribute->getValue());
    }

    /**
     * @brief Calls @p callback for each child that @ref getFirstChildElement and @ref getNextSibling
     * would visit, in the same order.
     * @details The element passed to @p callback is valid only during that call, because an
     * implementation may reuse a single element object for every child.
     * @param callback The function to call for each child.
     */
    virtual void forEachChildElement(const std::function<void(const std::shared_ptr<IXmlElement>&)>& callback) const
    {
        for (auto child = getFirstChildElement(); child; child = child->getNextSibling()) {
            callback(child);
        }
    }

    /**
     * @brief Gets the text content of the element with whitespace trimmed.
     */
    std::string getTextTrimmed() const { return trim(getText()); }

    /**
     * @brief Gets the text content of the element, converted to the specified type.
     * @tparam T The type to which the text content should be converted.
     * @param defaultValue The value to return if the text of the element is empty.
     * @return The text content converted to the specified type.
     * @throws std::invalid_argument if the conversion fails.
     */
    template <typename T>
    T getTextAs(T defaultValue = {}) const
    {
        static_assert(std::is_arithmetic_v<T>,
            "getTextAs requires a numeric type. Use getText for string content.");
        static_assert(!std::is_same_v<T, bool>, "Do not use getTextAs with bool type. Simply assign true. (The presence of the node means true.)");

        const StringResult text = getTextDirect();
        const std::string_view trimmed = detail::trimView(text);
        if (trimmed.empty()) {
            return defaultValue;
        }

        using ValueType = std::conditional_t<
                            std::is_same_v<T, char>
                            || std::is_same_v<T, uint8_t>
                            || std::is_same_v<T, char16_t>
                            || std::is_same_v<T, char32_t>, int, T>;
        ValueType value = ValueType(defaultValue);

        if constexpr (detail::isFastIntegerV<ValueType>) {
            if (!detail::parseInteger(trimmed, value)) {
                throw std::invalid_argument("Failed to convert text content [" + std::string(trimmed) + "] to the specified type");
            }
            return T(value);
        } else {
            std::istringstream iss{std::string(trimmed)};
            if (!(iss >> value)) {
                throw std::invalid_argument("Failed to convert text content [" + iss.str() + "] to the specified type");
            }
            return T(value);
        }
    }

    /**
     * @brief Gets the first attribute.
     * @return A shared pointer to the attribute, or nullptr if not found.
     */
    virtual std::shared_ptr<IXmlAttribute> getFirstAttribute() const = 0;

    /**
     * @brief Finds the first attribute.
     * @param name The name of the attribute to find.
     * @return A shared pointer to the attribute, or nullptr if not found.
     */
    virtual std::shared_ptr<IXmlAttribute> findAttribute(const std::string& name) const = 0;

    /**
     * @brief Finds the first child element.
     * @param tagName [optional] The tag name of the child elements to find. If omitted or empty, finds the first child with any name.
     * @return A shared pointer to the child element, or nullptr if not found.
     */
    virtual XmlElementPtr getFirstChildElement(const std::string& tagName = {}) const = 0;

    /**
     * @brief Gets the next sibling element.
     * @param tagName [optional] The tag name of the sibling elements to find. If omitted or empty, finds the next sibling with any name.
     * @return A shared pointer to the next sibling element, or nullptr if not found.
     */
    virtual XmlElementPtr getNextSibling(const std::string& tagName = {}) const = 0;

    /**
     * @brief Gets the previous sibling element.
     * @param tagName [optional] The tag name of the sibling elements to find. If omitted or empty, finds the previous sibling with any name.
     * @return A shared pointer to the previous sibling element, or nullptr if not found.
     */
    virtual XmlElementPtr getPreviousSibling(const std::string& tagName = {}) const = 0;

    /**
     * @brief Gets the parent element.
     * @return A shared pointer to the parent element, or nullptr if not applicable.
     */
    virtual XmlElementPtr getParent() const = 0;
};

/**
 * @brief Interface for an XML document.
 */
class IXmlDocument
{
public:
    virtual ~IXmlDocument() = default;

    /**
     * @brief Loads XML content from buffer
     * @param data pointer to the XML content.
     * @param size size of the XML content.
     * @throws musx::xml::load_error if the load fails.
     */
    virtual void loadFromBuffer(const char * data, size_t size) = 0;

    /**
     * @brief Loads XML content from a string.
     * @param xmlContent The XML content as a string.
     * @throws musx::xml::load_error if the load fails.
     */
    virtual void loadFromString(const std::string& xmlContent) = 0;

    /**
     * @brief Loads XML content from a vector of characters.
     * @param xmlContent The XML content as a vector of characters.
     * @throws musx::xml::load_error if the load fails.
     */
    void loadFromString(const std::vector<char>& xmlContent)
    {
        loadFromBuffer(xmlContent.data(), xmlContent.size());
    }

    /**
     * @brief Gets the root element of the document.
     * @return A shared pointer to the root element, or nullptr if the document is empty.
     */
    virtual std::shared_ptr<IXmlElement> getRootElement() const = 0;
};

} // namespace xml
} // namespace musx
