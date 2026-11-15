#include "raw_loader.h"
#include <libraw.h>
#include <memory>
#include <stdexcept>

RawImage load_raw(const std::string &path)
{
    auto processor = std::make_unique<LibRaw>();
    int file = processor->open_file(path.c_str());
    if (file != 0)
        throw std::runtime_error("Can't open the file: " + path + ": " + libraw_strerror(file));
    int unpacked = processor->unpack();
    if (unpacked != 0)
        throw std::runtime_error("Can't unpack the file: " + path + ": " + libraw_strerror(unpacked));

    const auto &data = processor->imgdata.idata;
    const auto &sizes = processor->imgdata.sizes;
    const auto &color = processor->imgdata.color;
    const auto &rawData = processor->imgdata.rawdata;

    if (data.filters == 0 || data.colors != 3)
        throw std::runtime_error("Wrong raw data format");
    RawImage image;
    image.width = sizes.width;
    image.height = sizes.height;

    image.make = std::string(data.make);
    image.model = std::string(data.model);

    image.black_level = color.black + color.cblack[0];
    image.white_level = color.maximum;
    for (int i = 0; i < 3; i++)
    {
        image.wb_as_shot[i] = color.cam_mul[i] / color.cam_mul[1]; // divide each by the Green
    }
    for (int r = 0; r < 3; r++)
    {
        for (int c = 0; c < 3; c++)
        {
            image.cam_xyz[r][c] = color.cam_xyz[r][c];
        }
    }
    for (int r = 0; r < 2; r++)
    {
        for (int c = 0; c < 2; c++)
        {
            int filterColor = processor->COLOR(r, c);
            if (filterColor == 0)
            {
                image.cfa[r][c] = Cfa::R;
            }
            else if (filterColor == 1 || filterColor == 3)
            {
                image.cfa[r][c] = Cfa::G;
            }
            else if (filterColor == 2)
            {
                image.cfa[r][c] = Cfa::B;
            }
            else
            {
                throw std::runtime_error("Incorrect Color Filter Array");
            }
        }
    }

    image.pixels.assign(static_cast<std::size_t>(image.width) * image.height, 0);
    int stride = sizes.raw_pitch / sizeof(rawData.raw_image[0]);
    const int top = sizes.top_margin;
    const int left = sizes.left_margin;
    for (int r = 0; r < image.height; r++)
    {
        for (int c = 0; c < image.width; c++)
        {
            uint16_t pixel = rawData.raw_image[(top + r) * stride + (left + c)];
            image.pixels[r * image.width + c] = pixel;
        }
    }

    return image;
}
