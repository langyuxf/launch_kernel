#include <cuda.h>


// nvcc --ptx --gpu-architecture=compute_75 test.cu -o test.ptx

// nvcc --cubin --gpu-architecture=compute_75 --gpu-code=sm_75 test.cu -o test.cubin

// cuobjdump -elf test.cubin

// 0x3c8 表示constant buffer的offset相对于cubin
// 0x17c 表示constant buffer的size
// 8    3c8    17c  0  4          PROGBITS       2    0        9 .nv.constant0._Z9vectorAddPjS_S_j

// 9    580    100  0 80          PROGBITS       6    5  c000004 .text._Z9vectorAddPjS_S_j


// https://docs.nvidia.com/cuda/cuda-binary-utilities/index.html#turing-instruction-set
// Streaming ASSembler
// cuobjdump -sass  test.cubin

        // code for sm_75
        //         Function : _Z9vectorAddPjS_S_j
        // .headerflags    @"EF_CUDA_TEXMODE_UNIFIED EF_CUDA_64BIT_ADDRESS EF_CUDA_SM75 EF_CUDA_VIRTUAL_SM(EF_CUDA_SM75)"
        // /*0000*/                   MOV R1, c[0x0][0x28] ;                            /* 0x00000a0000017a02 */
        //                                                                              /* 0x000fc40000000f00 */
        // /*0010*/                   S2R R6, SR_CTAID.X ;                              /* 0x0000000000067919 */
        //                                                                              /* 0x000e280000002500 */
        // /*0020*/                   S2R R3, SR_TID.X ;                                /* 0x0000000000037919 */
        //                                                                              /* 0x000e240000002100 */
        // /*0030*/                   IMAD R6, R6, c[0x0][0x0], R3 ;                    /* 0x0000000006067a24 */
        //                                                                              /* 0x001fca00078e0203 */
        // /*0040*/                   ISETP.GE.U32.AND P0, PT, R6, c[0x0][0x178], PT ;  /* 0x00005e0006007a0c */
        //                                                                              /* 0x000fd80003f06070 */
        // /*0050*/               @P0 EXIT ;                                            /* 0x000000000000094d */
        //                                                                              /* 0x000fea0003800000 */
        // /*0060*/                   MOV R7, 0x4 ;                                     /* 0x0000000400077802 */
        //                                                                              /* 0x000fca0000000f00 */
        // /*0070*/                   IMAD.WIDE R4, R6, R7, c[0x0][0x168] ;             /* 0x00005a0006047625 */
        //                                                                              /* 0x000fc800078e0207 */
        // /*0080*/                   IMAD.WIDE R2, R6, R7, c[0x0][0x160] ;             /* 0x0000580006027625 */
        //                                                                              /* 0x000fc800078e0207 */
        // /*0090*/                   LDG.E.SYS R4, [R4] ;                              /* 0x0000000004047381 */
        //                                                                              /* 0x000ea800001ee900 */
        // /*00a0*/                   LDG.E.SYS R3, [R2] ;                              /* 0x0000000002037381 */
        //                                                                              /* 0x000ea200001ee900 */
        // /*00b0*/                   IMAD.WIDE R6, R6, R7, c[0x0][0x170] ;             /* 0x00005c0006067625 */
        //                                                                              /* 0x000fe200078e0207 */
        // /*00c0*/                   IADD3 R9, R4, R3, RZ ;                            /* 0x0000000304097210 */
        //                                                                              /* 0x004fd00007ffe0ff */
        // /*00d0*/                   STG.E.SYS [R6], R9 ;                              /* 0x0000000906007386 */
        //                                                                              /* 0x000fe2000010e900 */
        // /*00e0*/                   EXIT ;                                            /* 0x000000000000794d */
        //                                                                              /* 0x000fea0003800000 */
        // /*00f0*/                   BRA 0xf0;                                         /* 0xfffffff000007947 */
        //                                                                              /* 0x000fc0000383ffff */

// 可以看到, 数组的size n位于constant buffer的最后一个DW
// constant buffer的size为0x17c和nv.constant0的size对应

// c[0x0][0x160] -> a
// c[0x0][0x168] -> b
// c[0x0][0x170] -> c
// c[0x0][0x178] -> n

// kernel arg 由runtime按顺序写入

// nvcc --fatbin --gpu-architecture=compute_80 --gpu-code=sm_86 vector_add.cu -o vector_add.fatbin

__global__ void vectorAdd(uint32_t *a, uint32_t *b, uint32_t *c, uint32_t n)
{
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) {
        c[i] = a[i] + b[i];
    }
}

int main(int argc, char *argv[]) {

	return 0;
}
