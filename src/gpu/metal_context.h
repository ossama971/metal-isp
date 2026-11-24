#pragma once
#include <string>
#include <Foundation/Foundation.hpp>
#include <Metal/Metal.hpp>

class MetalContext
{
public:
    MetalContext();
    MetalContext(const MetalContext &) = delete;            // forbid making a copy construction (once in the whole program context)
    MetalContext &operator=(const MetalContext &) = delete; // no copy assignment (ctxA=ctxB)

    MTL::Device *device() const;
    MTL::CommandQueue *queue() const;

    NS::SharedPtr<MTL::ComputePipelineState> make_pipeline(const std::string &shader_path, const std::string &function_name);

private:
    NS::SharedPtr<MTL::Device> device_;
    NS::SharedPtr<MTL::CommandQueue> queue_;
};
