#include "memory.h"
#include "../libc/string.h"

static PhysicalMemoryManager* s_pmm = nullptr;
static KernelHeap* s_heap = nullptr;

PhysicalMemoryManager::PhysicalMemoryManager()
    : m_bitmap(nullptr), m_totalBlocks(0), m_usedBlocks(0), m_bitmapSize(0) {}

PhysicalMemoryManager& PhysicalMemoryManager::Instance() {
    if (!s_pmm) s_pmm = new PhysicalMemoryManager();
    return *s_pmm;
}

void PhysicalMemoryManager::Initialize(uint32_t totalMemoryKB, uint32_t mmapAddress, uint32_t mmapLength) {
    m_totalBlocks = (totalMemoryKB * 1024) / BLOCK_SIZE;
    m_bitmapSize = m_totalBlocks / 32;
    m_bitmap = (uint32_t*)0x100000;
    m_usedBlocks = m_totalBlocks;

    std::memset(m_bitmap, 0xFF, m_bitmapSize * sizeof(uint32_t));

    uint32_t mmapEntries = mmapLength / sizeof(MemoryRegion);
    MemoryRegion* regions = (MemoryRegion*)mmapAddress;

    for (uint32_t i = 0; i < mmapEntries; i++) {
        if (regions[i].type != 1) continue;
        uint64_t base = regions[i].base;
        uint64_t length = regions[i].length;

        for (uint64_t addr = base; addr < base + length; addr += BLOCK_SIZE) {
            uint32_t block = (uint32_t)(addr / BLOCK_SIZE);
            if (block < m_totalBlocks) {
                m_bitmap[block / 32] &= ~(1 << (block % 32));
                m_usedBlocks--;
            }
        }
    }

    for (uint32_t i = 0; i < m_bitmapSize * 32; i++) {
        if (i < m_totalBlocks / 32 * 32) continue;
        m_bitmap[i / 32] |= (1 << (i % 32));
    }
}

void* PhysicalMemoryManager::AllocateBlock() {
    for (uint32_t i = 0; i < m_totalBlocks; i++) {
        if (!(m_bitmap[i / 32] & (1 << (i % 32)))) {
            m_bitmap[i / 32] |= (1 << (i % 32));
            m_usedBlocks++;
            return (void*)(i * BLOCK_SIZE);
        }
    }
    return nullptr;
}

void PhysicalMemoryManager::FreeBlock(void* block) {
    uint32_t addr = (uint32_t)block;
    uint32_t blockNum = addr / BLOCK_SIZE;
    if (m_bitmap[blockNum / 32] & (1 << (blockNum % 32))) {
        m_bitmap[blockNum / 32] &= ~(1 << (blockNum % 32));
        m_usedBlocks--;
    }
}

uint32_t PhysicalMemoryManager::GetTotalBlocks() const {
    return m_totalBlocks;
}

uint32_t PhysicalMemoryManager::GetFreeBlocks() const {
    return m_totalBlocks - m_usedBlocks;
}

// Kernel Heap
KernelHeap::KernelHeap() : m_head(nullptr), m_start(nullptr), m_size(0) {}

KernelHeap& KernelHeap::Instance() {
    if (!s_heap) s_heap = new KernelHeap();
    return *s_heap;
}

void KernelHeap::Initialize(void* start, size_t size) {
    m_start = start;
    m_size = size;
    m_head = (BlockHeader*)start;
    m_head->size = size - sizeof(BlockHeader);
    m_head->free = true;
    m_head->next = nullptr;
}

KernelHeap::BlockHeader* KernelHeap::FindFreeBlock(size_t size) {
    BlockHeader* current = m_head;
    while (current) {
        if (current->free && current->size >= size) return current;
        current = current->next;
    }
    return nullptr;
}

void KernelHeap::SplitBlock(BlockHeader* block, size_t size) {
    if (block->size < size + sizeof(BlockHeader) + 16) return;

    BlockHeader* newBlock = (BlockHeader*)((uint8_t*)block + sizeof(BlockHeader) + size);
    newBlock->size = block->size - size - sizeof(BlockHeader);
    newBlock->free = true;
    newBlock->next = block->next;

    block->size = size;
    block->next = newBlock;
    block->free = false;
}

void* KernelHeap::Allocate(size_t size) {
    if (size == 0) return nullptr;
    size = (size + 15) & ~15;

    BlockHeader* block = FindFreeBlock(size);
    if (!block) return nullptr;

    SplitBlock(block, size);
    block->free = false;
    return (uint8_t*)block + sizeof(BlockHeader);
}

void KernelHeap::Free(void* ptr) {
    if (!ptr) return;
    BlockHeader* block = (BlockHeader*)((uint8_t*)ptr - sizeof(BlockHeader));
    block->free = true;

    BlockHeader* current = m_head;
    while (current) {
        if (current->free && current->next && current->next->free) {
            current->size += sizeof(BlockHeader) + current->next->size;
            current->next = current->next->next;
        } else {
            current = current->next;
        }
    }
}

void* operator new(size_t size) {
    return KernelHeap::Instance().Allocate(size);
}

void* operator new[](size_t size) {
    return KernelHeap::Instance().Allocate(size);
}

void operator delete(void* ptr) {
    KernelHeap::Instance().Free(ptr);
}

void operator delete[](void* ptr) {
    KernelHeap::Instance().Free(ptr);
}

void memory_init() {
    auto& pmm = PhysicalMemoryManager::Instance();
    pmm.Initialize(128 * 1024, 0x8000, 0x1000);

    KernelHeap::Instance().Initialize((void*)0x200000, 0x100000);
}
