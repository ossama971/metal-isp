#pragma once // cause the current header file to be included only once in a single compilation.
#include <cstdint>
#include <array>
#include <vector>

//  Row-Major indexing => point(x,y) is at y * width + x
//  RGB has 3 values => (y * width + x) * 3 for R channel, then G +1 and B + 2

struct Roi
{
    int x, y, w, h;
};
enum class Cfa : std::uint8_t
{
    R = 0,
    G = 1,
    B = 2
};

using CfaPattern = std::array<std::array<Cfa, 2>, 2>; // 2x2
using Mat3 = std::array<std::array<float, 3>, 3>;     // 3x3

struct Mosaic
{
    int width = 0;
    int height = 0;
    CfaPattern cfa{};
    std::vector<float> data;
    Mosaic() = default;
    Mosaic(int w, int h, CfaPattern p);
    float &at(int x, int y);      // float& => reference
    float at(int x, int y) const; // float => copy
    Cfa color(int x, int y) const;
};

struct RgbImage
{
    int width = 0;
    int height = 0;
    std::vector<float> data;
    RgbImage() = default;
    RgbImage(int w, int h);
    float *px(int x, int y); // R location only [1]->G ,[2]->B
    const float *px(int x, int y) const;
};

inline constexpr CfaPattern kRGGB = {{{Cfa::R, Cfa::G}, {Cfa::G, Cfa::B}}}; // NIKON D800 Cfa
// Rest are reserve for other cameras
inline constexpr CfaPattern kBGGR = {{{Cfa::B, Cfa::G}, {Cfa::G, Cfa::R}}};
inline constexpr CfaPattern kGRBG = {{{Cfa::G, Cfa::R}, {Cfa::B, Cfa::G}}};
inline constexpr CfaPattern kGBRG = {{{Cfa::G, Cfa::B}, {Cfa::R, Cfa::G}}};