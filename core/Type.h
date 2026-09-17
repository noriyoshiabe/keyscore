#pragma once

#include <numeric>
#include <cmath>
#include <compare>
#include <stdexcept>
#include <cstdint>
#include <format>

struct Point {
    float x = 0.0;
    float y = 0.0;
};

struct Size {
    float width = 0.0;
    float height = 0.0;
};

struct Rect {
    Point origin;
    Size size;
};

struct Fraction {
    int64_t numerator = 0;
    int64_t denominator = 1;

    constexpr static Fraction zero() { return Fraction{}; }

    constexpr Fraction() = default;
    constexpr Fraction(int64_t numerator, int64_t denominator) : numerator(numerator), denominator(denominator) {
        if (denominator == 0) {
            throw std::invalid_argument("cannot specify 0 as the denominator.");
        }
        normalize();
    }

    constexpr explicit Fraction(int64_t wholeNumber) 
        : numerator(wholeNumber), denominator(1) {}

    constexpr double toFloat() const noexcept {
        return static_cast<float>(numerator) / static_cast<float>(denominator);
    }

    constexpr int64_t toInteger() const noexcept {
        return 0 <= numerator ? numerator / denominator : (numerator - denominator + 1) / denominator;
    }

    constexpr Fraction operator+(const Fraction &other) const noexcept {
        return Fraction(numerator * other.denominator + other.numerator * denominator, denominator * other.denominator);
    }
    constexpr Fraction operator-(const Fraction &other) const noexcept {
        return Fraction(numerator * other.denominator - other.numerator * denominator, denominator * other.denominator);
    }
    constexpr Fraction operator*(const Fraction &other) const noexcept {
        return Fraction(numerator * other.numerator, denominator * other.denominator);
    }
    constexpr Fraction operator/(const Fraction &other) const {
        if (other.numerator == 0) {
            throw std::invalid_argument("cannot divide by 0.");
        }
        return Fraction(numerator * other.denominator, denominator * other.numerator);
    }
    constexpr Fraction operator%(const Fraction &other) const {
        auto division = *this / other;
        int64_t quotient = division.toInteger();
        return *this - other * Fraction(quotient, 1);
    }

    constexpr Fraction &operator+=(const Fraction &other) noexcept { return *this = *this + other; }
    constexpr Fraction &operator-=(const Fraction &other) noexcept { return *this = *this - other; }
    constexpr Fraction &operator*=(const Fraction &other) noexcept { return *this = *this * other; }
    constexpr Fraction &operator/=(const Fraction &other) { return *this = *this / other; }
    constexpr Fraction &operator%=(const Fraction &other) { return *this = *this % other; }

    constexpr Fraction operator-() const noexcept { return Fraction(-numerator, denominator); }

    constexpr std::strong_ordering operator<=>(const Fraction &other) const noexcept {
        return (numerator * other.denominator) <=> (other.numerator * denominator);
    }
    constexpr bool operator==(const Fraction &other) const noexcept {
        return numerator == other.numerator && denominator == other.denominator;
    }

private:
    constexpr void normalize() noexcept {
        if (denominator < 0) {
            numerator = -numerator;
            denominator = -denominator;
        }

        if (numerator == 0) {
            denominator = 1;
            return;
        }

        const int64_t g = std::gcd(std::abs(numerator), denominator);
        numerator /= g;
        denominator /= g;
    }
};

template <>
struct std::formatter<Fraction> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &f, std::format_context &ctx) const {
        return f.denominator == 1 ? std::format_to(ctx.out(), "{}", f.numerator) : std::format_to(ctx.out(), "{}/{}", f.numerator, f.denominator);
    }
};
