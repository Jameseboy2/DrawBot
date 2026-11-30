#include "MoveCommand.h"

#include <algorithm>

#include "../position/PositionManager.h"

Point MoveCommand::to_board_point(const int img_width_px, const int img_height_px) const {
    if (img_width_px == 0 || img_height_px == 0) {
        return Point(PositionManager::BOARD_WIDTH_MM / 2.0, PositionManager::BOARD_HEIGHT_MM / 2.0);
    }

    constexpr float usable_width_mm =
            PositionManager::BOARD_WIDTH_MM - 2.0 * PositionManager::BOARD_EDGE_SAFETY_MARGIN_MM;
    constexpr float usable_height_mm =
            PositionManager::BOARD_HEIGHT_MM - 2.0 * PositionManager::BOARD_EDGE_SAFETY_MARGIN_MM;

    const float max_scale_x = usable_width_mm / static_cast<float>(img_width_px);
    const float max_scale_y = usable_height_mm / static_cast<float>(img_height_px);
    const float scale = std::min(max_scale_x, max_scale_y);

    const float scaled_width_mm = static_cast<float>(img_width_px) * scale;
    const float scaled_height_mm = static_cast<float>(img_height_px) * scale;

    const float offset_x_mm = (PositionManager::BOARD_WIDTH_MM - scaled_width_mm) / 2.0;
    const float offset_y_mm = (PositionManager::BOARD_HEIGHT_MM - scaled_height_mm) / 2.0;

    const auto result = Point(
        offset_x_mm + static_cast<float>(this->x) * scale,
        offset_y_mm + static_cast<float>(this->y) * scale
    );
    return result;
}
