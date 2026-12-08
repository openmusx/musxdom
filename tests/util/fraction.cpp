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

TEST(Fraction, WideIntermediates)
{
    constexpr int big = (std::numeric_limits<int>::max)();
    // Cross-products exceed int but the reduced results are representable.
    EXPECT_EQ(Fraction(big, 2) * Fraction(2, big), 1);
    EXPECT_EQ(Fraction(1, big) + Fraction(1, big), Fraction(2, big));
    EXPECT_EQ(Fraction(big) / Fraction(big), 1);
    EXPECT_EQ(Fraction(big - 1, big) - Fraction(big - 1, big), 0);
    // A lowest-int denominator is normalized when the reduced terms fit.
    constexpr int lowest = std::numeric_limits<int>::lowest();
    EXPECT_EQ(Fraction(lowest, lowest), 1);
    EXPECT_EQ(Fraction(2, lowest), Fraction(-1, 1 << 30));
    EXPECT_THROW((void)Fraction(1, lowest), std::overflow_error);
}

TEST(Fraction, Overflow)
{
    constexpr int big = (std::numeric_limits<int>::max)();
    EXPECT_THROW((void)(Fraction(big) + Fraction(1)), std::overflow_error);
    EXPECT_THROW((void)(Fraction(big) * Fraction(2)), std::overflow_error);
    EXPECT_THROW((void)(Fraction(1, big) * Fraction(1, big - 1)), std::overflow_error);
    EXPECT_THROW((void)(Fraction(1, big) / Fraction(big - 1)), std::overflow_error);
    EXPECT_THROW((void)Fraction(std::numeric_limits<int>::lowest(), -1), std::overflow_error);
    EXPECT_THROW((void)Fraction(std::numeric_limits<int>::lowest()).abs(), std::overflow_error);
    EXPECT_THROW((void)Fraction(1, 0), std::invalid_argument);
    EXPECT_THROW((void)(Fraction(1) / Fraction(0)), std::invalid_argument);
}

TEST(Fraction, ExactComparison)
{
    constexpr int big = (std::numeric_limits<int>::max)();
    // These differ by less than double precision can resolve.
    const Fraction a(big - 1, big);
    const Fraction b(big - 2, big - 1);
    EXPECT_TRUE(b < a);
    EXPECT_FALSE(a < b);
    EXPECT_TRUE(a > b);
    EXPECT_TRUE(Fraction(-1, 3) < Fraction(-1, 4));
}

TEST(Fraction, CalcRounded)
{
    EXPECT_EQ(Fraction(5, 2).calcRounded(), 3);
    EXPECT_EQ(Fraction(-5, 2).calcRounded(), -3);
    EXPECT_EQ(Fraction(7, 3).calcRounded(), 2);
    EXPECT_EQ(Fraction(-7, 3).calcRounded(), -2);
    EXPECT_EQ(Fraction(1, 3).calcRounded(3), 1);
    EXPECT_EQ(Fraction(1, 4).calcRounded(-6), -2);
    EXPECT_EQ(Fraction(1, 4).calcRounded(-5), -1);
    EXPECT_EQ(Fraction(0).calcRounded((std::numeric_limits<Fraction::Wide>::max)()), 0);
    EXPECT_THROW((void)Fraction(2).calcRounded((std::numeric_limits<Fraction::Wide>::max)()), std::overflow_error);
    EXPECT_EQ(Fraction(1, 2048).calcEduDuration(), 2);
    EXPECT_EQ(Fraction(-1, 2048).calcEduDuration(), -2);
}
