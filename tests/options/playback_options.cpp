/*
 * Copyright (C) 2027, Robert Patterson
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

#include <string>
#include <utility>
#include <vector>

#include "gtest/gtest.h"
#include "musx/musx.h"
#include "test_utils.h"

using namespace musx::dom;
using options::PlaybackOptions;

namespace {

DocumentPtr createPlaybackDocument(const std::string& playbackXml)
{
    const std::string xml = R"xml(<?xml version="1.0" encoding="UTF-8"?>
<finale>
  <options>
    <playbackOptions>)xml" + playbackXml + R"xml(</playbackOptions>
  </options>
</finale>
)xml";
    return musx::factory::DocumentFactory::create<musx::xml::tinyxml2::Document>(xml);
}

void checkClickMessage(const std::shared_ptr<PlaybackOptions::MidiMessage>& message, int status, int data0, int data1)
{
    ASSERT_TRUE(message);
    EXPECT_EQ(message->status, status);
    EXPECT_EQ(message->data0, data0);
    EXPECT_EQ(message->data1, data1);
}

} // namespace

TEST(PlaybackOptionsTest, PropertiesTest)
{
    auto doc = createPlaybackDocument(R"xml(
      <enMeas>12</enMeas>
      <edusPerBeat>1536</edusPerBeat>
      <swingValue>10</swingValue>
      <baseVelocity>65</baseVelocity>
      <stMeas>3</stMeas>
      <startMode>leftMost</startMode>
      <startEdu>512</startEdu>
      <endEdu>2048</endEdu>
      <startPass>1</startPass>
      <endPass>2</endPass>
      <beatsPerMinute>96</beatsPerMinute>
      <hyperclickBeatData>
        <clickOn>
          <status>144</status>
          <data0>37</data0>
          <data1>100</data1>
        </clickOn>
        <clickOff>
          <status>128</status>
          <data0>38</data0>
          <data1>5</data1>
        </clickOff>
        <virtChannel>9</virtChannel>
        <clickDuration>250</clickDuration>
      </hyperclickBeatData>
      <sendClickOff/>
      <hyperclickBarData>
        <clickOn>
          <status>145</status>
          <data0>39</data0>
          <data1>127</data1>
        </clickOn>
        <clickOff>
          <status>129</status>
          <data0>40</data0>
        </clickOff>
        <virtChannel>10</virtChannel>
        <clickDuration>500</clickDuration>
      </hyperclickBarData>
      <hyperclickDataType>midiData</hyperclickDataType>
      <hyperclickBeatNote>
        <clickOn>
          <data0>41</data0>
          <data1>101</data1>
        </clickOn>
        <virtChannel>11</virtChannel>
        <clickDuration>260</clickDuration>
      </hyperclickBeatNote>
      <hyperclickBarNote>
        <clickOn>
          <data0>42</data0>
          <data1>126</data1>
        </clickOn>
        <virtChannel>12</virtChannel>
        <clickDuration>510</clickDuration>
      </hyperclickBarNote>
      <countOffBars>4</countOffBars>
      <countOffWhenRecording/>
      <countOffWhenPlaying/>
      <clickWhenRecording/>
      <clickWhenPlaying/>
      <clickSourceType>internal</clickSourceType>
      <playVelocity>66</playVelocity>
      <doPlaybackRepeats/>
      <smpteTimeType>2997Drop</smpteTimeType>
      <smpteStartTime>3600000</smpteStartTime>
    )xml");
    auto playback = doc->getOptions()->get<PlaybackOptions>();
    ASSERT_TRUE(playback);

    EXPECT_EQ(playback->endMeas, 12);
    EXPECT_EQ(playback->edusPerBeat, 1536);
    EXPECT_EQ(playback->swingValue, 10);
    EXPECT_EQ(playback->baseVelocity, 65);
    EXPECT_EQ(playback->startMeas, 3);
    EXPECT_EQ(playback->startMode, PlaybackOptions::StartMode::LeftMost);
    EXPECT_EQ(playback->startEdu, 512);
    EXPECT_EQ(playback->endEdu, 2048);
    EXPECT_EQ(playback->startPass, 1);
    EXPECT_EQ(playback->endPass, 2);
    EXPECT_EQ(playback->beatsPerMinute, 96);

    ASSERT_TRUE(playback->hyperclickBeatData);
    checkClickMessage(playback->hyperclickBeatData->clickOn, 144, 37, 100);
    checkClickMessage(playback->hyperclickBeatData->clickOff, 128, 38, 5);
    EXPECT_EQ(playback->hyperclickBeatData->virtualChannel, 9);
    EXPECT_EQ(playback->hyperclickBeatData->clickDuration, 250);

    EXPECT_TRUE(playback->sendClickOff);

    ASSERT_TRUE(playback->hyperclickBarData);
    checkClickMessage(playback->hyperclickBarData->clickOn, 145, 39, 127);
    checkClickMessage(playback->hyperclickBarData->clickOff, 129, 40, 0);
    EXPECT_EQ(playback->hyperclickBarData->virtualChannel, 10);
    EXPECT_EQ(playback->hyperclickBarData->clickDuration, 500);

    EXPECT_EQ(playback->hyperclickDataType, PlaybackOptions::HyperclickDataType::MidiData);

    ASSERT_TRUE(playback->hyperclickBeatNote);
    checkClickMessage(playback->hyperclickBeatNote->clickOn, 0, 41, 101);
    EXPECT_FALSE(playback->hyperclickBeatNote->clickOff);
    EXPECT_EQ(playback->hyperclickBeatNote->virtualChannel, 11);
    EXPECT_EQ(playback->hyperclickBeatNote->clickDuration, 260);

    ASSERT_TRUE(playback->hyperclickBarNote);
    checkClickMessage(playback->hyperclickBarNote->clickOn, 0, 42, 126);
    EXPECT_FALSE(playback->hyperclickBarNote->clickOff);
    EXPECT_EQ(playback->hyperclickBarNote->virtualChannel, 12);
    EXPECT_EQ(playback->hyperclickBarNote->clickDuration, 510);

    EXPECT_EQ(playback->countOffBars, 4);
    EXPECT_TRUE(playback->countOffWhenRecording);
    EXPECT_TRUE(playback->countOffWhenPlaying);
    EXPECT_TRUE(playback->clickWhenRecording);
    EXPECT_TRUE(playback->clickWhenPlaying);
    EXPECT_EQ(playback->clickSourceType, PlaybackOptions::ClickSourceType::Internal);
    EXPECT_EQ(playback->playVelocity, 66);
    EXPECT_TRUE(playback->doPlaybackRepeats);
    EXPECT_EQ(playback->smpteTimeType, PlaybackOptions::SmpteTimeType::Fps2997Drop);
    EXPECT_EQ(playback->smpteStartTime, 3600000);
}

TEST(PlaybackOptionsTest, OmittedElements)
{
    auto doc = createPlaybackDocument("<enMeas>32767</enMeas>");
    auto playback = doc->getOptions()->get<PlaybackOptions>();
    ASSERT_TRUE(playback);

    EXPECT_EQ(playback->endMeas, MUSX_MAX_MEASCMPER);
    EXPECT_EQ(playback->startMode, PlaybackOptions::StartMode::AlwaysAt);
    EXPECT_EQ(playback->hyperclickDataType, PlaybackOptions::HyperclickDataType::MidiNote);
    EXPECT_EQ(playback->clickSourceType, PlaybackOptions::ClickSourceType::Midi);
    EXPECT_EQ(playback->smpteTimeType, PlaybackOptions::SmpteTimeType::Fps24);
    EXPECT_FALSE(playback->hyperclickBeatData);
    EXPECT_FALSE(playback->hyperclickBarData);
    EXPECT_FALSE(playback->hyperclickBeatNote);
    EXPECT_FALSE(playback->hyperclickBarNote);
    EXPECT_FALSE(playback->sendClickOff);
    EXPECT_FALSE(playback->countOffWhenRecording);
    EXPECT_FALSE(playback->countOffWhenPlaying);
    EXPECT_FALSE(playback->clickWhenRecording);
    EXPECT_FALSE(playback->clickWhenPlaying);
    EXPECT_FALSE(playback->doPlaybackRepeats);
    EXPECT_EQ(playback->swingValue, 0);
    EXPECT_EQ(playback->smpteStartTime, 0);
}

TEST(PlaybackOptionsTest, EnumValues)
{
    using StartMode = PlaybackOptions::StartMode;
    const std::vector<std::pair<std::string, StartMode>> startModes = {
        {"alwaysAt", StartMode::AlwaysAt},
        {"leftMost", StartMode::LeftMost},
        {"useCounter", StartMode::UseCounter},
    };
    for (const auto& [text, expected] : startModes) {
        auto doc = createPlaybackDocument("<startMode>" + text + "</startMode>");
        auto playback = doc->getOptions()->get<PlaybackOptions>();
        ASSERT_TRUE(playback);
        EXPECT_EQ(playback->startMode, expected) << text;
    }

    using SmpteTimeType = PlaybackOptions::SmpteTimeType;
    const std::vector<std::pair<std::string, SmpteTimeType>> timeTypes = {
        {"24", SmpteTimeType::Fps24},
        {"25", SmpteTimeType::Fps25},
        {"30Drop", SmpteTimeType::Fps30Drop},
        {"30", SmpteTimeType::Fps30},
        {"2997", SmpteTimeType::Fps2997},
        {"2997Drop", SmpteTimeType::Fps2997Drop},
        {"unknown", SmpteTimeType::Unknown},
    };
    for (const auto& [text, expected] : timeTypes) {
        auto doc = createPlaybackDocument("<smpteTimeType>" + text + "</smpteTimeType>");
        auto playback = doc->getOptions()->get<PlaybackOptions>();
        ASSERT_TRUE(playback);
        EXPECT_EQ(playback->smpteTimeType, expected) << text;
    }
}

TEST(PlaybackOptionsTest, SmpteValuesFromPlayDefs)
{
    using SmpteTimeType = PlaybackOptions::SmpteTimeType;
    const auto getOptions = [](const std::string& optionsXml, const std::string& playDefsXml) {
        const std::string xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?><finale><options>" + optionsXml
            + "</options><others><playDefs cmper=\"0\">" + playDefsXml + "</playDefs></others></finale>";
        return musx::factory::DocumentFactory::create<musx::xml::tinyxml2::Document>(xml)->getOptions()->get<PlaybackOptions>();
    };
    const std::string playDefs = "<smpteStartTime>5000</smpteStartTime><smpteTimeType>30Drop</smpteTimeType>";
    {
        SCOPED_TRACE("omitted from playbackOptions");
        const auto playback = getOptions("<playbackOptions><beatsPerMinute>96</beatsPerMinute></playbackOptions>", playDefs);
        ASSERT_TRUE(playback);
        EXPECT_EQ(playback->smpteStartTime, 5000);
        EXPECT_EQ(playback->smpteTimeType, SmpteTimeType::Fps30Drop);
        EXPECT_EQ(playback->beatsPerMinute, 96);
    }
    {
        SCOPED_TRACE("present in playbackOptions");
        const auto playback = getOptions("<playbackOptions><smpteTimeType>25</smpteTimeType>"
            "<smpteStartTime>7000</smpteStartTime></playbackOptions>", playDefs);
        ASSERT_TRUE(playback);
        EXPECT_EQ(playback->smpteStartTime, 7000);
        EXPECT_EQ(playback->smpteTimeType, SmpteTimeType::Fps25);
    }
    {
        SCOPED_TRACE("omitted from both");
        const auto playback = getOptions("<playbackOptions/>", "");
        ASSERT_TRUE(playback);
        EXPECT_EQ(playback->smpteStartTime, 0);
        EXPECT_EQ(playback->smpteTimeType, SmpteTimeType::Fps24);
    }
    EXPECT_FALSE(getOptions("", playDefs));
    {
        SCOPED_TRACE("others precede options");
        const std::string xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?><finale><others><playDefs cmper=\"0\">" + playDefs
            + "</playDefs></others><options><playbackOptions/></options></finale>";
        const auto doc = musx::factory::DocumentFactory::create<musx::xml::tinyxml2::Document>(xml);
        const auto playback = doc->getOptions()->get<PlaybackOptions>();
        ASSERT_TRUE(playback);
        EXPECT_EQ(playback->smpteStartTime, 5000);
        EXPECT_EQ(playback->smpteTimeType, SmpteTimeType::Fps30Drop);
    }
}
