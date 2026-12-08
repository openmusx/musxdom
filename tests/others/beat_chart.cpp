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

#include <cmath>
#include <cstdint>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "gtest/gtest.h"
#include "musx/musx.h"
#include "test_utils.h"

using namespace musx::dom;
using musx::util::Fraction;

namespace {

/// Returns the global Edu position at an offset that does not precede the first beat.
Edu eduFromEvpu(const others::Measure& measure, Evpu evpuFromLeftEdge,
    others::Measure::BeatChartJustification justification = others::Measure::BeatChartJustification::Modern)
{
    const auto result = measure.calcPositionFromEvpu(evpuFromLeftEdge, justification);
    EXPECT_EQ(result.evpuBeforeBeat, 0);
    const Edu edu = result.position.calcEduDuration();
    EXPECT_EQ(result.position, Fraction::fromEdu(edu)) << "position is not a whole Edu";
    return edu;
}

} // namespace

TEST(PopulateTest, BeatChartElement)
{
    constexpr static musxtest::string_view xml = R"xml(
<?xml version="1.0" encoding="UTF-8"?>
<finale>
  <others>
    <beatChart cmper="2" inci="0">
      <control>
        <totalDur>4096</totalDur>
        <totalWidth>539</totalWidth>
        <minWidth>1</minWidth>
        <allotWidth>932</allotWidth>
      </control>
    </beatChart>
    <beatChart cmper="2" inci="1">
      <endPos>43</endPos>
    </beatChart>
    <beatChart cmper="2" inci="2">
      <dur>256</dur>
      <pos>43</pos>
      <endPos>114</endPos>
      <minPos>1</minPos>
    </beatChart>
    <beatChart cmper="2" inci="3">
      <dur>512</dur>
      <pos>114</pos>
      <endPos>185</endPos>
      <minPos>1</minPos>
    </beatChart>
    <beatChart cmper="2" inci="4">
      <dur>768</dur>
      <pos>185</pos>
      <endPos>228</endPos>
      <minPos>1</minPos>
    </beatChart>
  </others>
</finale>
    )xml";

    auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);
    auto others = doc->getOthers();
    ASSERT_TRUE(others);

    // Control element (inci 0)
    auto bc0 = others->get<others::BeatChartElement>(SCORE_PARTID, 2, 0);
    ASSERT_TRUE(bc0);
    ASSERT_TRUE(bc0->control);
    EXPECT_EQ(bc0->control->totalDur, 4096);
    EXPECT_EQ(bc0->control->totalWidth, 539);
    EXPECT_EQ(bc0->control->minWidth, 1);
    EXPECT_EQ(bc0->control->allotWidth, 932);

    // Entry inci 1: endPos only; other values should default to 0
    auto bc1 = others->get<others::BeatChartElement>(SCORE_PARTID, 2, 1);
    ASSERT_TRUE(bc1);
    EXPECT_FALSE(bc1->control);
    EXPECT_EQ(bc1->endPos, 43);
    EXPECT_EQ(bc1->dur, 0);
    EXPECT_EQ(bc1->pos, 0);
    EXPECT_EQ(bc1->minPos, 0);

    // Entry inci 2
    auto bc2 = others->get<others::BeatChartElement>(SCORE_PARTID, 2, 2);
    ASSERT_TRUE(bc2);
    EXPECT_FALSE(bc2->control);
    EXPECT_EQ(bc2->dur, 256);
    EXPECT_EQ(bc2->pos, 43);
    EXPECT_EQ(bc2->endPos, 114);
    EXPECT_EQ(bc2->minPos, 1);

    // Entry inci 3
    auto bc3 = others->get<others::BeatChartElement>(SCORE_PARTID, 2, 3);
    ASSERT_TRUE(bc3);
    EXPECT_FALSE(bc3->control);
    EXPECT_EQ(bc3->dur, 512);
    EXPECT_EQ(bc3->pos, 114);
    EXPECT_EQ(bc3->endPos, 185);
    EXPECT_EQ(bc3->minPos, 1);

    // Entry inci 4
    auto bc4 = others->get<others::BeatChartElement>(SCORE_PARTID, 2, 4);
    ASSERT_TRUE(bc4);
    EXPECT_FALSE(bc4->control);
    EXPECT_EQ(bc4->dur, 768);
    EXPECT_EQ(bc4->pos, 185);
    EXPECT_EQ(bc4->endPos, 228);
    EXPECT_EQ(bc4->minPos, 1);
}

TEST(BeatChartElement, EduFromEvpuWithoutBeatChart)
{
    constexpr static musxtest::string_view xml = R"xml(
<?xml version="1.0" encoding="UTF-8"?>
<finale>
  <options>
    <musicSpacingOptions>
      <musFront>36</musFront>
    </musicSpacingOptions>
  </options>
  <others>
    <measSpec cmper="1">
      <width>600</width>
      <beats>4</beats>
      <divbeat>1024</divbeat>
    </measSpec>
    <measSpec cmper="2">
      <width>600</width>
      <beats>4</beats>
      <divbeat>1024</divbeat>
    </measSpec>
  </others>
</finale>
    )xml";

    auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);
    auto measure = doc->getOthers()->get<others::Measure>(SCORE_PARTID, 1);
    ASSERT_TRUE(measure);

    EXPECT_DOUBLE_EQ(measure->calcFirstBeatEvpu(), 36.0);
    // The music area runs from musFront to the measure width.
    EXPECT_EQ(eduFromEvpu(*measure, 110), 537);
    EXPECT_EQ(eduFromEvpu(*measure, 278), 1758);
    EXPECT_EQ(eduFromEvpu(*measure, 318), 2048);
    // Before the first beat clamps to the start; past the end continues at the same rate.
    EXPECT_EQ(eduFromEvpu(*measure, 20), 0);
    EXPECT_EQ(eduFromEvpu(*measure, 741), 5120);
}

TEST(BeatChartElement, EduFromEvpuWithMusBack)
{
    constexpr static musxtest::string_view xml = R"xml(
<?xml version="1.0" encoding="UTF-8"?>
<finale>
  <options>
    <musicSpacingOptions>
      <musFront>24</musFront>
      <musBack>40</musBack>
    </musicSpacingOptions>
  </options>
  <others>
    <measSpec cmper="1">
      <width>600</width>
      <beats>3</beats>
      <divbeat>1024</divbeat>
    </measSpec>
  </others>
</finale>
    )xml";

    auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);
    auto measure = doc->getOthers()->get<others::Measure>(SCORE_PARTID, 1);
    ASSERT_TRUE(measure);

    EXPECT_DOUBLE_EQ(measure->calcFirstBeatEvpu(), 24.0);
    EXPECT_EQ(eduFromEvpu(*measure, 292), 1536);
    EXPECT_EQ(eduFromEvpu(*measure, 560), 3072);
}

static std::string beatChartMeasureXml(int width)
{
    return R"xml(
<?xml version="1.0" encoding="UTF-8"?>
<finale>
  <options>
    <musicSpacingOptions>
      <musFront>36</musFront>
    </musicSpacingOptions>
  </options>
  <others>
    <beatChart cmper="1" inci="0">
      <control>
        <totalDur>4096</totalDur>
        <totalWidth>510</totalWidth>
      </control>
    </beatChart>
    <beatChart cmper="1" inci="1">
      <pos>10</pos>
      <endPos>60</endPos>
    </beatChart>
    <beatChart cmper="1" inci="2">
      <dur>2048</dur>
      <pos>210</pos>
      <endPos>260</endPos>
    </beatChart>
    <beatChart cmper="1" inci="3">
      <dur>3072</dur>
      <pos>460</pos>
      <endPos>510</endPos>
    </beatChart>
    <measSpec cmper="1">
      <width>)xml" + std::to_string(width) + R"xml(</width>
      <posMode>beatchart</posMode>
      <beats>4</beats>
      <divbeat>1024</divbeat>
    </measSpec>
  </others>
</finale>
    )xml";
}

TEST(BeatChartElement, EduFromEvpuWithBeatChart)
{
    // The elements span 510 Evpu unstretched, which exactly fills a music area from musFront (36) to the width.
    auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(beatChartMeasureXml(546));
    auto measure = doc->getOthers()->get<others::Measure>(SCORE_PARTID, 1);
    ASSERT_TRUE(measure);

    EXPECT_DOUBLE_EQ(measure->calcFirstBeatEvpu(), 46.0);
    EXPECT_EQ(eduFromEvpu(*measure, 46), 0);
    EXPECT_EQ(eduFromEvpu(*measure, 146), 2048);
    EXPECT_EQ(eduFromEvpu(*measure, 246), 2048);
    EXPECT_EQ(eduFromEvpu(*measure, 371), 3072);
    // The last element's span ends at the barline.
    EXPECT_EQ(eduFromEvpu(*measure, 521), 3584);
    EXPECT_EQ(eduFromEvpu(*measure, 546), 4096);
    EXPECT_EQ(eduFromEvpu(*measure, 571), 4608);
    EXPECT_EQ(eduFromEvpu(*measure, 0), 0);
}

TEST(BeatChartElement, EduFromEvpuWithStretchedBeatChart)
{
    // The same chart in a measure whose music area is twice as wide is stretched by two.
    auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(beatChartMeasureXml(1056));
    auto measure = doc->getOthers()->get<others::Measure>(SCORE_PARTID, 1);
    ASSERT_TRUE(measure);

    EXPECT_DOUBLE_EQ(measure->calcFirstBeatEvpu(), 56.0);
    EXPECT_EQ(eduFromEvpu(*measure, 256), 2048);
    EXPECT_EQ(eduFromEvpu(*measure, 456), 2048);
    EXPECT_EQ(eduFromEvpu(*measure, 1006), 3584);
    EXPECT_EQ(eduFromEvpu(*measure, 1056), 4096);
    EXPECT_EQ(eduFromEvpu(*measure, 1106), 4608);
}

TEST(BeatChartElement, EduFromEvpuWithAutomaticBeatChart)
{
    constexpr static musxtest::string_view xml = R"xml(
<?xml version="1.0" encoding="UTF-8"?>
<finale>
  <options>
    <musicSpacingOptions>
      <musFront>36</musFront>
    </musicSpacingOptions>
  </options>
  <others>
    <beatChart cmper="1" inci="0">
      <control>
        <totalDur>4096</totalDur>
        <totalWidth>312</totalWidth>
        <minWidth>216</minWidth>
        <allotWidth>273</allotWidth>
      </control>
    </beatChart>
    <beatChart cmper="1" inci="1">
      <endPos>96</endPos>
      <minPos>3</minPos>
    </beatChart>
    <beatChart cmper="1" inci="2">
      <dur>2048</dur>
      <pos>96</pos>
      <endPos>192</endPos>
      <minPos>51</minPos>
    </beatChart>
    <measSpec cmper="1">
      <width>351</width>
      <posMode>beatchart</posMode>
      <beats>4</beats>
      <divbeat>1024</divbeat>
    </measSpec>
  </others>
</finale>
    )xml";

    auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);
    auto measure = doc->getOthers()->get<others::Measure>(SCORE_PARTID, 1);
    ASSERT_TRUE(measure);

    // The ideal layout (totalWidth 312) is wider than the minimum one (minWidth 216), so the slots are at their
    // positions, moved right by the first element's minPos (3). The spacing is 312 + 3 = 315 Evpu and fills the
    // music area exactly.
    const auto spacing = measure->calcSpacing();
    EXPECT_EQ(spacing.musicStart, 36);
    EXPECT_EQ(spacing.musicWidth, 315);
    EXPECT_EQ(spacing.chartDuration, 4096);
    EXPECT_EQ(spacing.duration, 1);
    ASSERT_EQ(spacing.spacingSlots.size(), 2u);
    EXPECT_DOUBLE_EQ(spacing.spacingSlots[0].offset, 3.0);
    EXPECT_EQ(spacing.spacingSlots[0].edu, 0);
    EXPECT_DOUBLE_EQ(spacing.spacingSlots[0].endOffset, 99.0);
    EXPECT_DOUBLE_EQ(spacing.spacingSlots[1].offset, 99.0);
    EXPECT_EQ(spacing.spacingSlots[1].edu, 2048);
    EXPECT_DOUBLE_EQ(spacing.spacingSlots[1].endOffset, 195.0);

    EXPECT_DOUBLE_EQ(measure->calcFirstBeatEvpu(), 39.0);
    EXPECT_EQ(eduFromEvpu(*measure, 87), 1024);
    EXPECT_EQ(eduFromEvpu(*measure, 135), 2048);
    EXPECT_EQ(eduFromEvpu(*measure, 243), 3072);
    EXPECT_EQ(eduFromEvpu(*measure, 351), 4096);
}

TEST(BeatChartElement, EduFromEvpuForSplitPoints)
{
    std::vector<char> xml;
    musxtest::readFile(musxtest::getInputPath() / "beatchart_splitpoint.enigmaxml", xml);
    auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(xml);

    // Split positions are graphical offsets; the converter subtracts both measure extras.
    // Measures 1/3/5 have available width 1939, equal to their minimum width. Measures 2/4
    // have available width 895, equal to their natural width. The first-beat drawing estimate
    // uses the same justified spans as the coordinate conversion. Both are rounded here for comparison.
    struct Expected
    {
        MeasCmper measureId;
        Evpu firstBeat;
        Edu splitEdu;
    };
    for (const auto& expected : {Expected{1, 176, 3806}, Expected{2, 135, 1939}, Expected{3, 176, 3806}, Expected{4, 135, 4532},
             Expected{5, 176, 4257}}) {
        auto measure = doc->getOthers()->get<others::Measure>(SCORE_PARTID, expected.measureId);
        auto split = doc->getOthers()->get<others::SplitMeasure>(SCORE_PARTID, expected.measureId);
        ASSERT_TRUE(measure);
        ASSERT_TRUE(split);
        ASSERT_FALSE(split->values.empty());
        EXPECT_EQ(std::lround(measure->calcFirstBeatEvpu()), expected.firstBeat);
        EXPECT_EQ(eduFromEvpu(*measure, split->values[0]), expected.splitEdu);
    }
}

TEST(BeatChartElement, EduFromEvpuJustificationBranches)
{
    const auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(musxtest::string_view(R"xml(
<finale><others>
<measSpec cmper="1"><width>90</width><beats>4</beats><divbeat>1024</divbeat><posMode>beatchart</posMode></measSpec>
<beatChart cmper="1" inci="0"><control><totalDur>4096</totalDur><totalWidth>100</totalWidth><minWidth>60</minWidth><allotWidth>200</allotWidth></control></beatChart>
<beatChart cmper="1" inci="1"><endPos>20</endPos><minPos>10</minPos></beatChart>
<beatChart cmper="1" inci="2"><dur>1024</dur><pos>30</pos><endPos>70</endPos><minPos>50</minPos></beatChart>
<beatChart cmper="1" inci="3"><dur>3072</dur><pos>80</pos><endPos>100</endPos><minPos>55</minPos></beatChart>
</others></finale>)xml"));
    auto measure = std::const_pointer_cast<others::Measure>(doc->getOthers()->get<others::Measure>(SCORE_PARTID, 1));
    using Justification = others::Measure::BeatChartJustification;
    const auto spacing = measure->calcSpacing();
    ASSERT_EQ(spacing.spacingSlots.size(), 3u);
    EXPECT_EQ(spacing.musicStart, 0);
    EXPECT_EQ(spacing.musicWidth, 90);
    EXPECT_DOUBLE_EQ(spacing.spacingSlots[0].offset, 10.0);
    EXPECT_DOUBLE_EQ(spacing.spacingSlots[0].endOffset, 45.0);
    EXPECT_DOUBLE_EQ(spacing.spacingSlots[1].offset, 50.0);
    EXPECT_DOUBLE_EQ(spacing.spacingSlots[1].endOffset, 145.0 / 2);
    EXPECT_DOUBLE_EQ(spacing.spacingSlots[2].offset, 155.0 / 2);
    EXPECT_DOUBLE_EQ(spacing.spacingSlots[2].endOffset, 90.0);
    EXPECT_DOUBLE_EQ(measure->calcFirstBeatEvpu(), 10.0);
    // An offset inside the music area but before the first beat reports its Evpu distance from that beat.
    const auto beforeBeat = measure->calcPositionFromEvpu(4);
    EXPECT_EQ(beforeBeat.position, 0);
    EXPECT_EQ(beforeBeat.evpuBeforeBeat, -6);
    const auto legacy = measure->calcSpacing(Justification::Legacy);
    EXPECT_DOUBLE_EQ(legacy.spacingSlots[1].offset, 751.0 / 14);
    EXPECT_DOUBLE_EQ(legacy.spacingSlots[1].endOffset, 517.0 / 7);
    // Minimum and natural layouts at width 90 produce spans [10,45], [50,72.5], [77.5,90].
    EXPECT_EQ(eduFromEvpu(*measure, 45), 1024);
    EXPECT_EQ(eduFromEvpu(*measure, 48), 1024); // gap before the next span
    EXPECT_EQ(eduFromEvpu(*measure, 52), 1206);
    EXPECT_EQ(eduFromEvpu(*measure, 84), 3604);
    EXPECT_EQ(eduFromEvpu(*measure, 96), 4588);
    // Legacy interpolation instead produces [10,347/7], [751/14,517/7], [1091/14,90].
    EXPECT_EQ(eduFromEvpu(*measure, 52, Justification::Legacy), 1024);
    EXPECT_EQ(eduFromEvpu(*measure, 64, Justification::Legacy), 2073);
    // Below minimum width, scaled minimum positions determine all span boundaries: [5,25], [25,27.5], [27.5,30].
    measure->width = 30;
    EXPECT_EQ(eduFromEvpu(*measure, 15), 512);
    EXPECT_EQ(eduFromEvpu(*measure, 28), 3277);
    // Between natural and allotted widths: [10,44], [58.5,116.5], [131,160].
    measure->width = 160;
    EXPECT_EQ(eduFromEvpu(*measure, 27), 512);
    EXPECT_EQ(eduFromEvpu(*measure, 88), 2066);
    EXPECT_EQ(eduFromEvpu(*measure, 131), 3072);
    // At and above the allotted width, ideal spans are scaled around the first minimum.
    measure->width = 240;
    EXPECT_EQ(eduFromEvpu(*measure, 33), 512);
    EXPECT_EQ(eduFromEvpu(*measure, 125), 2048);
    EXPECT_EQ(eduFromEvpu(*measure, 194), 3072);
    measure->width = 60;
    EXPECT_EQ(eduFromEvpu(*measure, 50), 1024);
    measure->width = 120;
    EXPECT_EQ(eduFromEvpu(*measure, 50), 1024);
    measure->width = 200;
    EXPECT_EQ(eduFromEvpu(*measure, 67), 1024);
    measure->width = 90;
    measure->beats = 2;
    // Modern intermediate spans are duration-adjusted around the first minimum position: [10,27.5], [30,41.25], [43.75,50].
    // Interpolation is in chart Edu, then normalized by the measure's duration.
    EXPECT_EQ(eduFromEvpu(*measure, 31), 603);
}

TEST(BeatChartElement, PositionFromEvpuForStaff)
{
    const auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(musxtest::string_view(R"xml(
<finale>
<others>
<measSpec cmper="1"><width>400</width><beats>4</beats><divbeat>1024</divbeat></measSpec>
<staffSpec cmper="1"><staffLines>5</staffLines><lineSpace>24</lineSpace><floatTime/></staffSpec>
<staffSpec cmper="2"><staffLines>5</staffLines><lineSpace>24</lineSpace></staffSpec>
</others>
<details>
<floats cmper1="1" cmper2="1"><beats>2</beats><divBeat>1024</divBeat><hasTime/></floats>
</details>
</finale>)xml"));
    const auto measure = doc->getOthers()->get<others::Measure>(SCORE_PARTID, 1);
    ASSERT_TRUE(measure);
    ASSERT_EQ(measure->calcTimeStretch(1), 2);

    // Halfway through a 4/4 measure is a half note globally and a quarter note in the staff's 2/4.
    EXPECT_EQ(measure->calcPositionFromEvpu(200).position, Fraction(1, 2));
    EXPECT_EQ(measure->calcPositionFromStaffEvpu(1, 200).position, Fraction(1, 4));
    EXPECT_EQ(measure->calcPositionFromStaffEvpu(2, 200).position, Fraction(1, 2));
    EXPECT_EQ(measure->calcPositionFromStaffEvpu(1, 300).position, Fraction(3, 8));

    // The Evpu distance before the beat is not scaled.
    const auto before = measure->calcPositionFromStaffEvpu(1, -7, others::Measure::BeatChartJustification::Modern, true);
    EXPECT_EQ(before.position, 0);
    EXPECT_EQ(before.evpuBeforeBeat, -7);
    const auto clamped = measure->calcPositionFromStaffEvpu(1, -7);
    EXPECT_EQ(clamped.position, 0);
    EXPECT_EQ(clamped.evpuBeforeBeat, 0);
}

TEST(BeatChartElement, PositionFromStaffEvpuUsesStaffDuration)
{
    // Measure 1 is 4/4 with a beat chart; measure 2 is 4/4 without one. Staff 1 is independently 3/4 in both.
    const auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(musxtest::string_view(R"xml(
<finale>
<others>
<measSpec cmper="1"><width>400</width><beats>4</beats><divbeat>1024</divbeat><posMode>beatchart</posMode></measSpec>
<measSpec cmper="2"><width>400</width><beats>4</beats><divbeat>1024</divbeat></measSpec>
<beatChart cmper="1" inci="0"><control><totalDur>4096</totalDur><totalWidth>400</totalWidth></control></beatChart>
<beatChart cmper="1" inci="1"><endPos>100</endPos></beatChart>
<beatChart cmper="1" inci="2"><dur>1024</dur><pos>100</pos><endPos>200</endPos></beatChart>
<beatChart cmper="1" inci="3"><dur>2048</dur><pos>200</pos><endPos>300</endPos></beatChart>
<beatChart cmper="1" inci="4"><dur>3072</dur><pos>300</pos><endPos>400</endPos></beatChart>
<staffSpec cmper="1"><staffLines>5</staffLines><lineSpace>24</lineSpace><floatTime/></staffSpec>
</others>
<details>
<floats cmper1="1" cmper2="1"><beats>3</beats><divBeat>1024</divBeat><hasTime/></floats>
<floats cmper1="1" cmper2="2"><beats>3</beats><divBeat>1024</divBeat><hasTime/></floats>
</details>
</finale>)xml"));
    const auto measure = doc->getOthers()->get<others::Measure>(SCORE_PARTID, 1);
    ASSERT_TRUE(measure);
    ASSERT_EQ(measure->calcDuration(), 1);
    ASSERT_EQ(measure->calcDuration(1), Fraction(3, 4));
    const auto spacing = measure->calcSpacing();
    ASSERT_EQ(spacing.spacingSlots.size(), 4u);
    EXPECT_DOUBLE_EQ(spacing.spacingSlots[3].offset, 300.0);
    EXPECT_DOUBLE_EQ(spacing.spacingSlots[3].endOffset, 400.0);

    // Halfway through the last span, the global conversion interpolates toward the global duration and
    // the staff conversion toward the staff duration.
    EXPECT_EQ(measure->calcPositionFromEvpu(350).position, Fraction::fromEdu(3584));
    EXPECT_EQ(measure->calcPositionFromStaffEvpu(1, 350).position, Fraction::fromEdu(2304));
    EXPECT_NE(measure->calcPositionFromStaffEvpu(1, 350).position, Fraction::fromEdu(2688));

    // Between interior beats, the staff position is the chart position scaled by the staff duration.
    EXPECT_EQ(measure->calcPositionFromEvpu(150).position, Fraction::fromEdu(1536));
    EXPECT_EQ(measure->calcPositionFromStaffEvpu(1, 150).position, Fraction::fromEdu(1152));

    // Without a chart, conversion is proportional to the staff duration.
    const auto linear = doc->getOthers()->get<others::Measure>(SCORE_PARTID, 2);
    ASSERT_TRUE(linear);
    EXPECT_EQ(linear->calcPositionFromEvpu(100).position, Fraction(1, 4));
    EXPECT_EQ(linear->calcPositionFromStaffEvpu(1, 100).position, Fraction(3, 4) * 100 / 400);
}

TEST(BeatChartElement, PositionFromStaffEvpuPickupUsesStaffDuration)
{
    // The first chart element is at 2048 Edu: the staff duration (3072) less the pickup (1024),
    // but not the global duration (4096) less the pickup.
    const auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(musxtest::string_view(R"xml(
<finale>
<options>
<miscOptions><pickupValue>1024</pickupValue></miscOptions>
</options>
<others>
<measSpec cmper="1"><width>420</width><beats>4</beats><divbeat>1024</divbeat><posMode>beatchart</posMode></measSpec>
<beatChart cmper="1" inci="0"><control><totalDur>4096</totalDur><totalWidth>400</totalWidth></control></beatChart>
<beatChart cmper="1" inci="1"><dur>2048</dur><endPos>200</endPos><minPos>20</minPos></beatChart>
<beatChart cmper="1" inci="2"><dur>3072</dur><pos>200</pos><endPos>400</endPos></beatChart>
<staffSpec cmper="1"><staffLines>5</staffLines><lineSpace>24</lineSpace><floatTime/></staffSpec>
</others>
<details>
<floats cmper1="1" cmper2="1"><beats>3</beats><divBeat>1024</divBeat><hasTime/></floats>
</details>
</finale>)xml"));
    const auto measure = doc->getOthers()->get<others::Measure>(SCORE_PARTID, 1);
    ASSERT_TRUE(measure);
    ASSERT_DOUBLE_EQ(measure->calcFirstBeatEvpu(), 20.0);

    const auto staff = measure->calcPositionFromStaffEvpu(1, 10);
    EXPECT_EQ(staff.position, 0);
    EXPECT_DOUBLE_EQ(staff.evpuBeforeBeat, -10.0);

    const auto global = measure->calcPositionFromEvpu(10);
    EXPECT_EQ(global.position, Fraction::fromEdu(2048));
    EXPECT_DOUBLE_EQ(global.evpuBeforeBeat, 0.0);
}

TEST(BeatChartElement, EduFromEvpuModesAndDuration)
{
    const auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(musxtest::string_view(R"xml(
<finale><others>
<measSpec cmper="1"><width>101</width><beats>2</beats><divbeat>1024</divbeat><posMode>beatchart</posMode></measSpec>
<beatChart cmper="1" inci="0"><control><totalDur>2048</totalDur><totalWidth>100</totalWidth></control></beatChart>
<beatChart cmper="1" inci="1"><endPos>50</endPos></beatChart>
<beatChart cmper="1" inci="2"><dur>1024</dur><pos>50</pos><endPos>100</endPos></beatChart>
</others></finale>)xml"));
    auto measure = std::const_pointer_cast<others::Measure>(doc->getOthers()->get<others::Measure>(SCORE_PARTID, 1));
    using Justification = others::Measure::BeatChartJustification;
    // The evenly spaced chart stretches to [0,50.5], [50.5,101], so it agrees with linear conversion.
    EXPECT_DOUBLE_EQ(measure->calcSpacing().spacingSlots[1].offset, 101.0 / 2);
    EXPECT_EQ(eduFromEvpu(*measure, 25), 507);
    EXPECT_EQ(eduFromEvpu(*measure, 51), 1034);
    EXPECT_EQ(eduFromEvpu(*measure, 126), 2555);
    measure->positioningMode = others::Measure::PositioningType::TimeSignature;
    EXPECT_EQ(eduFromEvpu(*measure, 25), 507);
    measure->positioningMode = others::Measure::PositioningType::BeatChartPlusPositioning;
    measure->frontSpaceExtra = 10;
    measure->backSpaceExtra = 11;
    EXPECT_EQ(eduFromEvpu(*measure, 50), 1024);
    EXPECT_EQ(eduFromEvpu(*measure, 90), 2048);
    EXPECT_EQ(eduFromEvpu(*measure, 5), 0);
    const auto beforeStart = measure->calcPositionFromEvpu(5, Justification::Modern, true);
    EXPECT_EQ(beforeStart.position, 0);
    EXPECT_EQ(beforeStart.evpuBeforeBeat, -5);
    auto control = doc->getOthers()->get<others::BeatChartElement>(SCORE_PARTID, 1, Inci(0))->control;
    control->totalDur = 4096;
    // Modern expanded positions are unchanged, then positive Edu is normalized by duration/chart duration.
    EXPECT_EQ(eduFromEvpu(*measure, 30), 256);
    EXPECT_EQ(eduFromEvpu(*measure, 30, Justification::Legacy), 128);
    control->totalDur = 0; // an unusable chart falls back to linear conversion
    EXPECT_EQ(eduFromEvpu(*measure, 30), 512);
    measure->width = 21; // no available music width
    EXPECT_EQ(eduFromEvpu(*measure, 30), 0);
}

TEST(BeatChartElement, EduFromEvpuFinalSpanEndpoint)
{
    const auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(musxtest::string_view(R"xml(
<finale><others>
<measSpec cmper="1"><width>100</width><beats>2</beats><divbeat>1024</divbeat><posMode>beatchart</posMode></measSpec>
<beatChart cmper="1" inci="0"><control><totalDur>2048</totalDur><totalWidth>100</totalWidth></control></beatChart>
<beatChart cmper="1" inci="1"><endPos>80</endPos></beatChart>
</others></finale>)xml"));
    const auto measure = doc->getOthers()->get<others::Measure>(SCORE_PARTID, 1);
    auto span = std::const_pointer_cast<others::BeatChartElement>(
        doc->getOthers()->get<others::BeatChartElement>(SCORE_PARTID, 1, Inci(1)));
    ASSERT_TRUE(measure);
    ASSERT_TRUE(span);
    using Justification = others::Measure::BeatChartJustification;
    for (const auto mode : {Justification::Legacy, Justification::Modern}) {
        span->endPos = 80;
        EXPECT_EQ(eduFromEvpu(*measure, 40, mode), 1024);
        EXPECT_EQ(eduFromEvpu(*measure, 79, mode), 2022);
        EXPECT_EQ(eduFromEvpu(*measure, 80, mode), 1638);
        EXPECT_EQ(eduFromEvpu(*measure, 100, mode), 2048);
        span->endPos = 120;
        EXPECT_EQ(eduFromEvpu(*measure, 100, mode), 1707);
        EXPECT_EQ(eduFromEvpu(*measure, 119, mode), 2031);
        EXPECT_EQ(eduFromEvpu(*measure, 120, mode), 2458);
        EXPECT_EQ(eduFromEvpu(*measure, 150, mode), 3072);
    }
}

TEST(BeatChartElement, PositionFromEvpuAtLastSpanEnd)
{
    // Ideal spans stretched by 2: [0,100], [100,160]. The music width is 200.
    const auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(musxtest::string_view(R"xml(
<finale><others>
<measSpec cmper="1"><width>200</width><beats>2</beats><divbeat>1024</divbeat><posMode>beatchart</posMode></measSpec>
<beatChart cmper="1" inci="0"><control><totalDur>2048</totalDur><totalWidth>100</totalWidth></control></beatChart>
<beatChart cmper="1" inci="1"><endPos>50</endPos></beatChart>
<beatChart cmper="1" inci="2"><dur>1024</dur><pos>50</pos><endPos>80</endPos></beatChart>
</others></finale>)xml"));
    const auto measure = doc->getOthers()->get<others::Measure>(SCORE_PARTID, 1);
    ASSERT_TRUE(measure);
    const auto spacing = measure->calcSpacing();
    ASSERT_EQ(spacing.spacingSlots.size(), 2u);
    ASSERT_DOUBLE_EQ(spacing.spacingSlots[1].offset, 100.0);
    ASSERT_DOUBLE_EQ(spacing.spacingSlots[1].endOffset, 160.0);
    ASSERT_EQ(spacing.musicWidth, 200);
    // Before the span end, interpolation runs toward the span end.
    EXPECT_EQ(eduFromEvpu(*measure, 159), 2031);
    // At the span end, it runs toward the music width instead: 1024 + 1024 * 60 / 100, not 2048.
    EXPECT_EQ(eduFromEvpu(*measure, 160), 1638);
    EXPECT_EQ(eduFromEvpu(*measure, 200), 2048);
}

TEST(BeatChartElement, PositionFromEvpuWideDenominators)
{
    // 3/2 measure with a music width of 359 Evpu, between the chart's minimum and allotted widths.
    const auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(musxtest::string_view(R"xml(
<finale><others>
<measSpec cmper="1"><width>359</width><beats>3</beats><divbeat>2048</divbeat><posMode>beatchart</posMode></measSpec>
<beatChart cmper="1" inci="0"><control><totalDur>6144</totalDur><totalWidth>166</totalWidth><minWidth>141</minWidth><allotWidth>455</allotWidth></control></beatChart>
<beatChart cmper="1" inci="1"><endPos>35</endPos><minPos>8</minPos></beatChart>
<beatChart cmper="1" inci="2"><dur>1754</dur><pos>119</pos><endPos>126</endPos><minPos>116</minPos></beatChart>
</others></finale>)xml"));
    const auto measure = doc->getOthers()->get<others::Measure>(SCORE_PARTID, 1);
    ASSERT_TRUE(measure);
    using Justification = others::Measure::BeatChartJustification;
    const auto spacing = measure->calcSpacing(Justification::Legacy);
    ASSERT_EQ(spacing.musicStart, 0);
    ASSERT_EQ(spacing.musicWidth, 359);
    for (Evpu offset = 0; offset <= 379; ++offset) {
        EXPECT_NO_THROW((void)measure->calcPositionFromEvpu(spacing.musicStart + offset, Justification::Legacy)) << "offset " << offset;
    }
}

namespace {

/// Deterministic pseudo-random integers, independent of the standard library's distributions.
class TestRandom
{
public:
    explicit TestRandom(std::uint32_t seed) : m_engine(seed) {}
    int range(int low, int high) { return low + int(m_engine() % std::uint32_t(high - low + 1)); }

private:
    std::mt19937 m_engine;
};

struct ReferenceElement
{
    int dur{}, pos{}, endPos{}, minPos{};
};

struct ReferenceChart
{
    int beats{}, divBeat{}, totalDur{}, totalWidth{}, minWidth{}, allotWidth{}, width{}, frontSpaceExtra{};
    std::vector<ReferenceElement> elements;
};

struct ReferenceSpan
{
    long double offset{}, endOffset{};
};

/// Long double reimplementation of justified beat-chart spacing.
std::vector<ReferenceSpan> referenceSpacing(const ReferenceChart& c, bool legacy)
{
    using LD = long double;
    const LD duration = LD(c.beats) * c.divBeat;
    const LD musicWidth = LD(c.width - c.frontSpaceExtra);
    const LD totalWidth = (std::max)(1, c.totalWidth);
    const LD minWidth = (std::max)(1, c.minWidth);
    const LD allotWidth = c.allotWidth ? LD(c.allotWidth) : totalWidth;
    const LD firstMin = c.elements[0].minPos;
    const LD durationRatio = LD(c.totalDur) / duration;
    const LD legacyRatio = legacy ? durationRatio : 1;
    const size_t count = c.elements.size();
    std::vector<ReferenceSpan> spans(count);
    auto blend = [](const ReferenceSpan& a, const ReferenceSpan& b, LD f) {
        return ReferenceSpan{a.offset + (b.offset - a.offset) * f, a.endOffset + (b.endOffset - a.endOffset) * f};
    };
    auto ideal = [&](size_t i, LD scale) {
        return ReferenceSpan{firstMin + c.elements[i].pos * scale, firstMin + c.elements[i].endPos * scale};
    };
    if (musicWidth <= minWidth) {
        const LD scale = musicWidth / minWidth * legacyRatio;
        for (size_t i = 0; i < count; ++i) {
            spans[i].offset = c.elements[i].minPos * scale;
            if (i > 0) {
                spans[i - 1].endOffset = spans[i].offset;
            }
        }
        spans.back().endOffset = musicWidth;
    } else if (minWidth < 2 || musicWidth >= allotWidth) {
        const LD scale = (musicWidth - firstMin) / totalWidth * legacyRatio;
        for (size_t i = 0; i < count; ++i) {
            spans[i] = ideal(i, scale);
        }
    } else if (legacy) {
        const LD scale = (allotWidth - firstMin) / totalWidth * durationRatio;
        const LD f = (musicWidth - minWidth) / (allotWidth - minWidth);
        for (size_t i = 0; i < count; ++i) {
            const ReferenceSpan minimum{c.elements[i].minPos * durationRatio,
                i + 1 < count ? c.elements[i + 1].minPos * durationRatio : minWidth};
            spans[i] = blend(minimum, ideal(i, scale), f);
        }
    } else {
        std::vector<ReferenceSpan> natural(count);
        LD naturalWidth = firstMin;
        for (size_t i = 0; i < count; ++i) {
            const LD nextPos = i + 1 < count ? LD(c.elements[i + 1].pos) : totalWidth;
            const LD nextMin = i + 1 < count ? LD(c.elements[i + 1].minPos) : minWidth;
            natural[i].offset = naturalWidth;
            naturalWidth += (std::max)(nextPos - c.elements[i].pos, nextMin - c.elements[i].minPos);
            natural[i].endOffset = naturalWidth - nextPos + c.elements[i].endPos;
        }
        const LD scale = (allotWidth - firstMin) / totalWidth;
        for (size_t i = 0; i < count; ++i) {
            if (musicWidth < naturalWidth) {
                const ReferenceSpan minimum{LD(c.elements[i].minPos), i + 1 < count ? LD(c.elements[i + 1].minPos) : minWidth};
                const LD f = naturalWidth == minWidth ? 0 : (musicWidth - minWidth) / (naturalWidth - minWidth);
                spans[i] = blend(minimum, natural[i], f);
            } else {
                const LD f = allotWidth == naturalWidth ? 0 : (musicWidth - naturalWidth) / (allotWidth - naturalWidth);
                spans[i] = blend(natural[i], ideal(i, scale), f);
            }
            if (c.totalDur != c.beats * c.divBeat) {
                spans[i].offset = firstMin + (spans[i].offset - firstMin) / durationRatio;
                spans[i].endOffset = firstMin + (spans[i].endOffset - firstMin) / durationRatio;
            }
        }
    }
    for (size_t i = 0; i + 1 < count; ++i) {
        spans[i].endOffset = (std::min)(spans[i].endOffset, spans[i + 1].offset);
    }
    return spans;
}

/// Long double reference Edu at an offset from the music-area origin, or nullopt before the first beat.
std::optional<long double> referenceEdu(const ReferenceChart& c, const std::vector<ReferenceSpan>& spans, long double offset)
{
    using LD = long double;
    const LD duration = LD(c.beats) * c.divBeat;
    const LD musicWidth = LD(c.width - c.frontSpaceExtra);
    size_t index = 0;
    while (index + 1 < spans.size() && offset >= spans[index].endOffset) {
        ++index;
    }
    LD chartPosition = c.elements[index].dur;
    const LD start = spans[index].offset;
    const LD end = offset < spans[index].endOffset ? spans[index].endOffset : musicWidth;
    const LD next = index + 1 < spans.size() ? LD(c.elements[index + 1].dur) : duration;
    if (offset < start) {
        if (c.elements[index].dur == 0 || c.elements[index].dur == c.beats * c.divBeat) {
            return std::nullopt;
        }
    } else if (end != start) {
        chartPosition += (next - chartPosition) * (offset - start) / (end - start);
    }
    return chartPosition * duration / c.totalDur;
}

ReferenceChart makeRandomChart(TestRandom& random)
{
    constexpr int divBeats[] = {512, 1024, 1536, 2048};
    ReferenceChart c;
    c.beats = random.range(2, 12);
    c.divBeat = divBeats[random.range(0, 3)];
    const int duration = c.beats * c.divBeat;
    c.totalDur = random.range(0, 1) ? duration : random.range(duration / 2, duration * 2);
    const int count = random.range(1, c.beats);
    int pos = 0;
    int minPos = random.range(0, 20);
    for (int i = 0; i < count; ++i) {
        ReferenceElement e;
        e.dur = int((long long)c.totalDur * i / count);
        e.pos = pos;
        e.minPos = minPos;
        const int step = random.range(10, 150);
        e.endPos = pos + random.range(1, step);
        pos += step;
        minPos += random.range(5, 80);
        c.elements.push_back(e);
    }
    c.totalWidth = pos + random.range(0, 30);
    c.minWidth = minPos + random.range(0, 40);
    c.allotWidth = random.range(0, 3) == 0 ? 0 : c.minWidth + random.range(1, c.totalWidth + 300);
    const int allot = c.allotWidth ? c.allotWidth : c.totalWidth;
    c.frontSpaceExtra = random.range(0, 30);
    int musicWidth = 0;
    switch (random.range(0, 2)) {
    case 0: musicWidth = random.range(c.minWidth / 2 + 1, c.minWidth); break;
    case 1: musicWidth = allot > c.minWidth + 1 ? random.range(c.minWidth + 1, allot - 1) : c.minWidth + 1; break;
    default: musicWidth = random.range(allot, allot + 300); break;
    }
    c.width = musicWidth + c.frontSpaceExtra;
    return c;
}

std::string makeChartXml(const ReferenceChart& c)
{
    std::ostringstream xml;
    xml << "<finale><others><measSpec cmper=\"1\"><width>" << c.width << "</width><beats>" << c.beats
        << "</beats><divbeat>" << c.divBeat << "</divbeat><frontSpaceExtra>" << c.frontSpaceExtra
        << "</frontSpaceExtra><posMode>beatchart</posMode></measSpec>"
        << "<beatChart cmper=\"1\" inci=\"0\"><control><totalDur>" << c.totalDur << "</totalDur><totalWidth>" << c.totalWidth
        << "</totalWidth><minWidth>" << c.minWidth << "</minWidth><allotWidth>" << c.allotWidth << "</allotWidth></control></beatChart>";
    for (size_t i = 0; i < c.elements.size(); ++i) {
        const auto& e = c.elements[i];
        xml << "<beatChart cmper=\"1\" inci=\"" << i + 1 << "\"><dur>" << e.dur << "</dur><pos>" << e.pos << "</pos><endPos>"
            << e.endPos << "</endPos><minPos>" << e.minPos << "</minPos></beatChart>";
    }
    xml << "</others></finale>";
    return xml.str();
}

} // namespace

TEST(BeatChartElement, PositionFromEvpuMatchesLongDoubleReference)
{
    using Justification = others::Measure::BeatChartJustification;
    constexpr int caseCount = 400;
    constexpr long double tieTolerance = 1e-6L;
    TestRandom random(20261208);
    int checked = 0;
    for (int caseIndex = 0; caseIndex < caseCount; ++caseIndex) {
        const auto chart = makeRandomChart(random);
        const auto xml = makeChartXml(chart);
        const auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(musxtest::string_view(xml.data(), xml.size()));
        const auto measure = doc->getOthers()->get<others::Measure>(SCORE_PARTID, 1);
        ASSERT_TRUE(measure);
        for (const bool legacy : {true, false}) {
            const auto justification = legacy ? Justification::Legacy : Justification::Modern;
            const auto spans = referenceSpacing(chart, legacy);
            for (Evpu evpu = 0; evpu <= chart.width; ++evpu) {
                auto describe = [&]() {
                    return "case " + std::to_string(caseIndex) + (legacy ? " legacy" : " modern") + " evpu "
                        + std::to_string(evpu) + "\n" + xml;
                };
                others::Measure::EvpuPosition result;
                ASSERT_NO_THROW(result = measure->calcPositionFromEvpu(evpu, justification)) << describe();
                const long double offset = evpu - chart.frontSpaceExtra;
                if (offset < 0) {
                    EXPECT_EQ(result.position, 0) << describe();
                    continue;
                }
                const auto reference = referenceEdu(chart, spans, offset);
                if (!reference) {
                    EXPECT_EQ(result.position, 0) << describe();
                    EXPECT_LT(result.evpuBeforeBeat, 0) << describe();
                    continue;
                }
                const long double fraction = *reference - std::floor(*reference);
                if (std::fabs(fraction - 0.5L) < tieTolerance) {
                    continue;
                }
                EXPECT_EQ(result.position.calcEduDuration(), std::llround(*reference)) << describe();
                ++checked;
            }
        }
    }
    EXPECT_GT(checked, 0);
}

TEST(BeatChartElement, PositionFromEvpuControlOnlyChart)
{
    // A beat chart with a control record and no beat elements. Staff 1 is independently 3/4.
    const auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(musxtest::string_view(R"xml(
<finale>
<others>
<measSpec cmper="1"><width>600</width><beats>4</beats><divbeat>1024</divbeat><posMode>beatchart</posMode></measSpec>
<beatChart cmper="1" inci="0"><control><totalDur>3072</totalDur><totalWidth>500</totalWidth><minWidth>300</minWidth><allotWidth>700</allotWidth></control></beatChart>
<staffSpec cmper="1"><staffLines>5</staffLines><lineSpace>24</lineSpace><floatTime/></staffSpec>
</others>
<details>
<floats cmper1="1" cmper2="1"><beats>3</beats><divBeat>1024</divBeat><hasTime/></floats>
</details>
</finale>)xml"));
    auto measure = std::const_pointer_cast<others::Measure>(doc->getOthers()->get<others::Measure>(SCORE_PARTID, 1));
    ASSERT_TRUE(measure);
    auto control = doc->getOthers()->get<others::BeatChartElement>(SCORE_PARTID, 1, Inci(0))->control;
    ASSERT_TRUE(control);

    others::Measure::Spacing spacing;
    ASSERT_NO_THROW(spacing = measure->calcSpacing());
    ASSERT_EQ(spacing.spacingSlots.size(), 1u);
    EXPECT_EQ(spacing.chartDuration, 3072);
    EXPECT_DOUBLE_EQ(spacing.spacingSlots[0].offset, 0.0);
    EXPECT_DOUBLE_EQ(spacing.spacingSlots[0].endOffset, 600.0);
    EXPECT_EQ(spacing.spacingSlots[0].edu, 0);
    EXPECT_NO_THROW((void)measure->calcSpacing(others::Measure::BeatChartJustification::Legacy));
    EXPECT_DOUBLE_EQ(measure->calcFirstBeatEvpu(), 0.0);

    // 4096 * 0.5 * 4096 / 3072 = 2730.67
    EXPECT_EQ(eduFromEvpu(*measure, 300), 2731);
    EXPECT_EQ(eduFromEvpu(*measure, 0), 0);
    // Past the music width, conversion extrapolates along the single span: 4096 * 1.5 * 4096 / 3072.
    EXPECT_EQ(eduFromEvpu(*measure, 900), 8192);
    // Only an offset before the origin is before the first beat.
    const auto before = measure->calcPositionFromEvpu(-10, others::Measure::BeatChartJustification::Modern, true);
    EXPECT_EQ(before.position, 0);
    EXPECT_DOUBLE_EQ(before.evpuBeforeBeat, -10.0);

    // A chart duration equal to the measure duration matches proportional spacing.
    control->totalDur = 4096;
    EXPECT_EQ(measure->calcSpacing().chartDuration, 4096);
    EXPECT_EQ(eduFromEvpu(*measure, 300), 2048);
    // Staff in 3/4: 3072 * 0.5 * 3072 / 4096 = 1152.
    EXPECT_EQ(measure->calcPositionFromStaffEvpu(1, 300).position, Fraction::fromEdu(1152));

    // Zero or negative music width maps every offset at or after the origin to zero.
    for (const Evpu width : {0, -20}) {
        measure->width = width;
        for (const Evpu offset : {0, 10, 100}) {
            const auto result = measure->calcPositionFromEvpu(offset);
            EXPECT_EQ(result.position, 0) << "width " << width << " offset " << offset;
            EXPECT_DOUBLE_EQ(result.evpuBeforeBeat, 0.0) << "width " << width << " offset " << offset;
        }
    }
    measure->width = 600;

    // A zero chart duration is proportional spacing.
    control->totalDur = 0;
    EXPECT_EQ(measure->calcSpacing().chartDuration, 0);
    EXPECT_EQ(eduFromEvpu(*measure, 300), 2048);
}

TEST(BeatChartElement, PositionFromEvpuWithoutMusicWidth)
{
    const auto doc = musx::factory::DocumentFactory::create<musx::xml::pugi::Document>(musxtest::string_view(R"xml(
<finale><others>
<measSpec cmper="1"><width>20</width><frontSpaceExtra>20</frontSpaceExtra><beats>4</beats><divbeat>1024</divbeat></measSpec>
</others></finale>)xml"));
    auto measure = std::const_pointer_cast<others::Measure>(doc->getOthers()->get<others::Measure>(SCORE_PARTID, 1));
    ASSERT_TRUE(measure);
    ASSERT_EQ(measure->calcSpacing().musicWidth, 0);
    ASSERT_EQ(measure->calcSpacing().musicStart, 20);
    for (const Evpu width : {20, 0}) {
        measure->width = width; // music width 0, then -20
        for (const Evpu offset : {0, 10, 100}) {
            const auto result = measure->calcPositionFromEvpu(measure->calcSpacing().musicStart + offset);
            EXPECT_EQ(result.position, 0) << "width " << width << " offset " << offset;
            EXPECT_DOUBLE_EQ(result.evpuBeforeBeat, 0.0) << "width " << width << " offset " << offset;
        }
    }
    measure->width = 20;
    // An offset before the origin still reports its distance from the origin.
    const auto before = measure->calcPositionFromEvpu(5, others::Measure::BeatChartJustification::Modern, true);
    EXPECT_EQ(before.position, 0);
    EXPECT_DOUBLE_EQ(before.evpuBeforeBeat, -15.0);
}

