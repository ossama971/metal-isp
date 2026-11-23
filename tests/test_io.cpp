#include <doctest.h>
#include "io.h"
#include <filesystem>
#include <fstream>

TEST_CASE("write_png8: Writes a PNG file")
{
    const std::vector<uint8_t> pixels = {255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255};
    const std::string path = (std::filesystem::temp_directory_path() / "metal_isp_test.png").string();
    if (std::filesystem::exists(path))
    {
        std::filesystem::remove(path);
    }
    write_png8(path, 2, 2, 3, pixels);
    CHECK(std::filesystem::exists(path));
    CHECK(std::filesystem::file_size(path) > 0);

    char pngCheck[4];
    REQUIRE(std::ifstream(path, std::ios::binary)
                .read(pngCheck, 4));

    CHECK(static_cast<u_char>(pngCheck[0]) == 0x89);
    CHECK(pngCheck[1] == 'P');
    CHECK(pngCheck[2] == 'N');
    CHECK(pngCheck[3] == 'G');
}

TEST_CASE("write_png8: Throw when file not exists")
{
    const std::vector<uint8_t> pixels = {255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255};
    CHECK_THROWS_AS(write_png8("no/path/is/here.png", 2, 2, 3, pixels), std::runtime_error);
}

TEST_CASE("write_png8: reject wrong pixel count")
{
    const std::vector<uint8_t> pixels = {255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255};
    const std::string path = (std::filesystem::temp_directory_path() / "metal_isp_test.png").string();
    if (std::filesystem::exists(path))
    {
        std::filesystem::remove(path);
    }
    CHECK_THROWS_AS(write_png8(path, 2, 2, 3, pixels), std::invalid_argument);
}
