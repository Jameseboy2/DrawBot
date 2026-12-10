#pragma once

#include <Arduino.h>
#include <optional>

#include "MovementInProgress.h"
#include "Point.h"

class PositionManager {
public:
    PositionManager();

    [[nodiscard]] bool movement_is_in_progress() const;

    void begin_straight_move_to_point(Point target);

    void begin_move_to_point(Point target);

    void move_half_pulse();

    void begin_move_to_home();

private:
    // The number of motor steps the cables are away from being fully wound.
    long m_left_cable_steps;
    long m_right_cable_steps;

    std::optional<BasicMovementInProgress> m_basic_movement_in_progress;
    std::optional<StraightMovementInProgress> m_straight_movement_in_progress;

    void mark_basic_movement_complete();

    static void clamp_point_to_safe_area(Point &point);

    [[nodiscard]] static float get_left_cable_len_mm(float x, float y);

    [[nodiscard]] static float get_right_cable_len_mm(float x, float y);

    [[nodiscard]] static long get_left_cable_len_steps(float x, float y);

    [[nodiscard]] static long get_right_cable_len_steps(float x, float y);

    [[nodiscard]] static long len_mm_to_steps(float length_mm);

    [[nodiscard]] static float steps_to_len_mm(long steps);

    [[nodiscard]] Point current_position() const;

public:
    static constexpr float BOARD_WIDTH_MM = 1825.0; // motor center to motor center
    static constexpr float BOARD_HEIGHT_MM = 1250.0;
    static constexpr float BOARD_TOP_SAFETY_MARGIN_MM = 150.0;
    static constexpr float BOARD_LEFT_SAFETY_MARGIN_MM = 300.0;
    static constexpr float BOARD_RIGHT_SAFETY_MARGIN_MM = 300.0;
    static constexpr float BOARD_BOTTOM_SAFETY_MARGIN_MM = 450.0;
    static constexpr float BOT_CABLE_HOOK_OFFSET_X_MM = 23.0; // the offset of one cable hook from the center
    static constexpr float BOT_CABLE_HOOK_OFFSET_Y_MM = 28.6;
    static constexpr float SPOOL_DIAMETER_MM = 12.7;
    static constexpr float STEPS_PER_REVOLUTION = 800.0;
    static constexpr float HOME_X_MM = 305.0; // 1 foot
    static constexpr float HOME_Y_MM = 305.0; // 1 foot

    static constexpr bool LEFT_LENGTHEN_DIR = HIGH;
    static constexpr bool RIGHT_LENGTHEN_DIR = LOW;

    static constexpr float SPOOL_CIRCUMFERENCE_MM = M_PI * SPOOL_DIAMETER_MM;
    static constexpr float STEPS_PER_MM = STEPS_PER_REVOLUTION / SPOOL_CIRCUMFERENCE_MM;

    // Length of a single segment of a drawn line.
    static constexpr float SEGMENT_LENGTH_MM = 1.0;
    // Motor speed - microseconds per pulse half-cycle
    static constexpr int PULSE_DELAY = 300;
};
