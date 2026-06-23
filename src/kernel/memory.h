#pragma once
#include "../libc/types.h"

struct MemoryRegion {
    uint64_t base;
    uint64_t length;
    uint32_t type;
    uint32_t acpi;
} __attribute__((packed));

class PhysicalMemoryManager {
public:
    static PhysicalMemoryManager& Instance();

    void Initialize(uint32_t totalMemoryKB, uint32_t mmapAddress, uint32_t mmapLength);
    void* AllocateBlock();
    void FreeBlock(void* block);
    uint32_t GetTotalBlocks() const;
    uint32_t GetFreeBlocks() const;

private:
    PhysicalMemoryManager();

    static constexpr uint32_t BLOCK_SIZE = 4096;
    uint32_t* m_bitmap;
    uint32_t  m_totalBlocks;
    uint32_t  m_usedBlocks;
    uint32_t  m_bitmapSize;
};

class KernelHeap {
public:
    static KernelHeap& Instance();

    void Initialize(void* start, size_t size);
    void* Allocate(size_t size);
    void  Free(void* ptr);

private:
    KernelHeap();

    struct BlockHeader {
        size_t size;
        bool   free;
        BlockHeader* next;
    };

    BlockHeader* m_head;
    void* m_start;
    size_t m_size;

    BlockHeader* FindFreeBlock(size_t size);
    void SplitBlock(BlockHeader* block, size_t size);
};

void* operator new(size_t size);
void* operator new[](size_t size);
void operator delete(void* ptr);
void operator delete[](void* ptr);

void memory_init();
