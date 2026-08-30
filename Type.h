#pragma once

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
