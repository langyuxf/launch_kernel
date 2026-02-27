// #include "nv_gpu.h"

#define NV50_GRAPH_SERIALIZE					    0x00000110

#define NVE4_COMPUTE_LAUNCH_DESC_ADDRESS			0x000002b4
#define NVE4_COMPUTE_LAUNCH_DESC_ADDRESS__SHR			8

#define NVE4_COMPUTE_LAUNCH					        0x000002bc


#define NVC5C0_WAIT_FOR_IDLE                                                                               0x0110
#define NVC5C0_WAIT_FOR_IDLE_V                                                                               31:0

#define NVC5C0_SEND_PCAS_A                                                                                 0x02b4
#define NVC5C0_SEND_PCAS_A_QMD_ADDRESS_SHIFTED8                                                              31:0

#define NVC5C0_SEND_PCAS_B                                                                                 0x02b8
#define NVC5C0_SEND_PCAS_B_FROM                                                                              23:0
#define NVC5C0_SEND_PCAS_B_DELTA                                                                            31:24

#define NVC5C0_SEND_SIGNALING_PCAS_B                                                                       0x02bc
#define NVC5C0_SEND_SIGNALING_PCAS_B_INVALIDATE                                                               0:0
#define NVC5C0_SEND_SIGNALING_PCAS_B_INVALIDATE_FALSE                                                  0x00000000
#define NVC5C0_SEND_SIGNALING_PCAS_B_INVALIDATE_TRUE                                                   0x00000001
#define NVC5C0_SEND_SIGNALING_PCAS_B_SCHEDULE                                                                 1:1
#define NVC5C0_SEND_SIGNALING_PCAS_B_SCHEDULE_FALSE                                                    0x00000000
#define NVC5C0_SEND_SIGNALING_PCAS_B_SCHEDULE_TRUE                                                     0x00000001

// graphics
#define SUBC_3D(m) 0, (m)
#define NVC0_3D(n) SUBC_3D(NVC0_3D_##n)
#define NVE4_3D(n) SUBC_3D(NVE4_3D_##n)

// compute
#define SUBC_CP(m) 1, (m)
#define NVE4_CP(n) SUBC_CP(NVE4_COMPUTE_##n)

#define NVC8B5_OFFSET_IN_UPPER                                                  (0x00000400)
#define NVC8B5_OFFSET_IN_UPPER_UPPER                                            24:0
#define NVC8B5_OFFSET_IN_LOWER                                                  (0x00000404)
#define NVC8B5_OFFSET_IN_LOWER_VALUE                                            31:0
#define NVC8B5_OFFSET_OUT_UPPER                                                 (0x00000408)
#define NVC8B5_OFFSET_OUT_UPPER_UPPER                                           24:0
#define NVC8B5_OFFSET_OUT_LOWER                                                 (0x0000040C)
#define NVC8B5_OFFSET_OUT_LOWER_VALUE                                           31:0
#define NVC8B5_PITCH_IN                                                         (0x00000410)
#define NVC8B5_PITCH_IN_VALUE                                                   31:0
#define NVC8B5_PITCH_OUT                                                        (0x00000414)
#define NVC8B5_PITCH_OUT_VALUE                                                  31:0
#define NVC8B5_LINE_LENGTH_IN                                                   (0x00000418)
#define NVC8B5_LINE_LENGTH_IN_VALUE                                             31:0
#define NVC8B5_LINE_COUNT                                                       (0x0000041C)
#define NVC8B5_LINE_COUNT_VALUE                                                 31:0
// copy
#define SUBC_COPY(m) 4, (m)
#define NVE4_COPY(n) SUBC_COPY(NVE4_COPY_##n)

static inline uint32_t
NVC0_FIFO_PKHDR_SQ(int subc, int mthd, unsigned size)
{
   return 0x20000000 | (size << 16) | (subc << 13) | (mthd >> 2);
}

static inline void
PUSH_DATA(uint32_t *pb, uint32_t data)
{
   *pb = data;
}

static inline void
PUSH_DATAh(uint32_t *pb, uint64_t data)
{
   *pb = (uint32_t)(data >> 32);
}

static inline void
BEGIN_NVC0(uint32_t *pb, int subc, int mthd, unsigned size)
{
   PUSH_DATA (pb, NVC0_FIFO_PKHDR_SQ(subc, mthd, size));
}

#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI                                                             0x1698
#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI_INSTRUCTION                                                    0:0
#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI_INSTRUCTION_FALSE                                       0x00000000
#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI_INSTRUCTION_TRUE                                        0x00000001
#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI_GLOBAL_DATA                                                    4:4
#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI_GLOBAL_DATA_FALSE                                       0x00000000
#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI_GLOBAL_DATA_TRUE                                        0x00000001
#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI_CONSTANT                                                     12:12
#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI_CONSTANT_FALSE                                          0x00000000
#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI_CONSTANT_TRUE                                           0x00000001



#define NVC5C0_SET_SHADER_SHARED_MEMORY_WINDOW_A                                                           0x02a0
#define NVC5C0_SET_SHADER_SHARED_MEMORY_WINDOW_A_BASE_ADDRESS_UPPER                                          16:0

#define NVC5C0_SET_SHADER_SHARED_MEMORY_WINDOW_B                                                           0x02a4
#define NVC5C0_SET_SHADER_SHARED_MEMORY_WINDOW_B_BASE_ADDRESS                                                31:0




#define NVC5C0_SET_SHADER_LOCAL_MEMORY_NON_THROTTLED_A                                                     0x02e4
#define NVC5C0_SET_SHADER_LOCAL_MEMORY_NON_THROTTLED_A_SIZE_UPPER                                             7:0

#define NVC5C0_SET_SHADER_LOCAL_MEMORY_NON_THROTTLED_B                                                     0x02e8
#define NVC5C0_SET_SHADER_LOCAL_MEMORY_NON_THROTTLED_B_SIZE_LOWER                                            31:0

#define NVC5C0_SET_SHADER_LOCAL_MEMORY_NON_THROTTLED_C                                                     0x02ec
#define NVC5C0_SET_SHADER_LOCAL_MEMORY_NON_THROTTLED_C_MAX_SM_COUNT                                           8:0

#define NVC5C0_SET_SHADER_LOCAL_MEMORY_A                                                                   0x0790
#define NVC5C0_SET_SHADER_LOCAL_MEMORY_A_ADDRESS_UPPER                                                       16:0

#define NVC5C0_SET_SHADER_LOCAL_MEMORY_B                                                                   0x0794
#define NVC5C0_SET_SHADER_LOCAL_MEMORY_B_ADDRESS_LOWER                                                       31:0

#define NVC5C0_SET_SHADER_LOCAL_MEMORY_WINDOW_A                                                            0x07b0
#define NVC5C0_SET_SHADER_LOCAL_MEMORY_WINDOW_A_BASE_ADDRESS_UPPER                                           16:0

#define NVC5C0_SET_SHADER_LOCAL_MEMORY_WINDOW_B                                                            0x07b4
#define NVC5C0_SET_SHADER_LOCAL_MEMORY_WINDOW_B_BASE_ADDRESS                                                 31:0



#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI                                                             0x1698
#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI_INSTRUCTION                                                    0:0
#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI_INSTRUCTION_FALSE                                       0x00000000
#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI_INSTRUCTION_TRUE                                        0x00000001
#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI_GLOBAL_DATA                                                    4:4
#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI_GLOBAL_DATA_FALSE                                       0x00000000
#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI_GLOBAL_DATA_TRUE                                        0x00000001
#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI_CONSTANT                                                     12:12
#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI_CONSTANT_FALSE                                          0x00000000
#define NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI_CONSTANT_TRUE                                           0x00000001

int launch_kernel(uint32_t *pb, uint64_t desc_gpuaddr)
{
   // BEGIN_NVC0(pb++, 1, 0, 1);
   // PUSH_DATA (pb++, 0x0000c5c0);

   // // SET_SHADER_SHARED_MEMORY_WINDOW_A
   // BEGIN_NVC0(pb++, 1, 0x2a0, 2);
   // PUSH_DATAh(pb++, 0xfeULL << 24);
   // PUSH_DATA (pb++, 0xfeULL << 24);

   // // SET_SHADER_LOCAL_MEMORY_A -> scratch
   
   // // SET_SHADER_LOCAL_MEMORY_WINDOW_A
   // BEGIN_NVC0(pb++, 1, 0x7b0, 2);
   // PUSH_DATAh(pb++, 0xffULL << 24);
   // PUSH_DATA (pb++, 0xffULL << 24);
   
   // BEGIN_NVC0(pb++, 1, 0x310, 1);
   // PUSH_DATA (pb++, 0x400);

   // BEGIN_NVC0(pb++, 1, 0x1698, 1); // NVC5C0_INVALIDATE_SHADER_CACHES_NO_WFI
   // PUSH_DATA (pb++, ((1<<12) | (1<<4) | (1<<0)));

   BEGIN_NVC0(pb++, 1, 0x2b4, 1); // NVC5C0_SEND_PCAS_A
   PUSH_DATA (pb++, desc_gpuaddr >> 8);

   BEGIN_NVC0(pb++, 1, 0x2bc, 1); // NVC5C0_SEND_SIGNALING_PCAS_B
   PUSH_DATA (pb++, 0x3);

   BEGIN_NVC0(pb++, 1, 0x110, 1); // NVC5C0_WAIT_FOR_IDLE
   PUSH_DATA (pb++, 0);
}


// local -> Scratch
// shared -> LDS

int setup_compute(uint32_t *pb) {

      BEGIN_NVC0(pb++, SUBC_CP(0x2a0), 2);
      PUSH_DATAh(pb++, 0xfeULL << 24);
      PUSH_DATA (pb++, 0xfeULL << 24);
      BEGIN_NVC0(pb++, SUBC_CP(0x7b0), 2);
      PUSH_DATAh(pb++, 0xffULL << 24);
      PUSH_DATA (pb++, 0xffULL << 24);
}

struct nv_qmd {
   uint32_t reserved00;
   uint32_t reserved01;
   uint32_t reserved02;
   uint32_t reserved03;
   uint32_t reserved04;
   uint32_t reserved05;
   uint32_t reserved06;
   uint32_t reserved07;
   // 8
   uint32_t PROGRAM_OFFSET;
   
   uint32_t reserved9;

   uint32_t reserved10;
   // 11
   uint32_t reserved11;
   //12
   uint32_t CTA_RASTER_WIDTH;
   // 13
   uint16_t CTA_RASTER_HEIGHT;
   uint16_t reserved13;
   // 14
   uint16_t CTA_RASTER_DEPTH;
   uint16_t reserved14;
   
   uint32_t reserved15;
   uint32_t reserved16;
   uint32_t reserved17;
    
   // 18
   uint8_t version;
   uint8_t reserved2;
   uint16_t CTA_THREAD_DIMENSION0;
    
   // 19
   uint16_t CTA_THREAD_DIMENSION1;
   uint16_t CTA_THREAD_DIMENSION2;
    
   // 20->640
   uint8_t CONSTANT_BUFFER_VALID;
   // 648
   uint16_t REGISTER_COUNT_V : 8; // 9
   uint16_t TARGET_SM_CONFIG_SHARED_MEM_SIZE : 8; // 7
   uint8_t reserved5;

   // 672
   uint32_t SM_DISABLE_MASK_LOWER;
   uint32_t SM_DISABLE_MASK_UPPER;
   uint32_t reserved23;
   uint32_t reserved24;
   uint32_t reserved25;
   uint32_t reserved26;
   uint32_t reserved27;
   uint32_t reserved28;
   uint32_t reserved29;

   uint32_t reserved30;
   uint32_t reserved31;
   // 32
   uint32_t CONSTANT_BUFFER_ADDR_LOWER;
   uint32_t reserved33;
   
   uint32_t reserved34;
   uint32_t reserved35;
   uint32_t reserved36;
   uint32_t reserved37;
   uint32_t reserved38;
   uint32_t reserved39;

   uint32_t reserved40;
   uint32_t reserved41;
   uint32_t reserved42;
   uint32_t reserved43;
   uint32_t reserved44;
   uint32_t reserved45;
   uint32_t reserved46;
   uint32_t reserved47;

   // 48 -> 1536
   uint32_t PROGRAM_ADDRESS_LOWER;
   // 49
   uint32_t PROGRAM_ADDRESS_UPPER;
   
   uint32_t reserved50;
   uint32_t reserved51;
   uint32_t reserved52;
   uint32_t reserved53;
   uint32_t reserved54;
   uint32_t reserved55;
   uint32_t reserved56;
   uint32_t reserved57;
   uint32_t reserved58;
   uint32_t reserved59;

   uint32_t reserved60;
   uint32_t reserved61;
   uint32_t reserved62;
   uint32_t reserved63;
};


	// test_addr = 0x12345678;
	
	// // NVC46F_SEMAPHOREA
	// pb[pb_wptr++] = 0x20050004;
	// pb[pb_wptr++] = test_addr>>32;
	// pb[pb_wptr++] = test_addr;
	// pb[pb_wptr++] = 0xdeadbeef;
	// pb[pb_wptr++] = 0x00000002;
	// pb[pb_wptr++] = 0x00000000;

	// gpfifo[gp_wptr++] = (uint64_t)pb_addr;
	// gpfifo[gp_wptr++] = ((pb_wptr) << 10) | ((uint64_t)pb_addr >> 32);

	// pb_addr += pb_wptr*4;

	// // src_addr = 0xdeadbeef;
	// // subc 4 for copy (0x20000000 | (4 << 16) | (4 << 13) | (0x400 >> 2))
	// // NVC5B5_OFFSET_IN_UPPER
	// pb[pb_wptr++] = 0x20048100; // header for addr
	// pb[pb_wptr++] = src_addr>>32;
	// pb[pb_wptr++] = src_addr;
	// pb[pb_wptr++] = dst_addr>>32;
	// pb[pb_wptr++] = dst_addr;
	// pb[pb_wptr++] = 0x20018106; // header for size
	// pb[pb_wptr++] = 0x00000008; // size
	// pb[pb_wptr++] = 0x200180c0; // header for exec
	// pb[pb_wptr++] = 0x00000186;

	// gpfifo[gp_wptr++] = (uint64_t)pb_addr;
	// gpfifo[gp_wptr++] = (9 << 10) | ((uint64_t)pb_addr >> 32);

