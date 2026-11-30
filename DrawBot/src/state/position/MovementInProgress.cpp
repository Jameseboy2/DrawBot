#include "MovementInProgress.h"

#include <algorithm>
#include <cmath>
#include <optional>

#include "Point.h"
#include "PositionManager.h"

BasicMovementInProgress::BasicMovementInProgress(
    const long delta_steps_left,
    const long delta_steps_right
) : abs_delta_steps_left(std::labs(delta_steps_left)),
    abs_delta_steps_right(std::labs(delta_steps_right)),
    max_steps(std::max(abs_delta_steps_left, abs_delta_steps_right)),
    iteration(0),
    accumulator_left(0),
    accumulator_right(0),
    pulse_pins_off(true) {
}

StraightMovementInProgress::StraightMovementInProgress(
    const Point start_point,
    const Point target_point
) : start_point(start_point),
    dx(target_point.x - start_point.x),
    dy(target_point.y - start_point.y),
    iteration(0) {
    const float distance = std::sqrt(dx * dx + dy * dy);
    segment_count = std::max(1, static_cast<int>(ceil(distance / PositionManager::SEGMENT_LENGTH_MM)));
}

std::optional<Point> StraightMovementInProgress::get_next_point() {
    if (iteration > segment_count) {
        return std::nullopt;
    }

    const float fraction_moved = static_cast<float>(iteration) / static_cast<float>(segment_count);
    const float target_x = start_point.x + fraction_moved * dx;
    const float target_y = start_point.y + fraction_moved * dy;

    iteration++;
    return Point(target_x, target_y);
}
