
# launch_kernel
A simple launch kernel demo. It uses KFD and UVM driver ioctl instead of runtime libraries to allocte memory and create queue.
It builds a vector add kernel and launches the kernel from user space with the user mode submission mechanism.  

# AMD

KFD Driver <https://github.com/ROCm/amdgpu>

The KFD launch kernel demo is tested on AMD Ryzen™ AI 9 HX 370 (gfx1150).

# Nvidia

UVM Driver <https://github.com/NVIDIA/open-gpu-kernel-modules>

The UVM launch kernel demo is tested on NVIDIA T400 4GB (TU117).
