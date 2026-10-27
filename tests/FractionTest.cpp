#include "core/Type.h"

#include <gtest/gtest.h>

#include <format>
#include <stdexcept>

TEST(FractionTest, NormalizesOnConstruction)
{
    EXPECT_EQ(Fraction(2, 4), Fraction(1, 2));
    EXPECT_EQ(Fraction(1, -2), Fraction(-1, 2));
    EXPECT_EQ(Fraction(0, 5), Fraction::zero());
    EXPECT_EQ(Fraction(0, 5).denominator, 1);
}

TEST(FractionTest, RejectsZeroDenominator)
{
    EXPECT_THROW(Fraction(1, 0), std::invalid_argument);
    EXPECT_THROW(Fraction(1, 2) / Fraction::zero(), std::invalid_argument);
}

TEST(FractionTest, Arithmetic)
{
    EXPECT_EQ(Fraction(1, 4) + Fraction(1, 8), Fraction(3, 8));
    EXPECT_EQ(Fraction(1, 4) - Fraction(1, 2), Fraction(-1, 4));
    EXPECT_EQ(Fraction(3, 4) * Fraction(2, 3), Fraction(1, 2));
    EXPECT_EQ(Fraction(3, 4) / Fraction(1, 4), Fraction(3, 1));
    EXPECT_EQ(-Fraction(1, 4), Fraction(-1, 4));
}

TEST(FractionTest, ModuloFollowsFloorDivision)
{
    EXPECT_EQ(Fraction(7, 4) % Fraction(1, 1), Fraction(3, 4));
    EXPECT_EQ(Fraction(-1, 4) % Fraction(1, 1), Fraction(3, 4));
}

TEST(FractionTest, ToIntegerRoundsTowardNegativeInfinity)
{
    EXPECT_EQ(Fraction(7, 4).toInteger(), 1);
    EXPECT_EQ(Fraction(-1, 4).toInteger(), -1);
    EXPECT_EQ(Fraction(-4, 4).toInteger(), -1);
}

TEST(FractionTest, Ordering)
{
    EXPECT_LT(Fraction(1, 3), Fraction(1, 2));
    EXPECT_GT(Fraction(-1, 3), Fraction(-1, 2));
}

TEST(FractionTest, Format)
{
    EXPECT_EQ(std::format("{}", Fraction(3, 4)), "3/4");
    EXPECT_EQ(std::format("{}", Fraction(2, 1)), "2");
}
