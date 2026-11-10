#include "image.h"

Mosaic::Mosaic(int w, int h, CfaPattern p)
{
    width = w;
    height = h;
    cfa = p;
    data.assign(static_cast<std::size_t>(w) * h, 0.0f);
}

float &Mosaic::at(int x, int y)
{
    return data[y * width + x];
}

float Mosaic::at(int x, int y) const
{
    return data[y * width + x];
}

Cfa Mosaic::color(int x, int y) const
{
    return cfa[y % 2][x % 2];
}

RgbImage::RgbImage(int w, int h)
{
    width = w;
    height = h;
    data.assign(static_cast<std::size_t>(w) * h * 3, 0.0f);
}

float *RgbImage::px(int x, int y)
{
    return &data[(y * width + x) * 3];
}

const float *RgbImage::px(int x, int y) const
{
    return &data[(y * width + x) * 3];
}
