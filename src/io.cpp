#include "io.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>
#include <stdexcept>

void write_png8(const std::string &path, int width, int height, int channels,
                const std::vector<uint8_t> &pixels)
{
    if (channels > 4 || channels < 1)
    {
        throw std::invalid_argument("Channel must be between 1 and 4");
    }
    if (pixels.size() != (static_cast<std::size_t>(width) * height * channels))
    {
        throw std::invalid_argument("size of pixels not correct");
    }

    int stride_in_bytes = width * channels;
    int stbi_write = stbi_write_png(path.c_str(), width, height, channels,
                                    pixels.data(), stride_in_bytes);
    if (stbi_write == 0)
    {
        throw std::runtime_error("failed to write png : " + path);
    }
}
