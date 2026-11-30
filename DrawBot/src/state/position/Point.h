#pragma once

/// A point on the whiteboard specified in millimeters, with (0, 0) being the top left corner.
///
/// Specifies where the marker should go, not one of the cable hooks.
class Point {
public:
    Point(const double x, const double y) : x(x), y(y) {
    }

    double x;
    double y;
};
