#include <doctest.h>
#include "gpu/metal_context.h"
#include <filesystem>
#include <string>
#include <fstream>
#include "gpu/invert.h"
#include <vector>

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

TEST_CASE("invert_gpu matches invert_cpu exactly")
{
    MetalContext ctx;
    const size_t n = 1'000'003;
    std::vector<float> in(n);
    for (int i = 0; i < n; i++)
    {
        in[i] = static_cast<float>(i % 1000) / 1000.0f;
    }

    auto cpu = invert_cpu(in);
    double gpu_ms = -1.0;
    auto gpu = invert_gpu(ctx, in, &gpu_ms);
    REQUIRE(gpu.size() == n);
    size_t mismatch = 0;
    for (int i = 0; i < n; i++)
    {
        if (gpu[i] != cpu[i])
            ++mismatch;
    }
    CHECK(mismatch == 0);
    CHECK(gpu_ms > 0.0);
}

TEST_CASE("invert_gpu handles an empty input")
{
    MetalContext ctx;
    std::vector<float> empty;
    double gpu_ms = -1.0;

    auto out = invert_gpu(ctx, empty, &gpu_ms);
    CHECK(out.empty());
    CHECK(gpu_ms == 0);
}