#include <metal_stdlib>
using namespace metal;

kernel void invert(device const float* in  [[buffer(0)]],
                   device float*       out [[buffer(1)]],
                   constant uint&      n   [[buffer(2)]],
                   uint     i   [[thread_position_in_grid]]
                   )
{
    if (i >= n) return;
    out[i] = 1.0f - in[i];
}
