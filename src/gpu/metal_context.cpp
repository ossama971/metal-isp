#include "metal_context.h"
#include <stdexcept>
#include <fstream>
#include <sstream>

static std::string read_text_file(const std::string &path)
{
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("Cannot open file: " + path);
    std::stringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

static const NS::String *convert_to_NS(const std::string &str)
{
    return NS::String::string(str.c_str(), NS::UTF8StringEncoding);
}

MetalContext::MetalContext()
{
    NS::SharedPtr<NS::AutoreleasePool> pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
    device_ = NS::TransferPtr(MTL::CreateSystemDefaultDevice());
    if (!device_)
        throw std::runtime_error("No Metal GPU found");
    queue_ = NS::TransferPtr(device_->newCommandQueue());
    if (!queue_)
        throw std::runtime_error("Failed to create command queue");
}

MTL::Device *MetalContext::device() const
{
    return device_.get();
}

MTL::CommandQueue *MetalContext::queue() const
{
    return queue_.get();
}

NS::SharedPtr<MTL::ComputePipelineState> MetalContext::make_pipeline(const std::string &shader_path, const std::string &function_name)
{
    NS::SharedPtr<NS::AutoreleasePool> pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
    std::string source_text = read_text_file(shader_path);
    NS::Error *error = nullptr;
    std::string why;
    NS::SharedPtr<MTL::Library> library = NS::TransferPtr(device_->newLibrary(convert_to_NS(source_text), nullptr, &error));
    if (!library)
    {
        why = error ? error->localizedDescription()->utf8String() : "unknown error";
        throw std::runtime_error("failed at: " + shader_path + " with error: " + error->localizedDescription()->utf8String());
    }
    NS::SharedPtr<MTL::Function> function = NS::TransferPtr(library->newFunction(convert_to_NS(function_name)));
    if (!function)
    {
        why = error ? error->localizedDescription()->utf8String() : "unknown error";
        throw std::runtime_error("failed at: " + shader_path + " no such function found with the name: " + function_name);
    }
    NS::SharedPtr<MTL::ComputePipelineState> pipeline = NS::TransferPtr(device_->newComputePipelineState(function.get(), &error));
    if (!pipeline)
    {
        why = error ? error->localizedDescription()->utf8String() : "unknown error";
        throw std::runtime_error("failed at: " + shader_path + " with error: " + error->localizedDescription()->utf8String());
    }
    return pipeline;
}