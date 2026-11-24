#include <doctest.h>
#include "gpu/metal_context.h"
#include <filesystem>
#include <string>
#include <fstream>

static const std::string kInvertPath = std::string(METAL_ISP_SHADER_DIR) + "/invert.metal";

TEST_CASE("MetalContext Finds GPU")
{
    MetalContext ctx;
    REQUIRE(ctx.device() != nullptr);
    CHECK(ctx.queue() != nullptr);

    std::string name = ctx.device()->name()->utf8String();
    CHECK(name.find("Apple") != std::string::npos);
}

TEST_CASE("make_pipeline compiles invert")
{
    MetalContext ctx;
    auto pipeline = ctx.make_pipeline(kInvertPath, "invert");
    REQUIRE(pipeline);
    CHECK(pipeline->maxTotalThreadsPerThreadgroup() >= 256);
}

TEST_CASE("make_pipeline reports compile errors")
{
    MetalContext ctx;
    const std::string path = std::filesystem::temp_directory_path() / "metal_bad_example.metal";
    {
        std::ofstream f(path);
        f << "kernel void broken( {\n";
    }
    CHECK_THROWS_WITH_AS(ctx.make_pipeline(path, "broken"), doctest::Contains("program_source"), std::runtime_error);
}

TEST_CASE("make_pipeline rejects unknown function")
{
    MetalContext ctx;
    CHECK_THROWS_WITH_AS(ctx.make_pipeline(kInvertPath, "nope"), doctest::Contains("nope"), std::runtime_error);
}

TEST_CASE("make_pipeline rejects missing file")
{
    MetalContext ctx;
    CHECK_THROWS_WITH_AS(ctx.make_pipeline("/no/correct/path.metal", "invert"), doctest::Contains("no/correct/path.metal"), std::runtime_error);
}
