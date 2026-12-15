#pragma once

#include "lwip/err.h"
#include <vector>
#include <string>
#include <optional>

// The height a desk's user last set on the website
struct SavedPosition
{
    std::string desk_id;
    int position_mm;
};

std::optional<std::vector<std::string>> get_desk_data();
std::optional<std::vector<SavedPosition>> get_saved_positions();
err_t set_desk_height(const std::string& desk_id, int height_mm);
