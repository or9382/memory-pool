#ifndef MEMORYPROFILER_MYCLASS_H
#define MEMORYPROFILER_MYCLASS_H

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <memory>
#include <optional>
#include <vector>

template <typename T>
class MemoryPooled
{
public:
    void* operator new(std::size_t size);

    void* operator new[](std::size_t size);

    void operator delete(void* p) noexcept;

    void operator delete[](void* p) noexcept;

private:
    static consteval auto get_aligned_size()
    {
        if (sizeof(T) % alignof(T) == 0)
        {
            return sizeof(T);
        }
        else
        {
            return (sizeof(T) / alignof(T) + 1) * alignof(T);
        }
    }

    static std::vector<std::byte>& _get_memory_pool()
    {
        static std::vector<std::byte> memory_pool(T::INITIAL_POOL_SIZE * get_aligned_size());

        return memory_pool;
    }

    static constexpr std::vector<void*> _init_free_list()
    {
        std::vector<void*> free_list;

        free_list.reserve(T::INITIAL_POOL_SIZE);
        for (std::size_t i = 0; i < T::INITIAL_POOL_SIZE; i++)
        {
            free_list.push_back(_get_memory_pool().data() + i * get_aligned_size());
        }

        return free_list;
    }

    static std::vector<void*>& _get_free_list()
    {
        static auto free_list = _init_free_list();

        return free_list;
    }
};

template <typename T>
std::size_t object_count = 0;

template <typename T>
std::size_t max_object_count = 0;

template <typename T>
void* MemoryPooled<T>::operator new(std::size_t const)
{
    if (_get_free_list().empty())
    {
        // TODO: resize the pool
        throw std::bad_alloc();
    }

    auto const object_slot = _get_free_list().back();
    _get_free_list().pop_back();

    /* TODO: remove */ ++object_count<T>;
    /* TODO: remove */ max_object_count<T> = std::max(object_count<T>, max_object_count<T>);

    return object_slot;
}

template <typename T>
void MemoryPooled<T>::operator delete(void* const p) noexcept
{
    _get_free_list().push_back(p);

    /* TODO: remove */ --object_count<T>;
}

#endif //MEMORYPROFILER_MYCLASS_H
