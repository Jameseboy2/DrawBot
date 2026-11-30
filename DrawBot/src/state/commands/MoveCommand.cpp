#include "MoveCommand.h"

#include <algorithm>

#include "../position/PositionManager.h"

Point MoveCommand::to_board_point(const int img_width_px, const int img_height_px) const {
    if (img_width_px == 0 || img_height_px == 0) {
        return Point(PositionManager::BOARD_WIDTH_MM / 2.0, PositionManager::BOARD_HEIGHT_MM / 2.0);
    }

    constexpr double usable_width_mm =
            PositionManager::BOARD_WIDTH_MM - 2.0 * PositionManager::BOARD_EDGE_SAFETY_MARGIN_MM;
    constexpr double usable_height_mm =
            PositionManager::BOARD_HEIGHT_MM - 2.0 * PositionManager::BOARD_EDGE_SAFETY_MARGIN_MM;

    const double max_scale_x = usable_width_mm / static_cast<double>(img_width_px);
    const double max_scale_y = usable_height_mm / static_cast<double>(img_height_px);
    const double scale = std::min(max_scale_x, max_scale_y);

    const double scaled_width_mm = static_cast<double>(img_width_px) * scale;
    const double scaled_height_mm = static_cast<double>(img_height_px) * scale;

    const double offset_x_mm = (PositionManager::BOARD_WIDTH_MM - scaled_width_mm) / 2.0;
    const double offset_y_mm = (PositionManager::BOARD_HEIGHT_MM - scaled_height_mm) / 2.0;

    const auto result = Point(
        offset_x_mm + static_cast<double>(this->x) * scale,
        offset_y_mm + static_cast<double>(this->y) * scale
    );
    return result;
}
