#include "memory.h"
#ifdef _WIN32
#include <windows.h>

bool collect(Memory *out) {
    MEMORYSTATUSEX status = {0};
    status.dwLength = sizeof status;
    if (!GlobalMemoryStatusEx(&status)) return false;
    *out = (Memory){status.ullTotalPhys, status.ullAvailPhys, GetTickCount64()/1000,
                    "Windows", "GlobalMemoryStatusEx"};
    return true;
}
#elif defined(__APPLE__)
#include <mach/mach.h>
#include <sys/sysctl.h>
#include <time.h>

bool collect(Memory *out) {
    uint64_t total;
    size_t len = sizeof total;
    if (sysctlbyname("hw.memsize", &total, &len, NULL, 0)) return false;
    mach_port_t host = mach_host_self();
    vm_statistics64_data_t vm;
    mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;
    vm_size_t page;
    bool ok = host_page_size(host, &page) == KERN_SUCCESS &&
        host_statistics64(host, HOST_VM_INFO64, (host_info64_t)&vm, &count) == KERN_SUCCESS;
    mach_port_deallocate(mach_task_self(), host);
    struct timespec ts;
    if (!ok || clock_gettime(CLOCK_MONOTONIC, &ts)) return false;
    /* Inactive pages are only an estimate of reclaimable memory. */
    uint64_t available = ((uint64_t)vm.free_count + vm.inactive_count) * page;
    *out = (Memory){total, available, (uint64_t)ts.tv_sec,
                    "macOS", "Mach VM + sysctl"};
    return true;
}
#else
#include <stdio.h>
#include <string.h>
#include <sys/sysinfo.h>
#include <sys/utsname.h>

bool collect(Memory *out) {
    FILE *file = fopen("/proc/meminfo", "r");
    if (!file) return false;
    unsigned long long total = 0, available = 0;
    bool found = false;
    char line[256];
    while (fgets(line, sizeof line, file)) {
        if (sscanf(line, "MemTotal: %llu kB", &total) == 1) continue;
        if (sscanf(line, "MemAvailable: %llu kB", &available) == 1) {
            found = true;
            break;
        }
    }
    fclose(file);
    struct sysinfo info;
    struct utsname os;
    if (!found || sysinfo(&info) || uname(&os)) return false;
    bool wsl = strstr(os.release, "microsoft") || strstr(os.release, "Microsoft");
    *out = (Memory){total*1024, available*1024, (uint64_t)info.uptime,
                    wsl ? "Linux (WSL)" : "Linux", "/proc/meminfo"};
    return true;
}
#endif
