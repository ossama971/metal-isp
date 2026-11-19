#pragma once

#include <cstdint>
#include <string>
#include <vector>

void write_png8(const std::string &path, int width, int height, int channels,
                const std::vector<uint8_t> &pixels);
