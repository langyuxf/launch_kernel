#include <hip/hip_runtime.h>
#include <hip/hip_ext.h>

__global__ void vector_add(uint32_t *a, uint32_t *b, uint32_t *c, uint32_t n)
{
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) {
        c[i] = a[i] + b[i];
    }
}