#include "kfd.h"

int	drm_fd;
int	kfd_fd;

uint32_t gpu_id;
uint64_t doorbell_mmap_offset;

uint32_t codeobj_size = 0x10000;
uint64_t codeobj_addr;

uint32_t kerarg_size = 0x10000;
uint64_t kerarg_addr;

uint32_t scratch_size = 0x10000;
uint64_t scratch_addr;

uint32_t doorbell_size = 0x2000;
uint64_t *doorbell_addr;

uint32_t signal_pool_size = 0x10000;
uint64_t signal_pool_addr;

uint32_t signal_size = sizeof(amd_signal_t);

uint64_t signal_pool[128];

uint64_t *ring_base_address;
uint32_t ring_size = 0x4000;
uint64_t wptr_va;


int alloc_memory(void **addr, uint32_t size, uint32_t gpu_id, uint32_t flag, uint64_t mmap_offset)
{
	uint32_t prot = 0;
	void *h_x = NULL;
	int ret;

	if (flag & KFD_IOC_ALLOC_MEM_FLAGS_USERPTR)
		prot = PROT_READ | PROT_WRITE | PROT_EXEC;
	else
		prot = PROT_NONE;

	h_x = mmap(NULL, size, prot, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (h_x == MAP_FAILED) {
		perror("mmap failed");
		return -1;
   	}

	*addr = h_x;
	
	struct kfd_ioctl_alloc_memory_of_gpu_args alloc_args = {0};
	
	alloc_args.va_addr = h_x;
	alloc_args.size = size;
	alloc_args.mmap_offset = (flag & KFD_IOC_ALLOC_MEM_FLAGS_USERPTR) ? h_x : 0;
   	alloc_args.gpu_id = gpu_id;
	alloc_args.flags = flag;
	
	ret = ioctl(kfd_fd, AMDKFD_IOC_ALLOC_MEMORY_OF_GPU, &alloc_args);
	if (ret < 0) {
		fprintf(stderr, "AMDKFD_IOC_ALLOC_MEMORY_OF_GPU fail. ret = %d\n", ret);
		return -1;
	}

	uint32_t device_ids_array_ptr[1] = {gpu_id};

	struct kfd_ioctl_map_memory_to_gpu_args map_args = {0};
	map_args.handle = alloc_args.handle;
	map_args.device_ids_array_ptr = device_ids_array_ptr;
	map_args.n_devices = 1;
	map_args.n_success = 0;

	ret = ioctl(kfd_fd, AMDKFD_IOC_MAP_MEMORY_TO_GPU, &map_args);
	if (ret < 0) {
		fprintf(stderr, "AMDKFD_IOC_ALLOC_MEMORY_OF_GPU fail\n");
		return -1;
	}

	if (flag & (KFD_IOC_ALLOC_MEM_FLAGS_VRAM | KFD_IOC_ALLOC_MEM_FLAGS_GTT)) {
		h_x = mmap(h_x, size, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_FIXED | MAP_SHARED,
			  drm_fd, alloc_args.mmap_offset);
		if (h_x == MAP_FAILED) {
			perror("mmap failed");
			return -1;
   		}
	} else if (flag & (KFD_IOC_ALLOC_MEM_FLAGS_DOORBELL | KFD_IOC_ALLOC_MEM_FLAGS_MMIO_REMAP)) {
		h_x = mmap(h_x, size, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_FIXED | MAP_SHARED,
			  kfd_fd, mmap_offset);
		if (h_x == MAP_FAILED) {
			perror("mmap failed");
			return -1;
   		}
	}

	return 0;
}

int free_memory(uint64_t handle, uint32_t gpu_id)
{
	struct kfd_ioctl_unmap_memory_from_gpu_args unmap_args = { 0 };
	uint32_t device_ids_array_ptr[1] = {gpu_id};
	int ret;

	unmap_args.handle = handle;
	unmap_args.device_ids_array_ptr = device_ids_array_ptr;
	unmap_args.n_devices = 1;

	ret = ioctl(kfd_fd, AMDKFD_IOC_UNMAP_MEMORY_FROM_GPU, &unmap_args);
	if (ret < 0) {
		fprintf(stderr, "AMDKFD_IOC_UNMAP_MEMORY_FROM_GPU fail\n");
		return -1;
	}
	
	struct kfd_ioctl_free_memory_of_gpu_args free_args = { 0 };
	
	free_args.handle = handle;

	ret = ioctl(kfd_fd, AMDKFD_IOC_FREE_MEMORY_OF_GPU, &free_args);
	if (ret < 0) {
		fprintf(stderr, "AMDKFD_IOC_FREE_MEMORY_OF_GPU fail\n");
		return -1;
	}

	// handles[--num_handles] = 0;

	return 0;
}

// /opt/rocm/bin/hipcc -S --cuda-device-only --offload-arch=gfx1150 vector_add.cpp -o vector_add.s -w

// /opt/rocm/llvm/bin/clang++ -x assembler -target amdgcn-amd-amdhsa --offload-arch=gfx1150 -c vector_add.s -o vector_add.hsaco

// /opt/rocm/llvm/bin/llvm-objdump -d --arch-name=amdgcn vector_add.hsaco

static uint32_t vector_add[] = {
	0x00000000,
	0x00000000,
	0x00000120, // kernarg_size
	0x00000000,
	0x00000400, // kernel_code_entry_byte_offset
	0x00000000,
	0x00000000,
	0x00000000,
	0x00000000,
	0x00000000,
	0x00000000,
	// 
	0x00000010, // compute_pgm_rsrc3
	// FWD_PROGRESS | MEM_ORDERED | WGP_MODE
	0xe0af0000, // compute_pgm_rsrc1
	// user sgpr count -> bit 1-5
	// amdhsa_system_sgpr_workgroup_id_x -> bit 7
	0x00000084, // compute_pgm_rsrc2
	// amdhsa_user_sgpr_kernarg_segment_ptr
	// amdhsa_wavefront_size32
	0x00000408, // kernel_code_properties
	0x00000000,

	// [0x100] = 0xdeadbeef,
	[0x100] = 0xBF850001,
	[0x101] = 0xF40000C0,
	[0x102] = 0xF800002C,
	[0x103] = 0xF4000100,
	[0x104] = 0xF8000018,
	[0x105] = 0xBF89FC07,
	[0x106] = 0x8B03FF03,
	[0x107] = 0x0000FFFF,
	[0x108] = 0xBF870009,
	[0x109] = 0xD6FE7C00,
	[0x10a] = 0x04000602,
	[0x10b] = 0xBE82007E,
	[0x10c] = 0xD4CC007E,
	[0x10d] = 0x00020004,
	[0x10e] = 0xBFA5001F,
	[0x10f] = 0xF4080100,
	[0x110] = 0xF8000000,
	[0x111] = 0x3402009F,
	[0x112] = 0xF4040000,
	[0x113] = 0xF8000010,
	[0x114] = 0xBF8700A1,
	[0x115] = 0xD73C0000,
	[0x116] = 0x00020082,
	[0x117] = 0xBF89FC07,
	[0x118] = 0xD7006A02,
	[0x119] = 0x00020004,
	[0x11a] = 0xBF8700A1,
	[0x11b] = 0xD5207C03,
	[0x11c] = 0x01AA0205,
	[0x11d] = 0xD7006A04,
	[0x11e] = 0x00020006,
	[0x11f] = 0xD5207C05,
	[0x120] = 0x01AA0207,
	[0x121] = 0xDC520000,
	[0x122] = 0x027C0002,
	[0x123] = 0xDC520000,
	[0x124] = 0x037C0004,
	[0x125] = 0xD7006A00,
	[0x126] = 0x00020000,
	[0x127] = 0xBF870001,
	[0x128] = 0xD5207C01,
	[0x129] = 0x01AA0201,
	[0x12a] = 0xBF8903F7,
	[0x12b] = 0x4A040503,
	[0x12c] = 0xDC6A0000,
	[0x12d] = 0x007C0200,
	[0x12e] = 0xBFB00000,
};
 	
void submit_aql()
{
	hsa_barrier_and_packet_t *barrier_and = (hsa_barrier_and_packet_t *)ring_base_address;
	memset(barrier_and, 0, sizeof(*barrier_and));

	amd_signal_t *amd_signal = signal_pool[2];
	memset(amd_signal, 0, sizeof(*amd_signal));
	
	amd_signal->kind = AMD_SIGNAL_KIND_USER;
	amd_signal->value = 1;
	amd_signal->event_mailbox_ptr = scratch_addr;
	amd_signal->event_id = 0xdeadbeef;

	barrier_and->completion_signal.handle = signal_pool[2];

	barrier_and->header = (HSA_PACKET_TYPE_BARRIER_AND << HSA_PACKET_HEADER_TYPE) |
      (HSA_FENCE_SCOPE_SYSTEM << HSA_PACKET_HEADER_SCACQUIRE_FENCE_SCOPE) |
      (HSA_FENCE_SCOPE_SYSTEM << HSA_PACKET_HEADER_SCRELEASE_FENCE_SCOPE);

	barrier_and++;

	hsa_barrier_or_packet_t *barrier_or = (hsa_barrier_or_packet_t *)barrier_and;
	memset(barrier_or, 0, sizeof(*barrier_or));

	amd_signal = signal_pool[3];
	memset(amd_signal, 0, sizeof(*amd_signal));
	
	amd_signal->kind = AMD_SIGNAL_KIND_USER;
	amd_signal->value = 0x12345678;
	amd_signal->event_mailbox_ptr = scratch_addr;
	amd_signal->event_id = 0xdeadbeef;

	barrier_or->dep_signal[0].handle = signal_pool[2];

	barrier_or->completion_signal.handle = signal_pool[3];

	barrier_or->header = (HSA_PACKET_TYPE_BARRIER_OR << HSA_PACKET_HEADER_TYPE) |
      (HSA_FENCE_SCOPE_SYSTEM << HSA_PACKET_HEADER_SCACQUIRE_FENCE_SCOPE) |
      (HSA_FENCE_SCOPE_SYSTEM << HSA_PACKET_HEADER_SCRELEASE_FENCE_SCOPE);
	
	barrier_or++;

	hsa_kernel_dispatch_packet_t *dispatch = (hsa_kernel_dispatch_packet_t *)barrier_or;
	memset(dispatch, 0, sizeof(*dispatch));

	amd_signal = signal_pool[4];
	memset(amd_signal, 0, sizeof(*amd_signal));
	
	amd_signal->kind = AMD_SIGNAL_KIND_USER;
	amd_signal->value = 0xdeadbeef;
	amd_signal->event_mailbox_ptr = scratch_addr;
	amd_signal->event_id = 0xdeadbeef;

	memcpy(codeobj_addr, vector_add, sizeof(vector_add));

	kernel_descriptor_t *header = codeobj_addr;

	printf("kernel_descriptor_t size = %d\n", sizeof(kernel_descriptor_t));

	// enable scratch
	header->compute_pgm_rsrc2 |= 0x1;
	dispatch->private_segment_size = 0x1000;

	printf("header->kernel_code_entry_byte_offset = %08x\n", header->kernel_code_entry_byte_offset);
	printf("header->code_properties = %08x\n", header->kernel_code_properties);

	printf("header->compute_pgm_rsrc3 = %08x\n", header->compute_pgm_rsrc3);
	printf("header->compute_pgm_rsrc1 = %08x\n", header->compute_pgm_rsrc1);
	printf("header->compute_pgm_rsrc2 = %08x\n", header->compute_pgm_rsrc2);
	
 	// Populate Aql packet with default values
  	dispatch->grid_size_x = 1024;
	dispatch->grid_size_y = 1;
  	dispatch->grid_size_z = 1;
	
  	dispatch->workgroup_size_x = 256;
  	dispatch->workgroup_size_y = 1;
  	dispatch->workgroup_size_z = 1;

  	// Bind the kernel code descriptor and arguments
  	dispatch->kernel_object = codeobj_addr;
  	dispatch->kernarg_address = kerarg_addr;

	// dispatch->kernarg_address = 0x100000000000;

	printf("codeobj_addr = %016lx\n", codeobj_addr+0x400);
	printf("kerarg_addr = %016lx\n", kerarg_addr);
	printf("scratch_addr = %016lx\n", scratch_addr);
		
	// dispatch->group_segment_size = 0x100000;

	uint64_t a = kerarg_addr + 4096;
	uint64_t b = a + 4096;
	uint64_t c = b + 4096;

	for (int i = 0; i < 1024; i++) {
		((uint32_t *)a)[i] = i;
		((uint32_t *)b)[i] = i;
		((uint32_t *)c)[i] = 0;
	}

	*(uint64_t *)(kerarg_addr) = a;
	*(uint64_t *)(kerarg_addr + 8) = b;
	*(uint64_t *)(kerarg_addr + 16) = c;

	*(uint32_t *)(kerarg_addr + 24) = 1024;

	uint16_t *hidden_group_size_x = (kerarg_addr + 44);
	*((uint16_t *)hidden_group_size_x) = 256; // hidden_group_size_x
	*((uint16_t *)hidden_group_size_x + 1) = 1;
	*((uint16_t *)hidden_group_size_x + 2) = 1;

	// uint16_t *hidden_grid_dims = (kerarg_addr + 96);
	// *((uint16_t *)hidden_grid_dims) = 1;

	dispatch->completion_signal.handle = signal_pool[4];

	uint32_t aql_header = (HSA_PACKET_TYPE_KERNEL_DISPATCH << HSA_PACKET_HEADER_TYPE) |
		(HSA_FENCE_SCOPE_SYSTEM << HSA_PACKET_HEADER_SCACQUIRE_FENCE_SCOPE) |
		(HSA_FENCE_SCOPE_SYSTEM << HSA_PACKET_HEADER_SCRELEASE_FENCE_SCOPE);
	
	dispatch->setup = 1;
	dispatch->header = aql_header;

	// usleep(1000);

	__sync_synchronize();

	*(uint64_t *)wptr_va = 0x3; // write index * 0x10 -> wptr

	__sync_synchronize();

	*doorbell_addr = 0x2;

}

int create_queue(uint32_t queue_type)
{
	uint64_t *ring_meta_data_address;
	uint32_t ring_meta_data_size = 0x1000;

	uint64_t *eop_buffer_address;
	uint32_t eop_buffer_size = 0x1000;

	uint64_t *ctx_save_restore_address;
	uint32_t ctx_save_restore_size = 0x556000;
	int ret;

	// system memory, cpu cache, gpu uncache
	ret = alloc_memory(&ring_base_address, ring_size, gpu_id,
					   KFD_IOC_ALLOC_MEM_FLAGS_USERPTR |
					   KFD_IOC_ALLOC_MEM_FLAGS_UNCACHED |
					   KFD_IOC_ALLOC_MEM_FLAGS_WRITABLE |
					   KFD_IOC_ALLOC_MEM_FLAGS_EXECUTABLE, 0);
	if (ret)
		return ret;

	printf("ring_base_address = %016lx\n", ring_base_address);

	// system memory, cpu cache, gpu uncache
	ret = alloc_memory(&ring_meta_data_address, ring_meta_data_size, gpu_id,
					   KFD_IOC_ALLOC_MEM_FLAGS_GTT |
					   KFD_IOC_ALLOC_MEM_FLAGS_UNCACHED |
					   KFD_IOC_ALLOC_MEM_FLAGS_WRITABLE |
					   KFD_IOC_ALLOC_MEM_FLAGS_EXECUTABLE, 0);
	if (ret)
		return ret;

	printf("ring_meta_data_address = %016lx\n", ring_meta_data_address);

	// device memory, cpu write combine, gpu cache
	ret = alloc_memory(&eop_buffer_address, eop_buffer_size, gpu_id,
					   KFD_IOC_ALLOC_MEM_FLAGS_VRAM |
					   KFD_IOC_ALLOC_MEM_FLAGS_WRITABLE |
					   KFD_IOC_ALLOC_MEM_FLAGS_EXECUTABLE, 0);
	if (ret)
		return ret;
	
	printf("eop_buffer_address = %016lx\n", eop_buffer_address);

	// dequeue can trigger save restore machine page fault
	// system memory, cpu cache, gpu cache
	ret = alloc_memory(&ctx_save_restore_address, ctx_save_restore_size, gpu_id,
					   KFD_IOC_ALLOC_MEM_FLAGS_USERPTR |
					   KFD_IOC_ALLOC_MEM_FLAGS_WRITABLE |
					   KFD_IOC_ALLOC_MEM_FLAGS_EXECUTABLE, 0);
	if (ret)
		return ret;

	printf("ctx_save_restore_address = %016lx\n", ctx_save_restore_address);

	struct kfd_ioctl_create_queue_args queue_args = {0};

	amd_queue_v2_t *amd_queue = (uint64_t)ring_meta_data_address;

	// memset(ring_meta_data_address, 0, ring_meta_data_size);

	queue_args.ring_base_address = ring_base_address;

	if (queue_type == KFD_IOC_QUEUE_TYPE_COMPUTE_AQL) {
		amd_queue->hsa_queue.base_address = ring_base_address;
		amd_queue->hsa_queue.size = ring_size/64;
		amd_queue->hsa_queue.type = 0;
		amd_queue->hsa_queue.features = HSA_QUEUE_FEATURE_KERNEL_DISPATCH;

		amd_queue->read_dispatch_id_field_base_byte_offset = offsetof(amd_queue_v2_t, read_dispatch_id);

		amd_signal_t *signal_addr = signal_pool[0];
		memset(signal_addr, 0, sizeof(*signal_addr));
		signal_addr->kind = AMD_SIGNAL_KIND_DOORBELL;

		amd_queue->hsa_queue.doorbell_signal.handle = signal_pool[0];

		signal_addr = signal_pool[1];
		memset(signal_addr, 0, sizeof(*signal_addr));
		signal_addr->kind = AMD_SIGNAL_KIND_USER;

		signal_addr->event_mailbox_ptr = scratch_addr;
		signal_addr->event_id = 0xdeadbeef;
		
		amd_queue->queue_inactive_signal.handle = signal_pool[1];


		// gfx11 still uses scratch_resource_descriptor to pass scratch address
		amd_queue->scratch_resource_descriptor[0] = scratch_addr & 0xffffffff;
		amd_queue->scratch_resource_descriptor[1] = (scratch_addr>>32) & 0xffff;
		
		// this is necessary for gfx11
		amd_queue->compute_tmpring_size = 0x200200;
		amd_queue->scratch_wave64_lane_byte_size = 0x1000;

		// amd_queue->scratch_backing_memory_location;
 		// amd_queue->scratch_backing_memory_byte_size;

		// printf("scratch_addr = %016lx\n", scratch_addr & 0xffffffff);
		// printf("scratch_addr = %016lx\n", scratch_addr>>32);

		// amd_queue->alt_scratch_wave64_lane_byte_size = 0x1000;

		// amd_queue->scratch_max_use_index = UINT64_MAX;
		// amd_queue->alt_scratch_max_use_index = UINT64_MAX;

		// amd_queue->alt_scratch_dispatch_limit_x = 1024;
		// amd_queue->alt_scratch_dispatch_limit_y = 1024;
		// amd_queue->alt_scratch_dispatch_limit_z = 1024;

		// AMD_QUEUE_PROPERTIES_IS_PTR64
		amd_queue->queue_properties = (1<<1);
		amd_queue->max_cu_id = 16;
		amd_queue->max_wave_id = 16 *32;
		  
		amd_queue->scratch_max_use_index = UINT64_MAX;
  		amd_queue->alt_scratch_max_use_index = UINT64_MAX;

		amd_queue->private_segment_aperture_base_hi = 0xdeadbeef; 
		amd_queue->group_segment_aperture_base_hi = 0xdeadbeef;

		// amd_extended_queue_t/amd_queue_v2_t
		// amd_queue->caps = (0<<1) | (0<<0);

		queue_args.write_pointer_address = &amd_queue->write_dispatch_id;
		queue_args.read_pointer_address =  &amd_queue->read_dispatch_id;

		// *(uint64_t *)queue_args.write_pointer_address = 0;
		// *(uint64_t *)queue_args.read_pointer_address = 0;
		
		wptr_va = (uint64_t)queue_args.write_pointer_address;

	} else {
		wptr_va = (uint64_t)ring_meta_data_address;
		queue_args.write_pointer_address = ring_meta_data_address;
		queue_args.read_pointer_address =  ring_meta_data_address+1;
	}

	queue_args.ring_size = ring_size;
	queue_args.gpu_id = gpu_id;
	queue_args.queue_type = queue_type;
	queue_args.queue_percentage = 100; // #define KFD_MAX_QUEUE_PERCENTAGE	100
	queue_args.queue_priority = 15; // #define KFD_MAX_QUEUE_PRIORITY		15

	queue_args.eop_buffer_address = eop_buffer_address;
	queue_args.eop_buffer_size = eop_buffer_size;
	queue_args.ctx_save_restore_address = ctx_save_restore_address;
	queue_args.ctx_save_restore_size = 0x552000;
	queue_args.ctl_stack_size = 0x2000;

	ret = ioctl(kfd_fd, AMDKFD_IOC_CREATE_QUEUE, &queue_args);
	if (ret < 0) {
		fprintf(stderr, "AMDKFD_IOC_CREATE_QUEUE fail, ret = %d\n", ret);
		return -1;
	}

	amd_queue->hsa_queue.id = queue_args.queue_id;

	doorbell_mmap_offset = queue_args.doorbell_offset;

	// printf("queue_id = %08x\n", queue_args.queue_id);
	// printf("queue_args.read_pointer_address = %016lx\n", *(uint32_t *)queue_args.read_pointer_address);
	
}

int destroy_queue()
{

	struct kfd_ioctl_destroy_queue_args destroy_args = {0};
	int ret;

	ret = ioctl(kfd_fd, AMDKFD_IOC_DESTROY_QUEUE, &destroy_args);
	if (ret < 0) {
		fprintf(stderr, "AMDKFD_IOC_DESTROY_QUEUE fail, ret = %d\n", ret);
		return -1;
	}

	return 0;
}

uint32_t get_gpu_id()
{
	uint32_t gpu_id = 0;
	char id_string[16];

	int fd = open("/sys/class/kfd/kfd/topology/nodes/1/gpu_id", O_RDONLY);
	if (fd < 0)
		return -1;

	int ret = read(fd, id_string, 16);
	if (ret < 0)
		return -1;

	gpu_id = strtoul(id_string, NULL, 10);

	printf("gpu_id = %d\n", gpu_id);

	return gpu_id;
}

int main()
{
	int ret;
	
	drm_fd = open("/dev/dri/renderD128", O_RDWR | O_CLOEXEC);
	if (drm_fd < 0) {
		fprintf(stderr, "cannot open drm_fd\n");
		return -1;
	}
	
	// printf("drm_fd = %d\n", drm_fd);

	kfd_fd = open("/dev/kfd", O_RDWR | O_CLOEXEC);
	if (kfd_fd < 0) {
		fprintf(stderr, "cannot open kfd_fd\n");
		return -1;
	}

	gpu_id = get_gpu_id();

	// printf("kfd_fd = %d\n", kfd_fd);

	// struct kfd_ioctl_get_version_args v_arg;

	// ret = ioctl(kfd_fd, AMDKFD_IOC_GET_VERSION, &v_arg);
	// if (ret < 0) {
	// 	fprintf(stderr, "NV_ESC_QUERY_DEVICE_INTR fail\n");
	// 	return -1;
	// }

	// printf("major_version = %08x\n", v_arg.major_version);
	// printf("minor_version = %08x\n", v_arg.minor_version);

    struct kfd_ioctl_get_process_apertures_new_args new_arg = {0};
	new_arg.kfd_process_device_apertures_ptr = malloc(4096);
	new_arg.num_of_nodes = 1;

	ret = ioctl(kfd_fd, AMDKFD_IOC_GET_PROCESS_APERTURES_NEW, &new_arg);
	if (ret < 0) {
		fprintf(stderr, "AMDKFD_IOC_GET_PROCESS_APERTURES_NEW fail\n");
		return -1;
	}

	struct kfd_process_device_apertures *device_aper = 
		(struct kfd_process_device_apertures *)new_arg.kfd_process_device_apertures_ptr;	

	// printf("num_of_nodes = %08x\n", new_arg.num_of_nodes);

	// printf("pad = %08x\n", new_arg.pad);

	printf("lds_base = %016lx\n", device_aper->lds_base);
	printf("lds_limit = %016lx\n", device_aper->lds_limit);
	printf("scratch_base = %016lx\n", device_aper->scratch_base);
	printf("scratch_limit = %016lx\n", device_aper->scratch_limit);
	printf("gpuvm_base = %016lx\n", device_aper->gpuvm_base);
	printf("gpuvm_limit = %016lx\n", device_aper->gpuvm_limit);


	struct kfd_ioctl_acquire_vm_args vm_args = {0};

	vm_args.gpu_id = gpu_id;
	vm_args.drm_fd = drm_fd;

	ret = ioctl(kfd_fd, AMDKFD_IOC_ACQUIRE_VM, &vm_args);
	if (ret < 0) {
		fprintf(stderr, "AMDKFD_IOC_ACQUIRE_VM fail\n");
		return -1;
	}

	// system memory, cpu cache, gpu uncache
	// 
	alloc_memory(&signal_pool_addr, signal_pool_size, gpu_id,
				 KFD_IOC_ALLOC_MEM_FLAGS_USERPTR |
				 KFD_IOC_ALLOC_MEM_FLAGS_UNCACHED |
				 KFD_IOC_ALLOC_MEM_FLAGS_WRITABLE |
				 KFD_IOC_ALLOC_MEM_FLAGS_EXECUTABLE, 0);

	signal_pool[0] = signal_pool_addr;
	signal_pool[1] = signal_pool[0] + signal_size;
	signal_pool[2] = signal_pool[1] + signal_size;
	signal_pool[3] = signal_pool[2] + signal_size;
	signal_pool[4] = signal_pool[3] + signal_size;


	create_queue(KFD_IOC_QUEUE_TYPE_COMPUTE_AQL);


	// device memory, cpu write combine, gpu cache
	alloc_memory(&codeobj_addr, codeobj_size, gpu_id,
				 KFD_IOC_ALLOC_MEM_FLAGS_VRAM |
				 KFD_IOC_ALLOC_MEM_FLAGS_WRITABLE |
				 KFD_IOC_ALLOC_MEM_FLAGS_EXECUTABLE, 0);

	// system memory, cpu cache, gpu uncache
	// device memory, cpu cache/write combine, gpu cache
	alloc_memory(&kerarg_addr, kerarg_size, gpu_id,
				 KFD_IOC_ALLOC_MEM_FLAGS_USERPTR |
				 KFD_IOC_ALLOC_MEM_FLAGS_UNCACHED |
				 KFD_IOC_ALLOC_MEM_FLAGS_WRITABLE |
				 KFD_IOC_ALLOC_MEM_FLAGS_EXECUTABLE, 0);
	
	alloc_memory(&scratch_addr, scratch_size, gpu_id,
				 KFD_IOC_ALLOC_MEM_FLAGS_VRAM |
				 KFD_IOC_ALLOC_MEM_FLAGS_WRITABLE |
				 KFD_IOC_ALLOC_MEM_FLAGS_EXECUTABLE, 0);

	alloc_memory(&doorbell_addr, doorbell_size, gpu_id,
				 KFD_IOC_ALLOC_MEM_FLAGS_DOORBELL |
				 KFD_IOC_ALLOC_MEM_FLAGS_UNCACHED |
				 KFD_IOC_ALLOC_MEM_FLAGS_WRITABLE |
				 KFD_IOC_ALLOC_MEM_FLAGS_EXECUTABLE, doorbell_mmap_offset);
	
	submit_aql();

	destroy_queue();

	amd_signal_t *amd_signal = NULL;

	amd_signal = signal_pool[2];
	printf("signal_addr = %016lx\n", amd_signal->value);

	amd_signal = signal_pool[3];
	printf("signal_addr = %016lx\n", amd_signal->value);

	amd_signal = signal_pool[4];
	printf("signal_addr = %016lx\n", amd_signal->value);

	while (amd_signal->value != 0xdeadbeee)
	{
		/* code */
	}
	
	uint64_t a = kerarg_addr + 4096;
	uint64_t b = a + 4096;
	uint64_t c = b + 4096;

	for (int i = 0; i < 1024; i++) {
		if (((uint32_t *)a)[i] * 2 != ((uint32_t *)c)[i])
			printf("%d %d %d %d\n", i, ((uint32_t *)a)[i], ((uint32_t *)b)[i], ((uint32_t *)c)[i]);
	}

	return 0;
}
