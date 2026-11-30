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

    static void clamp_point_to_safe_area(Point &point);

    [[nodiscard]] static double get_left_cable_len_mm(double x, double y);

    [[nodiscard]] static double get_right_cable_len_mm(double x, double y);

    [[nodiscard]] static long get_left_cable_len_steps(double x, double y);

    [[nodiscard]] static long get_right_cable_len_steps(double x, double y);

    [[nodiscard]] static long len_mm_to_steps(double length_mm);

    [[nodiscard]] static double steps_to_len_mm(long steps);

    [[nodiscard]] Point current_position() const;

public:
    static constexpr double BOARD_WIDTH_MM = 1825.0; // motor center to motor center
    static constexpr double BOARD_HEIGHT_MM = 950.0; // TODO
    static constexpr double BOARD_EDGE_SAFETY_MARGIN_MM = 300.0;
    static constexpr double BOT_CABLE_HOOK_OFFSET_X_MM = 5.0; // the offset of one cable hook from the center // TODO
    static constexpr double BOT_CABLE_HOOK_OFFSET_Y_MM = 20.0; // TODO
    static constexpr double SPOOL_DIAMETER_MM = 10.0;
    static constexpr double STEPS_PER_REVOLUTION = 1600.0;
    static constexpr double HOME_X_MM = 300.0;
    static constexpr double HOME_Y_MM = 300.0;

    static constexpr bool LEFT_LENGTHEN_DIR = HIGH;
    static constexpr bool RIGHT_LENGTHEN_DIR = LOW;

    static constexpr double SPOOL_CIRCUMFERENCE_MM = M_PI * SPOOL_DIAMETER_MM;
    static constexpr double STEPS_PER_MM = STEPS_PER_REVOLUTION / SPOOL_CIRCUMFERENCE_MM;

    // Length of a single segment of a drawn line.
    static constexpr double SEGMENT_LENGTH_MM = 1.0;
    // Motor speed - microseconds per pulse half-cycle
    static constexpr int PULSE_DELAY = 400;
};
