#include "MemoryResource.h"
#include <new>
#include <algorithm>

bool MR_LOG_ENABLED = true;

// Выделение памяти: попытаться переиспользовать точный (size, alignment),
// иначе вызвать operator new с выравниванием
void* CustomMemoryResource::do_allocate(size_t bytes, size_t alignment)
{
    auto key = std::make_pair(bytes, alignment);
    auto it = free_blocks.find(key);
    if (it != free_blocks.end() && !it->second.empty()) {
        void* ptr = it->second.back();
        it->second.pop_back();

        allocated_blocks[ptr] = BlockInfo{bytes, alignment};

        if (MR_LOG_ENABLED)
            std::cout << "[MR] reuse block: " << ptr << "  size=" << bytes << " align=" << alignment << " bytes\n";

        return ptr;
    }

    // нет свободного блока: выделяем новый (с выравниванием)
    void* ptr = ::operator new(bytes, std::align_val_t(alignment));
    allocated_blocks[ptr] = BlockInfo{bytes, alignment};

    if (MR_LOG_ENABLED)
        std::cout << "[MR] allocate new: " << ptr << "  size=" << bytes << " align=" << alignment << " bytes\n";
    
    return ptr;
}

// Освобождение памяти: переместить блок из allocated_blocks -> free_blocks
void CustomMemoryResource::do_deallocate(void* ptr, size_t bytes, size_t alignment)
{
    auto it = allocated_blocks.find(ptr);
    if (it == allocated_blocks.end()) {
        throw std::logic_error("Attempt to deallocate a non-allocated block");
    }

    BlockInfo info = it->second;
    if (info.size != bytes || info.alignment != alignment) {
        std::cerr << "[MR] warning: deallocate called with (bytes=" << bytes
                  << ", align=" << alignment << ") but recorded (size=" << info.size
                  << ", align=" << info.alignment << "). Using recorded values.\n";
    }

    if (MR_LOG_ENABLED)
        std::cout << "[MR] deallocate (move to free): " << ptr 
              << "  size=" << info.size << " align=" << info.alignment << " bytes\n";

    allocated_blocks.erase(it);
    auto key = std::make_pair(info.size, info.alignment);
    free_blocks[key].push_back(ptr);
}

bool CustomMemoryResource::do_is_equal(const std::pmr::memory_resource& other) const noexcept
{
    return this == &other;
}

CustomMemoryResource::~CustomMemoryResource() {
    if (MR_LOG_ENABLED)
        std::cout << "[MR] CLEANUP\n";

    for (auto &entry : allocated_blocks) {
        void* ptr = entry.first;
        BlockInfo info = entry.second;
        if (MR_LOG_ENABLED)
            std::cout << "   delete active: " << ptr 
                  << "  size=" << info.size << " align=" << info.alignment << " bytes\n";

        ::operator delete(ptr, std::align_val_t(info.alignment));
    }
    allocated_blocks.clear();

    for (auto &kv : free_blocks) {
        size_t size = kv.first.first;
        size_t alignment = kv.first.second;
        auto &vec = kv.second;
        for (void* ptr : vec) {
            if (MR_LOG_ENABLED)
                std::cout << "   delete free:   " << ptr 
                      << "  size=" << size << " align=" << alignment << " bytes\n";
                      
            ::operator delete(ptr, std::align_val_t(alignment));
        }
    }
    free_blocks.clear();
}
