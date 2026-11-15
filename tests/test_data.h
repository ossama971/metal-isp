#pragma once
#include <filesystem>
#include <string>
inline std::string data_path(const std::string &name)
{
    return std::string(METAL_ISP_DATA_DIR) + "/" + name;
}
inline bool have_data(const std::string &name)
{
    return std::filesystem::exists(data_path(name));
}
