#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <vector>
#include <format>
#include "gpu/invert.h"

static double median(std::vector<double> values)
{
    std::sort(values.begin(), values.end());
    return values[values.size() / 2];
}

// auto t0 = std::chrono::steady_clock::now();
// std::vector<float> out = invert_cpu(in);
// auto t1 = std::chrono::steady_clock::now();
// double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

int main()
{
    NS::SharedPtr<NS::AutoreleasePool> pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
    try
    {
        MetalContext ctx;
        const size_t n = size_t{7378} * 4924;
        std::vector<float> in(n);
        for (size_t i = 0; i < n; i++)
            in[i] = static_cast<float>(i % 1000) / 1000.0f;

        // cpu runs
        std::vector<double> cpu_ms;
        std::vector<float> cpu_out;
        double ms;
        for (size_t i = 0; i < 5; i++)
        {
            auto t0 = std::chrono::steady_clock::now();
            cpu_out = invert_cpu(in);
            auto t1 = std::chrono::steady_clock::now();
            ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
            cpu_ms.push_back(ms);
        }

        // gpu warm up
        invert_gpu(ctx, in);
        double kernel_ms = 0.0;
        std::vector<double> kernel_times, wall_times;
        std::vector<float> gpu_out;
        for (size_t i = 0; i < 5; i++)
        {
            auto t0 = std::chrono::steady_clock::now();
            gpu_out = invert_gpu(ctx, in, &kernel_ms);
            auto t1 = std::chrono::steady_clock::now();
            ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
            wall_times.push_back(ms);
            kernel_times.push_back(kernel_ms);
        }

        std::cout << std::format("gpu_hello: {} floats ({:.2f} MB per buffer) on {}\n", n, n * sizeof(float) / 1e6, ctx.device()->name()->utf8String());
        std::cout << std::format("GPU kernel : {:.2f} ms (median of 5)\n", median(kernel_times));
        std::cout << std::format("GPU call, wall clock : {:.2f} ms (median of 5)\n", median(wall_times));
        std::cout << std::format("CPU invert : {:.2f} ms (median of 5)\n", median(cpu_ms));
        std::cout << std::format("Results Match : {}\n", gpu_out == cpu_out ? "yes" : "no");
    }
    catch (const std::exception &e)
    {
        std::cerr << "gpu_hello: " << e.what() << '\n';
        return 1;
    }
    return 0;
}