#pragma once

#include <optional>

#include "Point.h"

/// A movement where we just want to get from point A to point B and don't care about the path we take to get there.
struct BasicMovementInProgress {
    BasicMovementInProgress(long delta_steps_left, long delta_steps_right);

    long abs_delta_steps_left;
    long abs_delta_steps_right;
    long max_steps;

    int iteration;
    long accumulator_left;
    long accumulator_right;

    bool pulse_pins_off;
};

/// A movement where we want to get from point A to point B in a straight line.
struct StraightMovementInProgress {
    StraightMovementInProgress(Point start_point, Point target_point);

    std::optional<Point> get_next_point();

    Point start_point;

    float dx;
    float dy;

    int segment_count;
    int iteration;
};
