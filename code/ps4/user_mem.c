/* Map mspace and override malloc/free (Piglet needs large heap). */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <sys/types.h>
#include <orbis/_types/kernel.h>
#include "user_mem.h"

static OrbisMspace s_mspace;
static OrbisMallocManagedSize s_mmsize;
static void  *s_mem_start;
static size_t s_mem_size = USER_MEM_SIZE;

static int s_last_reserve_ret;
static int s_last_map_ret;
static size_t s_actual_size; /* size that succeeded */
static off_t s_dmem_phys = -1;
static int s_using_dmem = 0;

int malloc_init(void)
{
	int res;
	size_t sz = 0;

	if (s_mspace)
		return 0;

	size_t total_dmem = sceKernelGetDirectMemorySize();

	/* Split 768 MB total Direct Memory: 256 MB WB_ONION CPU heap + 506 MB Piglet (250 MB SystemShared + 256 MB VideoShared). */
	static const size_t try_dmem_sizes[] = {
		0x10000000ULL, /*  256 MB */
		0
	};
	for (int i = 0; try_dmem_sizes[i] != 0; i++) {
		sz = try_dmem_sizes[i];
		off_t phys = -1;
		int ares = sceKernelAllocateDirectMemory(0, (off_t)total_dmem, sz, USER_MEM_ALIGN, 0, &phys);
		if (ares < 0)
			continue;
		s_mem_start = NULL;
		res = sceKernelMapNamedDirectMemory(&s_mem_start, sz, ORBIS_KERNEL_PROT_CPU_RW, 0, phys, USER_MEM_ALIGN, "WoP Direct Mem");
		s_last_map_ret = res;
		if (res == 0) {
			s_dmem_phys = phys;
			s_using_dmem = 1;
			s_last_reserve_ret = 0;
			goto success;
		}
		sceKernelReleaseDirectMemory(phys, sz);
	}

	/* Fallback: Flexible Memory if Direct Memory is unavailable. */
	static const size_t try_sizes_fixed[] = {
		0x10000000ULL, /*  256 MB */
		0x0C000000ULL, /*  192 MB */
		0x08000000ULL, /*  128 MB */
		0
	};

	for (int i = 0; try_sizes_fixed[i] != 0; i++) {
		sz = try_sizes_fixed[i];

		s_mem_start = NULL;
		res = sceKernelReserveVirtualRange(&s_mem_start, sz, 0, USER_MEM_ALIGN);
		s_last_reserve_ret = res;
		if (res < 0)
			continue;

		res = sceKernelMapNamedSystemFlexibleMemory(&s_mem_start, sz,
		                                            ORBIS_KERNEL_PROT_CPU_RW,
		                                            ORBIS_KERNEL_MAP_FIXED,
		                                            "ioq3 User Mem");
		s_last_map_ret = res;
		if (res == 0)
			goto success;

		/* Map failed -- unmap reservation and try next size. */
		sceKernelMunmap(s_mem_start, sz);
	}

	/* Fallback: same sizes without MAP_FIXED, kernel picks the address.
	 * Some firmware versions allow larger blocks this way. */
	for (int i = 0; try_sizes_fixed[i] != 0; i++) {
		sz = try_sizes_fixed[i];

		s_mem_start = NULL;
		res = sceKernelMapNamedSystemFlexibleMemory(&s_mem_start, sz,
		                                            ORBIS_KERNEL_PROT_CPU_RW,
		                                            0,
		                                            "ioq3 User Mem");
		s_last_map_ret = res;
		if (res == 0) {
			s_last_reserve_ret = 0; /* no reservation needed */
			goto success;
		}
	}

	/* All sizes failed. */
	return s_last_map_ret < 0 ? s_last_map_ret : s_last_reserve_ret;

success:
	s_mem_size = s_actual_size = sz;

	s_mspace = sceLibcMspaceCreate("ioq3 Mspace", s_mem_start, s_mem_size, 0);
	if (!s_mspace)
		return 0x30;

	s_mmsize.sz  = sizeof(s_mmsize);
	s_mmsize.ver = 1;
	sceLibcMspaceMallocStatsFast(s_mspace, &s_mmsize);

	printf("[user_mem] Active heap (%s): %zu MB @ %p\n",
	       s_using_dmem ? "DirectMemory WB_ONION" : "FlexibleMemory",
	       (size_t)(sz / (1024ULL*1024ULL)), s_mem_start);
	return 0;
}

int malloc_get_debug(int *out_reserve, int *out_map, void **out_base,
                     size_t *out_size)
{
	if (out_reserve) *out_reserve = s_last_reserve_ret;
	if (out_map)     *out_map     = s_last_map_ret;
	if (out_base)    *out_base    = s_mem_start;
	if (out_size)    *out_size    = s_actual_size;
	return s_mspace ? 1 : 0;
}

int malloc_finalize(void)
{
	int res;

	if (s_mspace) {
		res = sceLibcMspaceDestroy(s_mspace);
		if (res != 0)
			return 1;
		s_mspace = NULL;
	}

	if (s_using_dmem) {
		sceKernelMunmap(s_mem_start, s_mem_size);
		sceKernelReleaseDirectMemory(s_dmem_phys, s_mem_size);
		s_using_dmem = 0;
		s_dmem_phys = -1;
	} else {
		res = sceKernelReleaseFlexibleMemory(s_mem_start, s_mem_size);
		if (res < 0)
			return 1;
		res = sceKernelMunmap(s_mem_start, s_mem_size);
		if (res < 0)
			return 1;
	}

	return 0;
}

void *malloc(size_t size)
{
	if (!s_mspace)
		malloc_init();
	return sceLibcMspaceMalloc(s_mspace, size);
}

void free(void *ptr)
{
	if (!ptr || !s_mspace)
		return;
	sceLibcMspaceFree(s_mspace, ptr);
}

void *calloc(size_t nelem, size_t size)
{
	if (!s_mspace)
		malloc_init();
	return sceLibcMspaceCalloc(s_mspace, nelem, size);
}

void *realloc(void *ptr, size_t size)
{
	if (!s_mspace)
		malloc_init();
	return sceLibcMspaceRealloc(s_mspace, ptr, size);
}

void *memalign(size_t boundary, size_t size)
{
	if (!s_mspace)
		malloc_init();
	return sceLibcMspaceMemalign(s_mspace, boundary, size);
}

int posix_memalign(void **ptr, size_t boundary, size_t size)
{
	if (!s_mspace)
		malloc_init();
	return sceLibcMspacePosixMemalign(s_mspace, ptr, boundary, size);
}

void *reallocalign(void *ptr, size_t size, size_t boundary)
{
	if (!s_mspace)
		malloc_init();
	return sceLibcMspaceReallocalign(s_mspace, ptr, boundary, size);
}

int malloc_stats(OrbisMallocManagedSize *mmsize)
{
	if (!s_mspace)
		malloc_init();
	return sceLibcMspaceMallocStats(s_mspace, mmsize);
}

int malloc_stats_fast(OrbisMallocManagedSize *mmsize)
{
	if (!s_mspace)
		malloc_init();
	return sceLibcMspaceMallocStatsFast(s_mspace, mmsize);
}

size_t malloc_usable_size(void *ptr)
{
	if (!ptr)
		return 0;
	return sceLibcMspaceMallocUsableSize(ptr);
}

int vasprintf(char **bufp, const char *format, va_list ap)
{
	va_list ap1;
	int bytes;

	va_copy(ap1, ap);
	bytes = vsnprintf(NULL, 0, format, ap1) + 1;
	va_end(ap1);

	*bufp = malloc(bytes);
	if (!*bufp)
		return -1;

	return vsnprintf(*bufp, bytes, format, ap);
}

int asprintf(char **bufp, const char *format, ...)
{
	va_list ap;
	int rv;

	va_start(ap, format);
	rv = vasprintf(bufp, format, ap);
	va_end(ap);

	return rv;
}

char *strdup(const char *s)
{
	size_t len = strlen(s) + 1;
	void *p = malloc(len);
	if (!p)
		return NULL;
	return (char *)memcpy(p, s, len);
}

char *strndup(const char *s, size_t n)
{
	size_t len;
	char *result;

	if (!s)
		return NULL;

	len = strnlen(s, n);
	result = malloc(len + 1);
	if (!result)
		return NULL;

	result[len] = '\0';
	return (char *)memcpy(result, s, len);
}

void get_user_mem_size(size_t *max_mem, size_t *cur_mem)
{
	s_mmsize.sz  = sizeof(s_mmsize);
	s_mmsize.ver = 1;
	sceLibcMspaceMallocStatsFast(s_mspace, &s_mmsize);
	*max_mem += s_mmsize.curSysSz;
	*cur_mem += s_mmsize.curSysSz - s_mmsize.curUseSz;
}
