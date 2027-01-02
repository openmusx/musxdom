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
#include <limits>
#include <unordered_map>

#include "gtest/gtest.h"
#include "musx/musx.h"
#include "test_utils.h"

using namespace musx::util;

TEST(Fraction, HashTest)
{
    std::unordered_map<Fraction, int> fractionMap;

    fractionMap.emplace(Fraction(1, 2), 1);
    fractionMap.emplace(Fraction(3, 4), 2);

    EXPECT_EQ(fractionMap.find(Fraction(5, 6)), fractionMap.end());
    EXPECT_NE(fractionMap.find(Fraction(2, 4)), fractionMap.end());
    EXPECT_NE(fractionMap.find(Fraction(6, 8)), fractionMap.end());
    EXPECT_EQ(fractionMap[Fraction(1, 2)], 1);
    EXPECT_EQ(fractionMap[Fraction(3, 4)], 2);
}

TEST(Fraction, MaxMin)
{
    static constexpr auto maxFrac = (std::numeric_limits<Fraction>::max)();
    static constexpr auto maxEdu = (std::numeric_limits<musx::dom::Edu>::max)();
    EXPECT_EQ(maxFrac.calcEduDuration(), maxEdu);
    auto maxEduFrac = Fraction::fromEdu(maxEdu);
    EXPECT_EQ(maxEduFrac.calcEduDuration(), maxEdu);
}

TEST(Fraction, IsWithinOneEdu)
{
    static_assert(Fraction(1, 12).isWithinOneEdu(Fraction::fromEdu(341)));
    // A triplet eighth note starts at Edu 341 1/3.
    EXPECT_TRUE(Fraction::fromEdu(341).isWithinOneEdu(Fraction(1, 12)));
    EXPECT_TRUE(Fraction::fromEdu(342).isWithinOneEdu(Fraction(1, 12)));
    EXPECT_FALSE(Fraction::fromEdu(340).isWithinOneEdu(Fraction(1, 12)));
    EXPECT_FALSE(Fraction::fromEdu(343).isWithinOneEdu(Fraction(1, 12)));

    EXPECT_TRUE(Fraction::fromEdu(100).isWithinOneEdu(Fraction::fromEdu(100)));
    EXPECT_TRUE(Fraction::fromEdu(100).isWithinOneEdu(Fraction::fromEdu(101)));
    EXPECT_TRUE(Fraction::fromEdu(101).isWithinOneEdu(Fraction::fromEdu(100)));
    EXPECT_FALSE(Fraction::fromEdu(100).isWithinOneEdu(Fraction::fromEdu(102)));
    EXPECT_FALSE(Fraction::fromEdu(102).isWithinOneEdu(Fraction::fromEdu(100)));
}

TEST(Fraction, FromMaxEdu)
{
    constexpr auto maxEdu = (std::numeric_limits<musx::dom::Edu>::max)();
    EXPECT_EQ(Fraction::fromMaxEdu(), Fraction::fromEdu(maxEdu));
    EXPECT_EQ(Fraction::fromMaxEdu().calcEduDuration(), maxEdu);
}

TEST(Fraction, ArithmeticReducesBeforeCheckingRange)
{
    constexpr int maxInt = (std::numeric_limits<int>::max)();
    constexpr int minInt = (std::numeric_limits<int>::min)();
    // The least common multiple of 16, 9, 5, 11, 13, 23 and 31.
    constexpr int divisions = 73410480;

    static_assert(Fraction(31, 9) * divisions == Fraction(252858320));
    EXPECT_EQ(Fraction(31, 9) * divisions, Fraction(252858320));
    EXPECT_EQ(Fraction(31, 9) / Fraction(1, divisions), Fraction(252858320));
    EXPECT_EQ(Fraction(1, divisions) + Fraction(1, divisions), Fraction(1, divisions / 2));
    EXPECT_EQ(Fraction(3, divisions) - Fraction(1, divisions), Fraction(1, divisions / 2));

    EXPECT_EQ(Fraction(maxInt) * Fraction(1, maxInt), Fraction(1));
    EXPECT_EQ(Fraction(maxInt) / Fraction(maxInt), Fraction(1));
    EXPECT_EQ(Fraction(1, maxInt) - Fraction(1, maxInt), Fraction(0));
    EXPECT_EQ(Fraction(maxInt) + Fraction(minInt), Fraction(-1));
    EXPECT_EQ(Fraction(minInt, minInt), Fraction(1));

    auto compound = Fraction(31, 9);
    compound *= divisions;
    EXPECT_EQ(compound, Fraction(252858320));
}

TEST(Fraction, ThrowsWhenResultExceedsRange)
{
    constexpr int maxInt = (std::numeric_limits<int>::max)();
    constexpr int minInt = (std::numeric_limits<int>::min)();

    EXPECT_THROW((void)(Fraction(maxInt) + Fraction(1)), std::overflow_error);
    EXPECT_THROW((void)(Fraction(minInt) - Fraction(1)), std::overflow_error);
    EXPECT_THROW((void)(Fraction(maxInt) * Fraction(2)), std::overflow_error);
    EXPECT_THROW((void)(Fraction(maxInt) / Fraction(1, 2)), std::overflow_error);
    EXPECT_THROW((void)(Fraction(1, maxInt) * Fraction(1, 2)), std::overflow_error);
    EXPECT_THROW((void)Fraction(minInt, -1), std::overflow_error);
    EXPECT_THROW((void)Fraction(minInt).abs(), std::overflow_error);

    EXPECT_THROW((void)Fraction(1, 0), std::invalid_argument);
    EXPECT_THROW((void)(Fraction(1) / Fraction(0)), std::invalid_argument);
}

TEST(Fraction, IsWithinOneEduAtRangeLimits)
{
    constexpr int maxInt = (std::numeric_limits<int>::max)();
    constexpr int minInt = (std::numeric_limits<int>::min)();

    EXPECT_FALSE(Fraction::fromMaxEdu().isWithinOneEdu(Fraction(1, 3)));
    EXPECT_FALSE(Fraction(maxInt).isWithinOneEdu(Fraction(minInt)));
    EXPECT_TRUE(Fraction(1, maxInt).isWithinOneEdu(Fraction(1, maxInt - 1)));
}
