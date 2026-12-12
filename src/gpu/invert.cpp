#include "invert.h"
#include <stdexcept>
#include <cstdint>
#include <string>

static const std::string kInvertShader = std::string(METAL_ISP_SHADER_DIR) + "/invert.metal";

std::vector<float>
invert_cpu(const std::vector<float> &in)
{
    std::vector<float> out(in.size());
    if (!in.size())
        return out;
    for (size_t i = 0; i < in.size(); i++)
    {
        out[i] = 1.0f - in[i];
    }

    return out;
}

std::vector<float> invert_gpu(MetalContext &ctx, const std::vector<float> &in, double *gpu_ms)
{
    NS::SharedPtr<NS::AutoreleasePool> pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
    if (in.empty())
    {
        if (gpu_ms != nullptr)
        {
            *gpu_ms = 0.0;
        }
        return {};
    }
    auto pipeline = ctx.make_pipeline(kInvertShader, "invert");
    const uint32_t n = static_cast<uint32_t>(in.size());
    const size_t bytes = in.size() * sizeof(float);

    // setup buffers
    NS::SharedPtr<MTL::Buffer> in_buf = NS::TransferPtr(ctx.device()->newBuffer(in.data(), bytes, MTL::ResourceStorageModeShared));
    NS::SharedPtr<MTL::Buffer> out_buf = NS::TransferPtr(ctx.device()->newBuffer(bytes, MTL::ResourceStorageModeShared));
    if (!in_buf || !out_buf)
        throw std::runtime_error("invert_gpu: cannot allocate GPU buffers");

    // setup comand buffer and encoder
    MTL::CommandBuffer *cmd = ctx.queue()->commandBuffer();
    MTL::ComputeCommandEncoder *enc = cmd->computeCommandEncoder();

    // encoder calls
    enc->setComputePipelineState(pipeline.get());
    enc->setBuffer(in_buf.get(), 0, 0);
    enc->setBuffer(out_buf.get(), 0, 1);
    enc->setBytes(&n, sizeof(n), 2);
    NS::UInteger w = pipeline->threadExecutionWidth();
    enc->dispatchThreads(MTL::Size(n, 1, 1), MTL::Size(w, 1, 1));
    enc->endEncoding();

    cmd->commit();
    cmd->waitUntilCompleted();

    if (cmd->status() != MTL::CommandBufferStatusCompleted)
    {
        std::string why = cmd->error() ? cmd->error()->localizedDescription()->utf8String() : "unknown error";
        throw std::runtime_error("cmd failed with: " + why);
    }
    if (gpu_ms)
    {
        *gpu_ms = (cmd->GPUEndTime() - cmd->GPUStartTime()) * 1000.0;
    }
    const float *result = static_cast<const float *>(out_buf->contents());
    return std::vector<float>(result, result + in.size());
}