#pragma once

#include <algorithm>
#include <cmath>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <format>
#include <functional>
#include <numeric>
#include <random>
#include <stdexcept>

struct Point {
    float x = 0.0;
    float y = 0.0;

    constexpr Point operator+(const Point &other) const noexcept
    {
        return {this->x + other.x, this->y + other.y};
    }
    constexpr Point operator-(const Point &other) const noexcept
    {
        return {this->x - other.x, this->y - other.y};
    }
    constexpr Point operator*(const Point &other) const noexcept
    {
        return {this->x * other.x, this->y * other.y};
    }
    constexpr Point operator/(const Point &other) const noexcept
    {
        return {this->x / other.x, this->y / other.y};
    }
    constexpr Point &operator+=(const Point &other) noexcept
    {
        *this = *this + other;
        return *this;
    }
    constexpr Point &operator-=(const Point &other) noexcept
    {
        *this = *this - other;
        return *this;
    }
    constexpr Point &operator*=(const Point &other) noexcept
    {
        *this = *this * other;
        return *this;
    }
    constexpr Point &operator/=(const Point &other) noexcept
    {
        *this = *this / other;
        return *this;
    }
};

struct Size {
    float width = 0.0;
    float height = 0.0;

    constexpr Size operator/(float division) const noexcept
    {
        return {this->width / division, this->height / division};
    }
};

struct Rect {
    Point origin;
    Size size;

    constexpr float minX() const noexcept { return origin.x; }
    constexpr float minY() const noexcept { return origin.y; }
    constexpr float maxX() const noexcept { return origin.x + size.width; }
    constexpr float maxY() const noexcept { return origin.y + size.height; }

    constexpr bool isEmpty() const noexcept { return 0 >= size.width || 0 >= size.height; }

    constexpr Point center() const noexcept { return {origin.x + size.width / 2, origin.y + size.height / 2}; }

    constexpr Rect operator|(const Rect &other) const noexcept
    {
        if (this->isEmpty())
            return other;
        if (other.isEmpty())
            return *this;

        float minX = std::min(this->minX(), other.minX());
        float minY = std::min(this->minY(), other.minY());
        float maxX = std::max(this->maxX(), other.maxX());
        float maxY = std::max(this->maxY(), other.maxY());

        return {
            .origin = {minX, minY},
            .size = {maxX - minX, maxY - minY},
        };
    }

    constexpr Rect &operator|=(const Rect &other) noexcept
    {
        *this = *this | other;
        return *this;
    }

    constexpr Rect operator+(const Point &p) const noexcept
    {
        return {this->origin + p, this->size};
    }
    constexpr Rect operator-(const Point &p) const noexcept
    {
        return {this->origin - p, this->size};
    }

    constexpr Rect &operator+=(const Point &p) noexcept
    {
        *this = *this + p;
        return *this;
    }
    constexpr Rect &operator-=(const Point &p) noexcept
    {
        *this = *this - p;
        return *this;
    }

    constexpr Rect bounds()
    {
        return {{0, 0}, size};
    }
    constexpr bool contains(Point &p)
    {
        return origin.x <= p.x && p.x <= origin.x + size.width && origin.y <= p.y && p.y <= origin.y + size.height;
    }
    constexpr bool intersects(const Rect &other) const noexcept
    {
        return minX() < other.maxX() && other.minX() < maxX() && minY() < other.maxY() && other.minY() < maxY();
    }
};

struct BBox {
    Point SW;
    Point NE;

    constexpr float width() const noexcept { return NE.x - SW.x; }
    constexpr float height() const noexcept { return NE.y - SW.y; }
    constexpr Size size() const noexcept { return {width(), height()}; }
    constexpr Rect rect() const noexcept { return {
        {SW.x, SW.y},
        size(),
    }; }

    constexpr bool isEmpty() const noexcept { return SW.x == NE.x || SW.y == NE.y; }

    constexpr BBox operator|(const BBox &other) const noexcept
    {
        if (this->isEmpty())
            return other;
        if (other.isEmpty())
            return *this;

        float minX = std::min(this->SW.x, other.SW.x);
        float minY = std::min(this->SW.y, other.SW.y);
        float maxX = std::max(this->NE.x, other.NE.x);
        float maxY = std::max(this->NE.y, other.NE.y);

        return {{minX, minY}, {maxX, maxY}};
    }

    constexpr BBox &operator|=(const BBox &other) noexcept
    {
        *this = *this | other;
        return *this;
    }

    constexpr BBox operator+(const Point &p) const noexcept
    {
        return {this->SW + p, this->NE + p};
    }
    constexpr BBox operator-(const Point &p) const noexcept
    {
        return {this->SW - p, this->NE - p};
    }

    constexpr BBox &operator+=(const Point &p) noexcept
    {
        *this = *this + p;
        return *this;
    }
    constexpr BBox &operator-=(const Point &p) noexcept
    {
        *this = *this - p;
        return *this;
    }
};

struct Color {
    float r;
    float g;
    float b;
    float a;

    constexpr bool operator==(const Color &other) const noexcept
    {
        return r == other.r && g == other.g && b == other.b && a == other.a;
    }

    constexpr static Color black() noexcept { return {0, 0, 0, 1}; }
    constexpr static Color red() noexcept { return {1, 0, 0, 1}; }
    constexpr static Color blue() noexcept { return {0, 0.4, 1, 1}; }
    constexpr static Color white() noexcept { return {1, 1, 1, 1}; }
};

struct ID {
    uint64_t value;

    explicit operator bool() const noexcept
    {
        return value != 0;
    }

    auto operator<=>(const ID &) const = default;

    static ID generate() noexcept
    {
        static std::random_device rd;
        static std::mt19937_64 engine(rd());
        static std::uniform_int_distribution<uint64_t> dist;
        return {dist(engine)};
    }

    constexpr static ID zero() noexcept
    {
        return {0};
    }
};

template <>
struct std::formatter<ID> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const ID &id, std::format_context &ctx) const
    {
        uint16_t p1 = static_cast<uint16_t>((id.value >> 48) & 0xFFFF);
        uint16_t p2 = static_cast<uint16_t>((id.value >> 32) & 0xFFFF);
        uint16_t p3 = static_cast<uint16_t>((id.value >> 16) & 0xFFFF);
        uint16_t p4 = static_cast<uint16_t>(id.value & 0xFFFF);
        return std::format_to(ctx.out(), "{:04X}-{:04X}-{:04X}-{:04X}", p1, p2, p3, p4);
    }
};

template <>
struct std::hash<ID> {
    std::size_t operator()(const ID &id) const noexcept
    {
        return std::hash<int64_t>{}(id.value);
    }
};

struct Fraction {
    int64_t numerator = 0;
    int64_t denominator = 1;

    constexpr static Fraction zero() noexcept { return Fraction{}; }

    constexpr Fraction() = default;
    constexpr Fraction(int64_t numerator, int64_t denominator)
        : numerator(numerator), denominator(denominator)
    {
        if (denominator == 0) {
            throw std::invalid_argument("cannot specify 0 as the denominator.");
        }
        normalize();
    }

    constexpr explicit Fraction(int64_t wholeNumber)
        : numerator(wholeNumber), denominator(1) {}

    constexpr float toFloat() const noexcept
    {
        return static_cast<float>(numerator) / static_cast<float>(denominator);
    }

    constexpr int64_t toInteger() const noexcept
    {
        return 0 <= numerator ? numerator / denominator : (numerator - denominator + 1) / denominator;
    }

    constexpr Fraction operator+(const Fraction &other) const noexcept
    {
        return Fraction(numerator * other.denominator + other.numerator * denominator, denominator * other.denominator);
    }
    constexpr Fraction operator-(const Fraction &other) const noexcept
    {
        return Fraction(numerator * other.denominator - other.numerator * denominator, denominator * other.denominator);
    }
    constexpr Fraction operator*(const Fraction &other) const noexcept
    {
        return Fraction(numerator * other.numerator, denominator * other.denominator);
    }
    constexpr Fraction operator/(const Fraction &other) const
    {
        if (other.numerator == 0) {
            throw std::invalid_argument("cannot divide by 0.");
        }
        return Fraction(numerator * other.denominator, denominator * other.numerator);
    }
    constexpr Fraction operator%(const Fraction &other) const
    {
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

    constexpr std::strong_ordering operator<=>(const Fraction &other) const noexcept
    {
        return (numerator * other.denominator) <=> (other.numerator * denominator);
    }
    constexpr bool operator==(const Fraction &other) const noexcept
    {
        return numerator == other.numerator && denominator == other.denominator;
    }

private:
    constexpr void normalize() noexcept
    {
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
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const Fraction &f, std::format_context &ctx) const
    {
        return f.denominator == 1 ? std::format_to(ctx.out(), "{}", f.numerator) : std::format_to(ctx.out(), "{}/{}", f.numerator, f.denominator);
    }
};
