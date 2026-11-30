#pragma once

#include <cstdint>

#include "../position/Point.h"

struct MoveCommand {
    [[nodiscard]] Point to_board_point(int img_width_px, int img_height_px) const;

    // M: Move to the specified point without drawing.
    // L: Draw a straight line to the specified point.
    char type;

    // x, y values in image pixels
    uint16_t x;
    uint16_t y;
};
