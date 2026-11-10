#include "doctest.h"
#include "image.h"

TEST_CASE("Mosaic indexing")
{
    Mosaic m(4, 3, kRGGB);
    REQUIRE(m.data.size() == 12);
    m.at(1, 2) = 5.f;
    CHECK(m.data[9] == 5.f);
    CHECK_EQ(m.color(0, 0), Cfa::R);
    CHECK_EQ(m.color(0, 1), Cfa::G);
    CHECK_EQ(m.color(1, 0), Cfa::G);
    CHECK_EQ(m.color(1, 1), Cfa::B);
    CHECK_EQ(m.color(2, 2), Cfa::R);
}

TEST_CASE("RgbImage indexing")
{
    RgbImage im(4, 3);
    REQUIRE(im.data.size() == 36); // 12x3
    im.px(1, 2)[1] = 7.f;          // G pixel
    CHECK_EQ(im.data[28], 7.f);
}
