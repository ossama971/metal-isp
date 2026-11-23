#pragma once

#include <cstdint>
#include <string>
#include <vector>

void write_png8(const std::string &path, int width, int height, int channels,
                const std::vector<uint8_t> &pixels);
/*
 throws std::invalid_argument if channels is not between 1 and 4
 or if the size of pixels does not match width * height * channels.
 */
