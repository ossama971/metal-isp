#pragma once
#include <vector>
#include "metal_context.h"

std::vector<float> invert_cpu(const std::vector<float> &in);

std::vector<float> invert_gpu(MetalContext &ctx, const std::vector<float> &in, double *gpu_ms = nullptr);