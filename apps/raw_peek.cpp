#include <cstdint>
#include <iostream>
#include "raw_loader.h"
#include "image.h"
#include <cmath>
#include "io.h"
#include <algorithm>
#include <string>
#include <stdexcept>
#include <format>

static uint8_t to_display8(uint16_t value, float max_value)
{
    float pixel = static_cast<float>(value) / max_value;
    pixel = std::sqrt(pixel);
    pixel = std::lround(pixel * 255);
    return static_cast<uint8_t>(pixel);
}

int main(int argc, char **argv)
{

    if (argc != 3 && argc != 7)
    {
        std::cerr << "usage: raw_peek <in.nef> <out.png> [x y w h] \n";
        return 1;
    }

    try
    {
        RawImage raw = load_raw(argv[1]);
        float maxValue = *std::max_element(raw.pixels.begin(), raw.pixels.end());
        Roi window;
        std::string message;

        if (argc == 7)
        {
            window.x = std::stoi(argv[3]);
            window.y = std::stoi(argv[4]);
            window.w = std::stoi(argv[5]);
            window.h = std::stoi(argv[6]);
            if (window.x < 0 || window.y < 0 || window.h <= 0 || window.w <= 0 || window.y + window.h > raw.height || window.x + window.w > raw.width)
                throw std::invalid_argument("Values are out of Image bounds");
            message = std::format("{} : cropped window of {} x {}, max {} -> {} \n", argv[1], argv[5], argv[6], maxValue, argv[2]);
        }
        else
        {
            window.x = 0;
            window.y = 0;
            window.w = raw.width;
            window.h = raw.height;
            message = std::format("{} : {} x {}, max {} -> {} \n", argv[1], raw.width, raw.height, maxValue, argv[2]);
        }

        std::vector<uint8_t> display;
        display.assign(window.w * window.h, 0);
        for (int y = 0; y < window.h; y++)
            for (int x = 0; x < window.w; x++)
            {
                display[y * window.w + x] = to_display8(raw.pixels[(window.y + y) * raw.width + (x + window.x)], maxValue);
            }
        write_png8(argv[2], window.w, window.h, 1, display);
        std::cout << message;
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "unexpected error: " << e.what() << '\n';
        return 1;
    }
}