#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include "image.h"

struct RawImage
{
    int width = 0;
    int height = 0;

    CfaPattern cfa{};
    std::vector<uint16_t> pixels;

    float black_level = 0.0f;
    float white_level = 0.0f;

    std::array<float, 3> wb_as_shot{};

    Mat3 cam_xyz{};

    std::string make;
    std::string model;
};

RawImage load_raw(const std::string &path);