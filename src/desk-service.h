#include "wifi-connector.h"
#include <vector>
#include <string>
#include <optional>

std::optional<std::vector<std::string>> get_desk_data();
err_t set_desk_height(const std::string& desk_id, int height_mm);