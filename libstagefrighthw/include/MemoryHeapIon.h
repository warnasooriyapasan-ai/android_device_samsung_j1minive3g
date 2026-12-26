/*
 * Copyright (C) 2012 Spreadtrum Communications Inc.
 *
 * Minimal MemoryHeapIon header matching stock SM-J106H libmemoryheapion.so ABI.
 */

#ifndef ANDROID_MEMORY_HEAP_ION_H
#define ANDROID_MEMORY_HEAP_ION_H

#include <binder/MemoryHeapBase.h>

namespace android {

class MemoryHeapIon : public MemoryHeapBase {
public:
    MemoryHeapIon(const char *device, size_t size, uint32_t flags = 0, unsigned long memory_types = 0);
    MemoryHeapIon();
    virtual ~MemoryHeapIon();

    int get_phy_addr_from_ion(unsigned long *phy_addr, size_t *size);
    static int Get_phy_addr_from_ion(int fd, unsigned long *phy_addr, size_t *size);
    int get_iova(int id, unsigned long *mmu_addr, size_t *size);
    static int Get_iova(int id, int fd, unsigned long *mmu_addr, size_t *size);
    int free_iova(int id, unsigned long mmu_addr, size_t size);
    static int Free_iova(int id, int fd, unsigned long mmu_addr, size_t size);
    static bool IOMMU_is_enabled(int id);
};

}  // namespace android

#endif  // ANDROID_MEMORY_HEAP_ION_H
