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

// Measures EnigmaXML import cost by phase. Run one import per process so that peak RSS
// describes a single import:
//
//   import_benchmark <file> <pugi|tinyxml2|rapidxml> <parse|walk|phased|full>
//
// Output is one line of key=value pairs. Heap figures are bytes in use by the allocator,
// measured relative to the moment after the input file was read.

#include <chrono>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include <sys/resource.h>
#if defined(__APPLE__)
#include <malloc/malloc.h>
#elif defined(__GLIBC__)
#include <malloc.h>
#endif

#include "musx/musx.h"
#include "musx/factory/HeaderFactory.h"
#include "musx/factory/PoolFactory.h"

namespace {

using Clock = std::chrono::steady_clock;

std::int64_t heapInUse()
{
#if defined(__APPLE__)
    malloc_statistics_t stats{};
    malloc_zone_statistics(nullptr, &stats);
    return static_cast<std::int64_t>(stats.size_in_use);
#elif defined(__GLIBC__)
    const auto info = mallinfo2();
    return static_cast<std::int64_t>(info.uordblks + info.hblkhd);
#else
    return 0;
#endif
}

std::int64_t peakRss()
{
    rusage usage{};
    getrusage(RUSAGE_SELF, &usage);
#if defined(__APPLE__)
    return static_cast<std::int64_t>(usage.ru_maxrss);
#else
    return static_cast<std::int64_t>(usage.ru_maxrss) * 1024;
#endif
}

double msSince(Clock::time_point start)
{
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

std::vector<char> readFile(const char* path)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        throw std::runtime_error(std::string("cannot open ") + path);
    }
    std::vector<char> buffer(static_cast<size_t>(file.tellg()));
    file.seekg(0);
    file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    return buffer;
}

struct WalkCounts
{
    std::size_t elements = 0;
    std::size_t attributes = 0;
    std::size_t numbers = 0;
};

// Visits elements the way the field populators do. Some backends return text nodes as children
// with an empty tag name; those are treated as the parent's text, not as elements.
void walk(const musx::xml::XmlElementPtr& element, WalkCounts& counts)
{
    ++counts.elements;
    const auto tag = element->getTagName();
    for (auto attr = element->getFirstAttribute(); attr; attr = attr->nextAttribute()) {
        ++counts.attributes;
        (void)attr->getName();
        (void)attr->getValue();
    }
    auto child = element->getFirstChildElement();
    if (!child || child->getTagName().empty()) {
        const auto text = element->getTextTrimmed();
        if (!text.empty() && (text[0] == '-' || (text[0] >= '0' && text[0] <= '9'))) {
            try {
                (void)element->getTextAs<int>();
                ++counts.numbers;
            } catch (const std::invalid_argument&) {
            }
        }
        return;
    }
    for (; child; child = child->getNextSibling()) {
        if (!child->getTagName().empty()) {
            walk(child, counts);
        }
    }
}

template <typename XmlDocumentType>
int run(const std::vector<char>& buffer, const std::string& mode, std::ostringstream& out)
{
    using musx::factory::DocumentFactory;
    const auto heapBase = heapInUse();

    if (mode == "full") {
        const auto start = Clock::now();
        auto document = DocumentFactory::create<XmlDocumentType>(buffer);
        out << " total_ms=" << msSince(start)
            << " heap_doc=" << (heapInUse() - heapBase);
        return 0;
    }

    auto start = Clock::now();
    auto xmlDocument = std::make_unique<XmlDocumentType>();
    xmlDocument->loadFromBuffer(buffer.data(), buffer.size());
    out << " parse_ms=" << msSince(start);
    const auto heapDom = heapInUse() - heapBase;
    out << " heap_dom=" << heapDom;

    if (mode == "parse") {
        return 0;
    }
    auto root = xmlDocument->getRootElement();
    if (mode == "walk") {
        WalkCounts counts;
        start = Clock::now();
        walk(root, counts);
        out << " walk_ms=" << msSince(start) << " elements=" << counts.elements
            << " attributes=" << counts.attributes << " numbers=" << counts.numbers;
        return 0;
    }
    if (mode != "phased") {
        std::cerr << "unknown mode " << mode << "\n";
        return 1;
    }

    // Mirrors DocumentFactory::createFromXmlRoot section by section.
    using namespace musx::factory;
    auto session = DocumentFactory::begin();
    const auto& document = session.getDocument();
    auto& context = session.getConstructionContext();
    for (auto element = root->getFirstChildElement(); element; element = element->getNextSibling()) {
        const auto tag = element->getTagName();
        start = Clock::now();
        if (tag == "header") {
            document->getHeader() = HeaderFactory::create(element);
        } else if (tag == "options") {
            document->getOptions() = OptionsFactory::create(context, element, document);
        } else if (tag == "others") {
            document->getOthers() = OthersFactory::create(context, element, document);
        } else if (tag == "details") {
            document->getDetails() = DetailsFactory::create(context, element, document);
        } else if (tag == "entries") {
            document->getEntries() = EntryFactory::create(context, element, document);
        } else if (tag == "texts") {
            document->getTexts() = TextsFactory::create(context, element, document);
        } else {
            continue;
        }
        out << " " << tag << "_ms=" << msSince(start);
    }
    out << " heap_dom_plus_pools=" << (heapInUse() - heapBase);
    root.reset();
    xmlDocument.reset();
    out << " heap_pools=" << (heapInUse() - heapBase);
    start = Clock::now();
    auto finished = std::move(session).finish();
    out << " finalize_ms=" << msSince(start)
        << " heap_doc=" << (heapInUse() - heapBase);
    return 0;
}

} // namespace

int main(int argc, char* argv[])
{
    if (argc != 4) {
        std::cerr << "usage: import_benchmark <file> <pugi|tinyxml2|rapidxml> <parse|walk|phased|full>\n";
        return 1;
    }
    std::size_t logCount = 0;
    musx::util::Logger::setCallback([&logCount](musx::util::Logger::LogLevel, const std::string&) {
        ++logCount;
    });
    const auto buffer = readFile(argv[1]);
    const std::string backend = argv[2];
    const std::string mode = argv[3];
    std::ostringstream out;
    out << "file_bytes=" << buffer.size() << " backend=" << backend << " mode=" << mode;
    int result = 1;
    try {
        if (backend == "pugi") {
            result = run<musx::xml::pugi::Document>(buffer, mode, out);
        } else if (backend == "tinyxml2") {
            result = run<musx::xml::tinyxml2::Document>(buffer, mode, out);
        } else if (backend == "rapidxml") {
            result = run<musx::xml::rapidxml::Document>(buffer, mode, out);
        } else {
            std::cerr << "unknown backend " << backend << "\n";
        }
    } catch (const std::exception& ex) {
        std::cerr << "error: " << ex.what() << "\n";
        return 1;
    }
    out << " peak_rss=" << peakRss() << " log_messages=" << logCount;
    std::cout << out.str() << std::endl;
    return result;
}
