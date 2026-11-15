#include <doctest.h>
#include "test_data.h"
#include "raw_loader.h"

TEST_CASE("Raw Loader")
{
    if (!have_data("DSC_9822.NEF"))
    {
        MESSAGE("data missing, skipped");
        return;
    }
    std::string path_test = data_path("DSC_9822.NEF");
    RawImage raw = load_raw(path_test);

    CHECK_EQ(raw.width, 7378);
    CHECK_EQ(raw.height, 4924);
    REQUIRE(raw.pixels.size() == 36329272);

    CHECK_EQ(raw.pixels[0], 421);
    CHECK_EQ(raw.pixels[1], 952);
    CHECK_EQ(raw.pixels[2], 447);
    CHECK_EQ(raw.pixels[3], 941);

    CHECK_EQ(raw.pixels[14759000], 118);
    CHECK_EQ(raw.pixels[7377], 918);
    CHECK_EQ(raw.pixels[36321894], 42);

    CHECK_EQ(raw.black_level, 0);
    CHECK_EQ(raw.white_level, 16383);

    CHECK(raw.cfa == kRGGB);
    CHECK(raw.make == "Nikon");
    CHECK(raw.model == "D800");

    CHECK(raw.wb_as_shot[0] == doctest::Approx(1.97266).epsilon(1e-4));
    CHECK(raw.wb_as_shot[1] == doctest::Approx(1.0).epsilon(1e-4));
    CHECK(raw.wb_as_shot[2] == doctest::Approx(1.375).epsilon(1e-4));

    CHECK(raw.cam_xyz[0][0] == doctest::Approx(0.7866).epsilon(1e-4));
    CHECK(raw.cam_xyz[0][1] == doctest::Approx(-0.2108).epsilon(1e-4));
    CHECK(raw.cam_xyz[1][1] == doctest::Approx(1.2483).epsilon(1e-4));
    CHECK(raw.cam_xyz[2][2] == doctest::Approx(0.7501).epsilon(1e-4));
}

TEST_CASE("Missing File")
{
    CHECK_THROWS_AS(load_raw("/nothing.NEF"), std::runtime_error);
}

TEST_CASE("Throw JPG")
{
    if (!have_data("DSC_9822.jpg"))
    {
        MESSAGE("data missing, skipped");
        return;
    }
    CHECK_THROWS_AS(load_raw(data_path("DSC_9822.jpg")), std::runtime_error);
}
