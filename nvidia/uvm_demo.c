
#include "nv_gpu.h"
#include "nv_qmd.h"

static uint8_t gpu_uuid[16] = {0x50, 0xe8, 0x6c, 0x83, 0x72, 0xc1, 0xad, 0x2f,
							   0xb3, 0xe9, 0x59, 0x2f, 0x2a, 0xa4, 0x45, 0xe9};


static uint64_t vector_add[] = {
	0x00000a0000017a02,
	0x000fc40000000f00,
    0x0000000000067919,
    0x000e280000002500,
    0x0000000000037919,
    0x000e240000002100,
    0x0000000006067a24,
    0x001fca00078e0203,
    0x00005e0006007a0c,
    0x000fd80003f06070,
    0x000000000000094d,
    0x000fea0003800000,
    0x0000000400077802,
    0x000fca0000000f00,
    0x00005a0006047625,
    0x000fc800078e0207,
    0x0000580006027625,
    0x000fc800078e0207,
    0x0000000004047381,
    0x000ea800001ee900,
    0x0000000002037381,
    0x000ea200001ee900,
    0x00005c0006067625,
    0x000fe200078e0207,
    0x0000000304097210,
    0x004fd00007ffe0ff,
    0x0000000906007386,
    0x000fe2000010e900,
    0x000000000000794d,
    0x000fea0003800000,
    0xfffffff000007947,
    0x000fc0000383ffff,
};

int	fd_nvidiactl;
int	fd_uvm;
int fd_nvidia_usermode;

struct nv_memory {
	int fd;
	uint32_t handle;
	uint64_t addr;
	uint32_t size;
};


void alloc_virtual(int fd_nvidiactl, NvHandle hClient, NvHandle  hDevice, 
				   NvHandle va_space, uint32_t alloc_size, NvHandle *handle, NvU64 *addr)
{
	NV_MEMORY_ALLOCATION_PARAMS memory_alloc = {0};
	NVOS64_PARAMETERS os64_para = {0};
	int ret;

	memory_alloc.owner = HEAP_OWNER_RM_CLIENT_GENERIC;
	memory_alloc.type = NVOS32_TYPE_IMAGE;
	memory_alloc.size = alloc_size;
	memory_alloc.attr = (1<<23); //4kb
	memory_alloc.flags = NVOS32_ALLOC_FLAGS_VIRTUAL;
	memory_alloc.hVASpace = va_space;

	memory_alloc.offset = (1<<32);

	os64_para.hRoot = hClient;
	os64_para.hObjectParent = hDevice;
	
	os64_para.hClass = NV50_MEMORY_VIRTUAL;

	os64_para.pAllocParms = &memory_alloc;
	os64_para.paramsSize = sizeof(memory_alloc);

	ret = ioctl(fd_nvidiactl, NV_IOC(_IOC_READ | _IOC_WRITE, NV_IOCTL_MAGIC, NV_ESC_RM_ALLOC,
					sizeof(NVOS64_PARAMETERS)), &os64_para);
	if (ret < 0) {
		fprintf(stderr, "NV_ESC_RM_ALLOC fail\n");
		return -1;
	}
	
	*handle = os64_para.hObjectNew;
	*addr = memory_alloc.offset;

	// printf("os64_para.status = %08x\n", os64_para.status);
	// printf("memory_alloc.offset = %016lx\n", memory_alloc.offset);
	// printf("memory_alloc.address = %016lx\n", memory_alloc.address);
}

void alloc_physical(int fd_nvidiactl, NvHandle hClient, NvHandle  hDevice, 
			   uint32_t alloc_size, NvHandle *handle, NvBool video)
{
	NV_MEMORY_ALLOCATION_PARAMS memory_alloc = {0};
	NVOS64_PARAMETERS os64_para = {0};
	int ret;

	memory_alloc.owner = HEAP_OWNER_RM_CLIENT_GENERIC;
	memory_alloc.type = NVOS32_TYPE_IMAGE;
	memory_alloc.size = alloc_size;
	memory_alloc.attr = (2<<27) | ((video ? 0 : 1) << 25) | (1<<23); //4kb

	os64_para.hRoot = hClient;
	os64_para.hObjectParent = hDevice;
	
	os64_para.hClass = video ? NV01_MEMORY_LOCAL_USER : NV01_MEMORY_SYSTEM;

	os64_para.pAllocParms = &memory_alloc;
	os64_para.paramsSize = sizeof(memory_alloc);

	ret = ioctl(fd_nvidiactl, NV_IOC(_IOC_READ | _IOC_WRITE, NV_IOCTL_MAGIC, NV_ESC_RM_ALLOC,
					sizeof(NVOS64_PARAMETERS)), &os64_para);
	if (ret < 0) {
		fprintf(stderr, "NV_ESC_RM_ALLOC fail\n");
		return -1;
	}
	
	*handle = os64_para.hObjectNew;
	// *addr = memory_alloc.offset;

	// printf("os64_para.status = %08x\n", os64_para.status);
	// printf("memory_alloc.offset = %016lx\n", memory_alloc.offset);
	// printf("memory_alloc.address = %016lx\n", memory_alloc.address);
}

void map_gpu(int fd_nvidiactl, NvHandle hClient, NvHandle  hDevice, uint32_t alloc_size,
		 NvHandle va_handle, NvHandle phy_handle, NvU64 *addr)
{
	NVOS46_PARAMETERS mapDmaParams = {0};
	int ret;

	mapDmaParams.hClient   = hClient;
    mapDmaParams.hDevice   = hDevice;
    mapDmaParams.hDma      = va_handle;
    mapDmaParams.hMemory   = phy_handle;
    mapDmaParams.length    = alloc_size;
    mapDmaParams.flags     = (1<<8);

	ret = ioctl(fd_nvidiactl, NV_IOC(_IOC_READ | _IOC_WRITE, NV_IOCTL_MAGIC, NV_ESC_RM_MAP_MEMORY_DMA,
					sizeof(NVOS46_PARAMETERS)), &mapDmaParams);
	if (ret < 0) {
		fprintf(stderr, "NV_ESC_RM_MAP_MEMORY_DMA fail\n");
		return -1;
	}
	
	
	*addr = mapDmaParams.dmaOffset;

	printf("mapDmaParams.status = %08x\n", mapDmaParams.status);
	printf("mapDmaParams.dmaOffset = %016lx\n", mapDmaParams.dmaOffset);
	printf("mapDmaParams.offset = %016lx\n", mapDmaParams.offset);

}

int alloc_user_ptr(NvHandle hClient, NvHandle hDevice, struct nv_memory *mem)
{
	NVOS32_PARAMETERS os32_para = {0};
	NvHandle phy_handle;
	int ret;

	mem->addr = mmap(mem->addr, mem->size, PROT_READ | PROT_WRITE, MAP_FIXED | MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (mem->addr == MAP_FAILED) {
		perror("mmap failed");
		return -1;
	}

	os32_para.hRoot = hClient;
	os32_para.hObjectParent = hDevice;
	os32_para.function = NVOS32_FUNCTION_ALLOC_OS_DESCRIPTOR;

	os32_para.data.AllocOsDesc.descriptor = mem->addr;
	os32_para.data.AllocOsDesc.limit = mem->size - 1;
	os32_para.data.AllocOsDesc.descriptorType =  NVOS32_DESCRIPTOR_TYPE_OS_PAGE_ARRAY;
	
	os32_para.data.AllocOsDesc.attr = (1<<29) | (1<<27) | (1<<25);
	os32_para.data.AllocOsDesc.attr2 = 0;

	ret = ioctl(fd_nvidiactl, NV_IOC(_IOC_READ | _IOC_WRITE, NV_IOCTL_MAGIC, NV_ESC_RM_VID_HEAP_CONTROL,
					sizeof(NVOS32_PARAMETERS)), &os32_para);
	if (ret < 0) {
		fprintf(stderr, "NV_ESC_RM_VID_HEAP_CONTROL fail, ret = %d\n", ret);
		return -1;
	}
	
	phy_handle = os32_para.data.AllocOsDesc.hMemory;

	UVM_CREATE_EXTERNAL_RANGE_PARAMS create_range = {0};
	create_range.base = mem->addr;
	create_range.length = mem->size;

	ret = ioctl(fd_uvm, UVM_CREATE_EXTERNAL_RANGE, &create_range);
	if (ret < 0) {
		fprintf(stderr, "UVM_CREATE_EXTERNAL_RANGE fail, ret = %d\n", ret);
		return -1;
	}
	assert(create_range.rmStatus == 0);
	
	UvmGpuMappingAttributes mapping_attr = {0};

	memcpy(mapping_attr.gpuUuid, gpu_uuid, 16);

	mapping_attr.gpuMappingType = UvmGpuMappingTypeReadWrite;


	UVM_MAP_EXTERNAL_ALLOCATION_PARAMS map_alloc = {0};
	
	map_alloc.base = mem->addr;
	map_alloc.length = mem->size;

	memcpy(map_alloc.perGpuAttributes[0].gpuUuid, gpu_uuid, 16);

	map_alloc.perGpuAttributes[0].gpuMappingType = UvmGpuMappingTypeReadWrite;

	map_alloc.gpuAttributesCount = 1;

	map_alloc.hClient = hClient;
	map_alloc.hMemory = phy_handle;
	map_alloc.rmCtrlFd = fd_nvidiactl;
	
	ret = ioctl(fd_uvm, UVM_MAP_EXTERNAL_ALLOCATION, &map_alloc);
	if (ret < 0) {
		fprintf(stderr, "UVM_MAP_EXTERNAL_ALLOCATION fail, ret = %d\n", ret);
		return -1;
	}

	mem->handle = phy_handle;
	
	return 0;
}

int alloc_memory(NvHandle hClient, NvHandle  hDevice, struct nv_memory *mem, NvBool video)
{
	const char *dev_node = video ? "/dev/nvidia0" : "/dev/nvidiactl";
	nv_ioctl_nvos33_parameters_with_fd os33_para_fd = {0};
	int ret;

	alloc_physical(fd_nvidiactl, hClient, hDevice, mem->size, &mem->handle, video);
	
	mem->fd = open(dev_node, O_RDWR | O_CLOEXEC);
	if (mem->fd < 0) {
		fprintf(stderr, "cannot open %s\n", dev_node);
		return -1;
	}

	os33_para_fd.params.hClient = hClient;
	os33_para_fd.params.hDevice = hDevice;
	os33_para_fd.params.hMemory = mem->handle;
	os33_para_fd.params.length = mem->size;
	os33_para_fd.params.flags = 2;

	os33_para_fd.fd = mem->fd;

	ret = ioctl(fd_nvidiactl, NV_IOC(_IOC_READ | _IOC_WRITE, NV_IOCTL_MAGIC, NV_ESC_RM_MAP_MEMORY,
					sizeof(nv_ioctl_nvos33_parameters_with_fd)), &os33_para_fd);
	if (ret < 0) {
		fprintf(stderr, "NV_ESC_RM_MAP_MEMORY fail, ret = %d\n", ret);
		return -1;
	}

	assert(os33_para_fd.params.status == 0);

	mem->addr = mmap(mem->addr, mem->size, PROT_READ | PROT_WRITE, MAP_FIXED | MAP_SHARED, mem->fd, 0);
	if (mem->addr == MAP_FAILED) {
		perror("mmap failed");
		return -1;
	}

	UVM_CREATE_EXTERNAL_RANGE_PARAMS create_range = {0};
	create_range.base = mem->addr;
	create_range.length = mem->size;

	ret = ioctl(fd_uvm, UVM_CREATE_EXTERNAL_RANGE, &create_range);
	if (ret < 0) {
		fprintf(stderr, "UVM_CREATE_EXTERNAL_RANGE fail, ret = %d\n", ret);
		return -1;
	}
	assert(create_range.rmStatus == 0);
	
	UvmGpuMappingAttributes mapping_attr = {0};

	memcpy(mapping_attr.gpuUuid, gpu_uuid, 16);

	mapping_attr.gpuMappingType = UvmGpuMappingTypeReadWrite;

	UVM_MAP_EXTERNAL_ALLOCATION_PARAMS map_alloc = {0};
	
	map_alloc.base = mem->addr;
	map_alloc.length = mem->size;

	memcpy(map_alloc.perGpuAttributes[0].gpuUuid, gpu_uuid, 16);

	map_alloc.perGpuAttributes[0].gpuMappingType = UvmGpuMappingTypeReadWrite;

	map_alloc.gpuAttributesCount = 1;

	map_alloc.hClient = hClient;
	map_alloc.hMemory = mem->handle;
	map_alloc.rmCtrlFd = fd_nvidiactl;
	
	ret = ioctl(fd_uvm, UVM_MAP_EXTERNAL_ALLOCATION, &map_alloc);
	if (ret < 0) {
		fprintf(stderr, "UVM_MAP_EXTERNAL_ALLOCATION fail, ret = %d\n", ret);
		return -1;
	}

	return 0;
}

int alloc_video(NvHandle hClient, NvHandle  hDevice, struct nv_memory *mem)
{
	return alloc_memory(hClient, hDevice, mem, 1);
}

int alloc_sys(NvHandle hClient, NvHandle  hDevice, struct nv_memory *mem)
{
	return alloc_memory(hClient, hDevice, mem, 0);
}

int alloc_client(NvHandle *client_hanlde)
{
	NVOS64_PARAMETERS os64_para = {0};
	NvHandle hClient;
	int ret;
	
	os64_para.hRoot = 0;
	os64_para.hObjectParent = 0;
	os64_para.hObjectNew = 0;
	os64_para.hClass = NV01_ROOT;
	os64_para.pAllocParms = &hClient;
	os64_para.paramsSize = sizeof(hClient);

	ret = ioctl(fd_nvidiactl, NV_IOC(_IOC_READ | _IOC_WRITE, NV_IOCTL_MAGIC, NV_ESC_RM_ALLOC,
					sizeof(NVOS64_PARAMETERS)), &os64_para);
	if (ret < 0) {
		fprintf(stderr, "NV_ESC_RM_ALLOC fail\n");
		return -1;
	}

	*client_hanlde = hClient;

	return 0;
}

int alloc_device(NvHandle client, NvHandle *device)
{
	NV0080_ALLOC_PARAMETERS device_alloc = {0};
	NVOS64_PARAMETERS os64_para = {0};
	int ret;

	device_alloc.deviceId = 0;
    device_alloc.hClientShare = client;

	os64_para.hRoot = client;
	os64_para.hObjectParent = client;
	os64_para.hClass = NV01_DEVICE_0;
	os64_para.pAllocParms = &device_alloc;
	os64_para.paramsSize = sizeof(device_alloc);

	ret = ioctl(fd_nvidiactl, NV_IOC(_IOC_READ | _IOC_WRITE, NV_IOCTL_MAGIC, NV_ESC_RM_ALLOC,
					sizeof(NVOS64_PARAMETERS)), &os64_para);
	if (ret < 0) {
		fprintf(stderr, "NV_ESC_RM_ALLOC fail\n");
		return -1;
	}
	
	*device = os64_para.hObjectNew;

	return 0;
}

int alloc_subdevice(NvHandle client, NvHandle device, NvHandle *subdevice)
{
	NV2080_ALLOC_PARAMETERS subdevice_alloc = {0};
	NVOS64_PARAMETERS os64_para = {0};
	int ret;

	subdevice_alloc.subDeviceId = 0;

	os64_para.hRoot = client;
	os64_para.hObjectParent = device;
	os64_para.hClass = NV20_SUBDEVICE_0;
	os64_para.pAllocParms = &subdevice_alloc;
	os64_para.paramsSize = sizeof(subdevice_alloc);

	ret = ioctl(fd_nvidiactl, NV_IOC(_IOC_READ | _IOC_WRITE, NV_IOCTL_MAGIC, NV_ESC_RM_ALLOC,
					sizeof(NVOS64_PARAMETERS)), &os64_para);
	if (ret < 0) {
		fprintf(stderr, "NV_ESC_RM_ALLOC fail\n");
		return -1;
	}
	
	*subdevice = os64_para.hObjectNew;
	return 0;
}

int alloc_vaspce(NvHandle client, NvHandle device, NvHandle *vaspace)
{
	NV_VASPACE_ALLOCATION_PARAMETERS vaspace_alloc = {0};
	NVOS64_PARAMETERS os64_para = {0};
	int ret;

    vaspace_alloc.index  = NV_VASPACE_ALLOCATION_INDEX_GPU_NEW;
	vaspace_alloc.vaBase = 0;
    vaspace_alloc.vaSize = 0x7fffffffffff+1;
    
	vaspace_alloc.flags = NV_VASPACE_ALLOCATION_FLAGS_IS_EXTERNALLY_OWNED;

	// vaspace_alloc.bigPageSize = NV_VASPACE_BIG_PAGE_SIZE_64K;

	memset(&os64_para, 0, sizeof(os64_para));

	os64_para.hRoot = client;
	os64_para.hObjectParent = device;
	os64_para.hClass = FERMI_VASPACE_A;
	os64_para.pAllocParms = &vaspace_alloc;
	os64_para.paramsSize = sizeof(vaspace_alloc);

	ret = ioctl(fd_nvidiactl, NV_IOC(_IOC_READ | _IOC_WRITE, NV_IOCTL_MAGIC, NV_ESC_RM_ALLOC,
					sizeof(NVOS64_PARAMETERS)), &os64_para);
	if (ret < 0) {
		fprintf(stderr, "NV_ESC_RM_ALLOC fail\n");
		return -1;
	}

	*vaspace = os64_para.hObjectNew;

	return 0;
}

int alloc_channel(NvHandle client, NvHandle device, NvHandle vaspace,
				  uint64_t gpfifo_addr, NvHandle userd_handle, NvHandle *channel)
{
	NV_CHANNEL_ALLOC_PARAMS channel_alloc = {0};
	NVOS64_PARAMETERS os64_para = {0};
	int ret;

	channel_alloc.gpFifoOffset = gpfifo_addr;
	channel_alloc.gpFifoEntries = 4096/8;
	channel_alloc.hVASpace = vaspace;
	channel_alloc.engineType = UVM_GPU_CHANNEL_ENGINE_TYPE_GR;
	channel_alloc.subDeviceId = 0;

	channel_alloc.hUserdMemory[0] = userd_handle;

	channel_alloc.userdOffset[0] = 0;

	// channel_alloc.instanceMem.base = vid_addr + 4096;
	// channel_alloc.instanceMem.size = 4096;
	// channel_alloc.instanceMem.addressSpace = 1;
	// channel_alloc.instanceMem.cacheAttrib = 1;

	// channel_alloc.userdMem.base = vid_addr;
	// channel_alloc.userdMem.size = 4096;
	// channel_alloc.userdMem.addressSpace = 1;
	// channel_alloc.userdMem.cacheAttrib = 1;

	// channel_alloc.ramfcMem.base = vid_addr + 4096*3;
	// channel_alloc.ramfcMem.size = 4096;
	// channel_alloc.ramfcMem.addressSpace = 1;
	// channel_alloc.ramfcMem.cacheAttrib = 1;

	// channel_alloc.mthdbufMem.base = vid_addr + 4096*4;
	// channel_alloc.mthdbufMem.size = 4096;
	// channel_alloc.mthdbufMem.addressSpace = 1;
	// channel_alloc.mthdbufMem.cacheAttrib = 1;

	memset(&os64_para, 0, sizeof(os64_para));

	os64_para.hRoot = client;
	os64_para.hObjectParent = device;
	os64_para.hClass = TURING_CHANNEL_GPFIFO_A;
	os64_para.pAllocParms = &channel_alloc;
	os64_para.paramsSize = sizeof(channel_alloc);

	ret = ioctl(fd_nvidiactl, NV_IOC(_IOC_READ | _IOC_WRITE, NV_IOCTL_MAGIC, NV_ESC_RM_ALLOC,
					sizeof(NVOS64_PARAMETERS)), &os64_para);
	if (ret < 0) {
		fprintf(stderr, "NV_ESC_RM_ALLOC fail\n");
		return -1;
	}

	*channel = os64_para.hObjectNew;

	return 0;
}

int alloc_usermode(NvHandle client, NvHandle sudevice, uint64_t *usermode_addr)
{
	nv_ioctl_nvos33_parameters_with_fd os33_para_fd = {0};
	NVOS64_PARAMETERS os64_para = {0};
	NvHandle usermode;
	
	int ret;

	os64_para.hRoot = client;
	os64_para.hObjectParent = sudevice;
	os64_para.hClass = VOLTA_USERMODE_A;

	ret = ioctl(fd_nvidiactl, NV_IOC(_IOC_READ | _IOC_WRITE, NV_IOCTL_MAGIC, NV_ESC_RM_ALLOC,
					sizeof(NVOS64_PARAMETERS)), &os64_para);
	if (ret < 0) {
		fprintf(stderr, "NV_ESC_RM_ALLOC fail\n");
		return -1;
	}

	usermode = os64_para.hObjectNew;

	os33_para_fd.params.hClient = client;
	os33_para_fd.params.hDevice = sudevice;
	os33_para_fd.params.hMemory = usermode;
	os33_para_fd.params.length = NVC361_NV_USERMODE__SIZE;
	os33_para_fd.params.flags = 2;

	os33_para_fd.fd = fd_nvidia_usermode;

	ret = ioctl(fd_nvidiactl, NV_IOC(_IOC_READ | _IOC_WRITE, NV_IOCTL_MAGIC, NV_ESC_RM_MAP_MEMORY,
					sizeof(nv_ioctl_nvos33_parameters_with_fd)), &os33_para_fd);
	if (ret < 0) {
		fprintf(stderr, "NV_ESC_RM_MAP_MEMORY fail, ret = %d\n", ret);
		return -1;
	}

	assert(os33_para_fd.params.status == 0);

	void *addr = mmap(NULL, NVC361_NV_USERMODE__SIZE,
							   PROT_READ | PROT_WRITE, MAP_SHARED, fd_nvidia_usermode, 0);
	if (addr == MAP_FAILED) {
		perror("mmap failed");
		return -1;
	}

	*usermode_addr = addr;

	return 0;
}

int alloc_gr(NvHandle client, NvHandle channel, NvHandle *gr_handle)
{
	NV_GR_ALLOCATION_PARAMETERS gr_alloc = {0};
	NVOS64_PARAMETERS os64_para = {0};
	int ret;

	gr_alloc.version = 2;
	gr_alloc.size = sizeof(gr_alloc);

	os64_para.hRoot = client;
	os64_para.hObjectParent = channel;
	os64_para.hClass = TURING_COMPUTE_A;
	os64_para.pAllocParms = &gr_alloc;
	os64_para.paramsSize = sizeof(gr_alloc);

	ret = ioctl(fd_nvidiactl, NV_IOC(_IOC_READ | _IOC_WRITE, NV_IOCTL_MAGIC, NV_ESC_RM_ALLOC,
					sizeof(NVOS64_PARAMETERS)), &os64_para);
	if (ret < 0) {
		fprintf(stderr, "NV_ESC_RM_ALLOC fail\n");
		return -1;
	}

	*gr_handle = os64_para.hObjectNew;

	assert(os64_para.status == 0);

	return 0;
}

int get_doorbell_token(NvHandle client, NvHandle channel, NvHandle *doorbell_token)
{
	NVC36F_CTRL_CMD_GPFIFO_GET_WORK_SUBMIT_TOKEN_PARAMS token = {0};

	NVOS54_PARAMETERS os54_para = {0};
	int ret;

	os54_para.hClient = client;
	os54_para.hObject = channel;
	os54_para.cmd = NVC36F_CTRL_CMD_GPFIFO_GET_WORK_SUBMIT_TOKEN;

	os54_para.params = &token;
	os54_para.paramsSize = sizeof(token);

	ret = ioctl(fd_nvidiactl, NV_IOC(_IOC_READ | _IOC_WRITE, NV_IOCTL_MAGIC, NV_ESC_RM_CONTROL,
					sizeof(NVOS54_PARAMETERS)), &os54_para);
	if (ret < 0) {
		fprintf(stderr, "NV_ESC_RM_CONTROL fail\n");
		return -1;
	}
	
	*doorbell_token = token.workSubmitToken;

	return 0;
}

int register_channel(NvHandle client, NvHandle channel)
{
	uint32_t channel_size = 128*1024*1024;
	void *channel_base = 0x200000000;
	int ret;

    channel_base = mmap(channel_base, channel_size, PROT_READ | PROT_WRITE,
						MAP_FIXED | MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (channel_base == MAP_FAILED) {
		perror("mmap failed");
		return -1;
	}

	UVM_REGISTER_CHANNEL_PARAMS register_channel = {0};

	memcpy(register_channel.gpuUuid, gpu_uuid, 16);

	register_channel.hClient = client;
	register_channel.hChannel = channel;
	register_channel.rmCtrlFd = fd_nvidiactl;
	register_channel.base = channel_base;
	register_channel.length = channel_size;

	ret = ioctl(fd_uvm, UVM_REGISTER_CHANNEL, &register_channel);
	if (ret < 0) {
		fprintf(stderr, "UVM_REGISTER_CHANNEL fail, ret = %d\n", ret);
		return -1;
	}
	
	return 0;
}

int bind_and_schedule_channel(NvHandle client, NvHandle channel)
{
	NVA06F_CTRL_GPFIFO_SCHEDULE_PARAMS channel_sched = {0};
	NVA06F_CTRL_BIND_PARAMS channel_bind = {0};
	NVOS54_PARAMETERS os54_para = {0};
	int ret;

	channel_bind.engineType = UVM_GPU_CHANNEL_ENGINE_TYPE_GR;

	os54_para.hClient = client;
	os54_para.hObject = channel;
	os54_para.cmd = NVA06F_CTRL_CMD_BIND;
	os54_para.params = &channel_bind;
	os54_para.paramsSize = sizeof(channel_bind);

	ret = ioctl(fd_nvidiactl, NV_IOC(_IOC_READ | _IOC_WRITE, NV_IOCTL_MAGIC, NV_ESC_RM_CONTROL,
					sizeof(NVOS54_PARAMETERS)), &os54_para);
	if (ret < 0) {
		fprintf(stderr, "NV_ESC_RM_CONTROL fail\n");
		return -1;
	}
	assert(os54_para.status == 0);
	
	channel_sched.bEnable = 1;

	memset(&os54_para, 0, sizeof(NVOS54_PARAMETERS));

	os54_para.hClient = client;
	os54_para.hObject = channel;
	os54_para.cmd = NVA06F_CTRL_CMD_GPFIFO_SCHEDULE;
	os54_para.params = &channel_sched;
	os54_para.paramsSize = sizeof(channel_sched);

	ret = ioctl(fd_nvidiactl, NV_IOC(_IOC_READ | _IOC_WRITE, NV_IOCTL_MAGIC, NV_ESC_RM_CONTROL,
					sizeof(NVOS54_PARAMETERS)), &os54_para);
	if (ret < 0) {
		fprintf(stderr, "NV_ESC_RM_CONTROL fail\n");
		return -1;
	}

	return 0;
}


int uvm_init()
{
	UVM_INITIALIZE_PARAMS init_para = {0};
	int ret;

	init_para.flags = UVM_INIT_FLAGS_MULTI_PROCESS_SHARING_MODE;

	ret = ioctl(fd_uvm, UVM_INITIALIZE, &init_para);
	if (ret < 0) {
		fprintf(stderr, "UVM_INITIALIZE fail\n");
		return -1;
	}

	assert(init_para.rmStatus == 0);

	return 0;
}

int uvm_register_gpu()
{
	UVM_REGISTER_GPU_PARAMS regiser_gpu = {0};
	int ret;

	memcpy(regiser_gpu.gpu_uuid, gpu_uuid, 16);
	
	regiser_gpu.rmCtrlFd = fd_nvidiactl;

	ret = ioctl(fd_uvm, UVM_REGISTER_GPU, &regiser_gpu);
	if (ret < 0) {
		fprintf(stderr, "UVM_REGISTER_GPU fail\n");
		return -1;
	}

	assert(regiser_gpu.rmStatus == 0);

	return 0;
}

int uvm_register_gpu_vaspace(NvHandle client, NvHandle vaspace)
{

	UVM_REGISTER_GPU_VASPACE_PARAMS register_vaspace = {0};
	int ret;

	memcpy(register_vaspace.gpu_uuid, gpu_uuid, 16);

	register_vaspace.rmCtrlFd = fd_nvidiactl;
	register_vaspace.hClient = client;
	register_vaspace.hVaSpace = vaspace;
	

	ret = ioctl(fd_uvm, UVM_REGISTER_GPU_VASPACE, &register_vaspace);
	if (ret < 0) {
		fprintf(stderr, "UVM_REGISTER_GPU_VASPACE fail\n");
		return -1;
	}

	assert(register_vaspace.rmStatus == 0);

	return 0;
}

struct channel {
	uint32_t channel_handle;

	uint32_t *gpfifo;
	uint32_t *pb;
	
	uint32_t *userd;
	uint32_t userd_handle;

	uint32_t *user_mode;
	uint32_t user_mode_handle;

	uint32_t doorbell_token;

};

void fill_qmd(struct nv_qmd *qmd, uint64_t pgm_addr, uint64_t cb_addr, uint64_t test_data_addr)
{
	
	memset(qmd, 0, 0x1000);

	// qmd->PROGRAM_OFFSET = 0x10;

	// SM_GLOBAL_CACHING_ENABLE
	qmd->reserved04 = (1<<6);

	// 366 RELEASE_MEMBAR_TYPE
	// 368 CWD_MEMBAR_TYPE
	// qmd->reserved11 = (0x1<<16) | (0x1<<14);

	// 
	qmd->version = (2 << 4) | (3);

	// num thread blocks
	qmd->CTA_RASTER_WIDTH = 4;
	qmd->CTA_RASTER_HEIGHT = 1;
	qmd->CTA_RASTER_DEPTH = 1;

	// thread block size
	qmd->CTA_THREAD_DIMENSION0 = 256;
	qmd->CTA_THREAD_DIMENSION1 = 1;
	qmd->CTA_THREAD_DIMENSION2 = 1;

	// one bit represents one TPC(two SM)
	qmd->SM_DISABLE_MASK_LOWER = 0x6;
	qmd->SM_DISABLE_MASK_UPPER = 0xffff;
	
	// constant buffer valid
	qmd->CONSTANT_BUFFER_VALID = 0xff;

	qmd->REGISTER_COUNT_V = 12;
	qmd->reserved30 = (12 << 24);
	
	// shared memory per thread block
	// register per therad
	// qmd->TARGET_SM_CONFIG_SHARED_MEM_SIZE = (64 * 1024) / 4096;

	uint64_t *pgm = pgm_addr;

	for (int i=0; i < 0x100/8; i++)
		pgm[i] = vector_add[i];
	
	// pgm prefetch addr and size

	// qmd->PROGRAM_OFFSET = nvm_pgm.addr >> 8;
	// qmd->reserved31 = (0x100 << 9) | (nvm_pgm.addr>>40);

	uint64_t a = test_data_addr;
	uint64_t b = a + 0x1000;
	uint64_t c = b + 0x1000;
	uint64_t n = c + 0x1000;
		
	// thread block size addr
	uint64_t v0 = n + 0x1000;

	// stack pointer
	uint64_t v28 = v0 + 0x1000;

	// printf("a = %016lx\n", a);
	// printf("b = %016lx\n", b);
	// printf("c = %016lx\n", c);

	*(uint32_t *)v28 = 1;

	for (int i = 0; i < 1024; i++) {
		((uint32_t *)a)[i] = i;
		((uint32_t *)b)[i] = i;
		((uint32_t *)c)[i] = 0;
	}
	
	*(uint32_t *)n = 1024;


	// c[0x0][0x160] -> a 
	// c[0x0][0x168] -> b
	// c[0x0][0x170] -> c
	// c[0x0][0x178] -> n
		
	uint8_t *cb = cb_addr;

	// thread block size
	// 当thread block size填错成地址时，出现out of bounds access错误
	// https://docs.nvidia.com/deploy/xid-errors/archive/index.html#xid-13-gr-sw-notify-error

	*(uint32_t *)(cb) = 256;

	*(uint64_t *)(cb + 0x28) = v28;

	*(uint64_t *)(cb + 0x160) = a;
	*(uint64_t *)(cb + 0x168) = b;
	*(uint64_t *)(cb + 0x170) = c;

	*(uint64_t *)(cb + 0x178) = n;

	// one constant buffer occupies 2 DWs
	// 1024
	qmd->CONSTANT_BUFFER_ADDR_LOWER = cb_addr & 0xffffffff;

	// constant buffer size
	// 1056 address upper
	// 1074 invalidate
	// 1075 size >> 4
	// 0x17c doesn't work
	qmd->reserved33 = ((0x180>>4)<<19) | (0x1<<18) | (cb_addr >> 32);

	qmd->PROGRAM_ADDRESS_LOWER = pgm_addr & 0xffffffff;
	qmd->PROGRAM_ADDRESS_UPPER = pgm_addr >> 32;
}


void emit_acquire_fence(uint64_t pb_addr, uint64_t fence_addr)
{
	uint32_t *pb_acq = pb_addr;

	// acquire fence
	// ACQ_CIRC_GEQ | ACQUIRE_SWITCH_TSG_EN
    // 0x20000000 | (size << 16) | (subc << 13) | (mthd >> 2);
	// NVC46F_SEM_ADDR_LO
	// subc 0 for graphics

	*pb_acq++ = (0x20000000 | (5 << 16) | (0 << 13) | (0x5c >> 2));
	*pb_acq++ = fence_addr;
	*pb_acq++ = fence_addr>>32;
	*pb_acq++ = 0xdeadbeef; 
	*pb_acq++ = 0xdeadbeef;// payload hi
	*pb_acq++ = (0<<24) | (1<<12) | (3<<0); // ACQ_CIRC_GEQ | ACQ_CIRC_GEQ
	
	//NVC46F_NON_STALL_INTERRUPT
	*pb_acq++ = (0x20000000 | (1 << 16) | (0 << 13) | (0x20 >> 2));
	*pb_acq++ = 0xdeadbeef;
}

void emit_release_fence(uint64_t pb_addr, uint64_t fence_addr)
{
	uint32_t *pb_rel = pb_addr;

	// release fence
    // 0x20000000 | (size << 16) | (subc << 13) | (mthd >> 2);
	// NVC46F_SEM_ADDR_LO
	// subc 0 for graphics
	*pb_rel++ = (0x20000000 | (5 << 16) | (0 << 13) | (0x5c >> 2));
	*pb_rel++ = fence_addr;
	*pb_rel++ = fence_addr>>32;
	*pb_rel++ = 0xdeadbeef; 
	*pb_rel++ = 0xdeadbeef;// payload hi
	*pb_rel++ = (0<<24) | (1<<20) | (1<<0); // RELEASE_WFI_EN | OPERATION_RELEASE
	
	//NVC46F_NON_STALL_INTERRUPT
	*pb_rel++ = (0x20000000 | (1 << 16) | (0 << 13) | (0x20 >> 2));
	*pb_rel++ = 0xdeadbeef;
}

int main()
{
	int ret;

	int	fd_nvidia0 = open("/dev/nvidia0", O_RDWR | O_CLOEXEC);
	if (fd_nvidia0 < 0) {
		fprintf(stderr, "cannot open nvidia0\n");
		return -1;
	}

	fd_nvidia_usermode = open("/dev/nvidia0", O_RDWR | O_CLOEXEC);
	if (fd_nvidia_usermode < 0) {
		fprintf(stderr, "cannot open nvidia0\n");
		return -1;
	}

	fd_nvidiactl = open("/dev/nvidiactl", O_RDWR | O_CLOEXEC);
	if (fd_nvidiactl < 0) {
		fprintf(stderr, "cannot open nvidiactl\n");
		return -1;
	}
	
	fd_uvm = open("/dev/nvidia-uvm", O_RDWR | O_CLOEXEC);
	if (fd_uvm < 0) {
		fprintf(stderr, "cannot open uvm\n");
		return -1;
	}


	NvHandle hClient = 0;
    NvHandle hDevice = 0;
    NvHandle hSubDevice = 0;
	NvHandle hVaSpace = 0;
	NvHandle hChannel = 0;
	NvHandle gr_handle = 0;
	NvHandle hUsermode = 0;

	
	const uint64_t gpfifo_addr = 0x100000000;
	const uint32_t gpfifo_size = 0x100000;

	const uint64_t userd_addr = 0x110000000;
	const uint32_t userd_size = 0x10000;

	const uint64_t descriptor_addr = 0x120000000;
	const uint32_t descriptor_size = 0x1000;

	const uint64_t program_addr = 0x130000000;
	const uint32_t program_size = 0x1000;

	const uint64_t const_buff_addr = 0x140000000;
	const uint32_t const_buff_size = 0x1000;

	const uint64_t test_data_addr = 0x150000000;
	const uint32_t test_data_size = 0x10000;

	uint64_t usermode_addr;
	NvHandle doorbell_token;

	alloc_client(&hClient);
	alloc_device(hClient, &hDevice);
	alloc_subdevice(hClient, hDevice, &hSubDevice);
	alloc_vaspce(hClient, hDevice, &hVaSpace);

	uvm_init();

	uvm_register_gpu();
	uvm_register_gpu_vaspace(hClient, hVaSpace);

	struct nv_memory nvm_gpfifo = {0};

	nvm_gpfifo.addr = gpfifo_addr;
	nvm_gpfifo.size = gpfifo_size;

	alloc_video(hClient, hDevice, &nvm_gpfifo);
	
	struct nv_memory nvm_descriptor = {0};

	nvm_descriptor.addr = descriptor_addr;
	nvm_descriptor.size = descriptor_size;

	alloc_video(hClient, hDevice, &nvm_descriptor);

	struct nv_memory nvm_pgm = {0};

	nvm_pgm.addr = program_addr;
	nvm_pgm.size = program_size;

	alloc_video(hClient, hDevice, &nvm_pgm);
	memset(nvm_pgm.addr, 0, nvm_pgm.size);

	struct nv_memory nvm_cb = {0};

	nvm_cb.addr = const_buff_addr;
	nvm_cb.size = const_buff_size;

	alloc_video(hClient, hDevice, &nvm_cb);
	memset(nvm_cb.addr, 0, nvm_cb.size);

	struct nv_memory nvm_test = {0};

	nvm_test.addr = test_data_addr;
	nvm_test.size = test_data_size;

	alloc_video(hClient, hDevice, &nvm_test);
	memset(nvm_test.addr, 0, nvm_test.size);

	struct nv_memory nvm_userd = {0};

	nvm_userd.addr = userd_addr;
	nvm_userd.size = userd_size;

	alloc_user_ptr(hClient, hDevice, &nvm_userd);

	alloc_channel(hClient, hDevice, hVaSpace, gpfifo_addr, nvm_userd.handle, &hChannel);

	alloc_usermode(hClient, hSubDevice, &usermode_addr);

	alloc_gr(hClient, hChannel, &gr_handle);

	get_doorbell_token(hClient, hChannel, &doorbell_token);
	
	register_channel(hClient, hChannel);

	bind_and_schedule_channel(hClient, hChannel);

	uint32_t *gpfifo = (uint32_t *)gpfifo_addr;
	uint32_t gpfifo_wptr = 0;

	uint64_t fence_addr = gpfifo_addr + 0x1000;

	struct nv_qmd *qmd = (struct nv_qmd *)nvm_descriptor.addr;
	
	memset(qmd, 0, 0x1000);

	fill_qmd(qmd, nvm_pgm.addr, nvm_cb.addr, nvm_test.addr);

	uint64_t pb_acq = fence_addr + 0x1000;

	emit_acquire_fence(pb_acq, fence_addr);

	gpfifo[gpfifo_wptr++] = (uint64_t)pb_acq;
	gpfifo[gpfifo_wptr++] = ((8) << 10) | ((uint64_t)pb_acq >> 32);

	uint64_t pb_launch_kernel = pb_acq + 0x1000;

	launch_kernel(pb_launch_kernel, nvm_descriptor.addr);

	gpfifo[gpfifo_wptr++] = (uint64_t)pb_launch_kernel;
	gpfifo[gpfifo_wptr++] = ((6) << 10) | ((uint64_t)pb_launch_kernel >> 32);

	uint64_t pb_rel = pb_launch_kernel + 0x1000;

	emit_release_fence(pb_rel, fence_addr);

	gpfifo[gpfifo_wptr++] = (uint64_t)pb_rel;
	gpfifo[gpfifo_wptr++] = ((8) << 10) | ((uint64_t)pb_rel >> 32);


	TuringAControlGPFifo *userd = (TuringAControlGPFifo *)(nvm_userd.addr);

	__sync_synchronize();

	userd->GPPut = gpfifo_wptr>>1;
	
	__sync_synchronize();

	*(uint32_t *)((uint64_t)usermode_addr + NVC361_NOTIFY_CHANNEL_PENDING) = doorbell_token;

	while (*(uint32_t *)fence_addr != 0xdeadbeef)
	{
		/* code */
	}

	while (userd->GPGet< userd->GPPut)
	{
		/* code */
	}
	
	while (userd->Get < userd->Put)
	{
		/* code */
	}

	uint64_t a = nvm_test.addr;
	uint64_t b = a + 0x1000;
	uint64_t c = b + 0x1000;
	uint64_t n = c + 0x1000;

	for (int i = 0; i < 1024; i++) {
		if (((uint32_t *)a)[i] * 2 != ((uint32_t *)c)[i])
			printf("%d %d %d %d\n", i, ((uint32_t *)a)[i], ((uint32_t *)b)[i], ((uint32_t *)c)[i]);
	}


	return 0;
}
