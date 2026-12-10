#include "PositionManager.h"

#include <cmath>

#include "Point.h"
#include "../../Pins.h"

PositionManager::PositionManager() {
    // Assume we're in the default starting position.
    m_left_cable_steps = len_mm_to_steps(get_left_cable_len_mm(HOME_X_MM, HOME_Y_MM));
    m_right_cable_steps = len_mm_to_steps(get_right_cable_len_mm(HOME_X_MM, HOME_Y_MM));
}

bool PositionManager::movement_is_in_progress() const {
    return m_basic_movement_in_progress.has_value();
}

void PositionManager::begin_straight_move_to_point(Point target) {
    if (m_straight_movement_in_progress.has_value() || m_basic_movement_in_progress.has_value()) {
        Serial.println("ERROR: begin_straight_move_to_point called before previous movement finished, ignoring");
        return;
    }

    clamp_point_to_safe_area(target);
    const Point here = current_position();

    m_straight_movement_in_progress = StraightMovementInProgress(here, target);
    // Skip moving to the start point, since we know that we're already there.
    m_straight_movement_in_progress->get_next_point();
    const auto next_point = m_straight_movement_in_progress->get_next_point();
    if (next_point.has_value()) {
        begin_move_to_point(*next_point);
    } else {
        m_straight_movement_in_progress.reset();
    }
}

// Move to a target point by turning both motors proportionally using a variant of Bresenham's algorithm.
void PositionManager::begin_move_to_point(Point target) {
    if (m_basic_movement_in_progress.has_value()) {
        Serial.println("ERROR: begin_move_to_point called before previous movement finished, ignoring");
        return;
    }

    clamp_point_to_safe_area(target);

    const long target_steps_left = get_left_cable_len_steps(target.x, target.y);
    const long target_steps_right = get_right_cable_len_steps(target.x, target.y);

    const long delta_steps_left = target_steps_left - m_left_cable_steps;
    const long delta_steps_right = target_steps_right - m_right_cable_steps;

    if (delta_steps_left == 0 && delta_steps_right == 0) {
        mark_basic_movement_complete();
        return;
    }

    digitalWrite(Pins::DIR_1, delta_steps_left >= 0 ? LEFT_LENGTHEN_DIR : !LEFT_LENGTHEN_DIR);
    digitalWrite(Pins::DIR_2, delta_steps_right >= 0 ? RIGHT_LENGTHEN_DIR : !RIGHT_LENGTHEN_DIR);

    m_basic_movement_in_progress = BasicMovementInProgress(delta_steps_left, delta_steps_right);

    // Correct once m_movement_in_progress has been fully executed.
    m_left_cable_steps = target_steps_left;
    m_right_cable_steps = target_steps_right;

    Serial.printf("[begin_move_to_point] target mm=(%.1f,%.1f), target steps L=%ld R=%ld, delta steps L=%ld R=%ld\n",
                  target.x, target.y, target_steps_left, target_steps_right,
                  delta_steps_left, delta_steps_right);
}

void PositionManager::move_half_pulse() {
    if (!m_basic_movement_in_progress.has_value()) return;
    auto &movement = m_basic_movement_in_progress.value();

    if (movement.pulse_pins_off) {
        movement.pulse_pins_off = false;

        movement.accumulator_left += movement.abs_delta_steps_left;
        movement.accumulator_right += movement.abs_delta_steps_right;

        if (movement.accumulator_left >= movement.max_steps) {
            movement.accumulator_left -= movement.max_steps;
            digitalWrite(Pins::PUL_1, HIGH);
        }
        if (movement.accumulator_right >= movement.max_steps) {
            movement.accumulator_right -= movement.max_steps;
            digitalWrite(Pins::PUL_2, HIGH);
        }
    } else {
        movement.pulse_pins_off = true;

        digitalWrite(Pins::PUL_1, LOW);
        digitalWrite(Pins::PUL_2, LOW);

        movement.iteration++;
        if (movement.iteration >= movement.max_steps) {
            mark_basic_movement_complete();
        }
    }
}

void PositionManager::mark_basic_movement_complete() {
    m_basic_movement_in_progress.reset();
    if (m_straight_movement_in_progress.has_value()) {
        const auto next_point = m_straight_movement_in_progress->get_next_point();
        if (next_point.has_value()) {
            begin_move_to_point(*next_point);
        } else {
            m_straight_movement_in_progress.reset();
        }
    }
}

void PositionManager::begin_move_to_home() {
    begin_move_to_point(Point(HOME_X_MM, HOME_Y_MM));
}

void PositionManager::clamp_point_to_safe_area(Point &point) {
    point.x = std::clamp(point.x, BOARD_LEFT_SAFETY_MARGIN_MM, BOARD_WIDTH_MM - BOARD_RIGHT_SAFETY_MARGIN_MM);
    point.y = std::clamp(point.y, BOARD_TOP_SAFETY_MARGIN_MM, BOARD_HEIGHT_MM - BOARD_BOTTOM_SAFETY_MARGIN_MM);
}

float PositionManager::get_left_cable_len_mm(const float x, const float y) {
    const float left_cable_hook_x = x - BOT_CABLE_HOOK_OFFSET_X_MM;
    const float left_cable_hook_y = y - BOT_CABLE_HOOK_OFFSET_Y_MM;

    return std::sqrt(left_cable_hook_x * left_cable_hook_x + left_cable_hook_y * left_cable_hook_y);
}

float PositionManager::get_right_cable_len_mm(const float x, const float y) {
    const float right_cable_hook_x = x + BOT_CABLE_HOOK_OFFSET_X_MM;
    const float right_cable_hook_y = y - BOT_CABLE_HOOK_OFFSET_Y_MM;

    const float d_hook_x = BOARD_WIDTH_MM - right_cable_hook_x;
    return std::sqrt(d_hook_x * d_hook_x + right_cable_hook_y * right_cable_hook_y);
}

long PositionManager::get_left_cable_len_steps(const float x, const float y) {
    return len_mm_to_steps(get_left_cable_len_mm(x, y));
}

long PositionManager::get_right_cable_len_steps(const float x, const float y) {
    return len_mm_to_steps(get_right_cable_len_mm(x, y));
}

long PositionManager::len_mm_to_steps(const float length_mm) {
    return std::lround(length_mm * STEPS_PER_MM);
}

float PositionManager::steps_to_len_mm(const long steps) {
    return static_cast<float>(steps) / STEPS_PER_MM;
}

Point PositionManager::current_position() const {
    constexpr float width_diff = BOARD_WIDTH_MM - BOT_CABLE_HOOK_OFFSET_X_MM * 2.0;

    const float left_side = steps_to_len_mm(m_left_cable_steps);
    const float right_side = steps_to_len_mm(m_right_cable_steps);

    const auto left_hook_x = (
                                 left_side * left_side
                                 - right_side * right_side
                                 + width_diff * width_diff
                             ) / (2.0f * width_diff);

    const float hooks_y = std::sqrt(std::max(0.0f, left_side * left_side - left_hook_x * left_hook_x));

    return {left_hook_x + BOT_CABLE_HOOK_OFFSET_X_MM, hooks_y + BOT_CABLE_HOOK_OFFSET_Y_MM};
}
