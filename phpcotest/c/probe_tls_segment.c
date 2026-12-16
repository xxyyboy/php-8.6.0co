/* 验证"整段 TLS 拷贝"是否可行：能否可靠地取得本线程某个共享库的 TLS 块起始地址。
 * 做法：dl_iterate_phdr 找到含目标符号的模块与它的 PT_TLS，再用该模块里一个已知 TLS 变量的
 * 地址反推块基址（块基址 = &变量 - 变量在段内的偏移）。 */
#define _GNU_SOURCE
#include <elf.h>
#include <link.h>
#include <stdio.h>
#include <string.h>
#include <dlfcn.h>
#include <stdint.h>

struct find { const char *needle; size_t memsz; size_t modid; int found; };

static int cb(struct dl_phdr_info *info, size_t sz, void *data)
{
	struct find *f = data;
	if (!info->dlpi_name || !strstr(info->dlpi_name, f->needle)) return 0;
	for (int i = 0; i < info->dlpi_phnum; i++) {
		if (info->dlpi_phdr[i].p_type == PT_TLS) {
			f->memsz = info->dlpi_phdr[i].p_memsz;
			f->modid = info->dlpi_tls_modid;
			f->found = 1;
			printf("  模块 %s: PT_TLS memsz=%zu tls_modid=%zu tls_data=%p\n", info->dlpi_name, f->memsz, f->modid, info->dlpi_tls_data);
		}
	}
	return f->found;
}

int main(void)
{
	void *h = dlopen("/sddata/DEV/php/build-co-dbg/inst/lib/libphp.so", RTLD_NOW | RTLD_GLOBAL);
	if (!h) { printf("dlopen 失败: %s\n", dlerror()); return 1; }
	struct find f = { "libphp.so", 0, 0, 0 };
	dl_iterate_phdr(cb, &f);
	printf("found=%d memsz=%zu modid=%zu\n", f.found, f.memsz, f.modid);
	return !f.found;
}
