#ifndef MEMORYPROFILER_MYCLASS_H
#define MEMORYPROFILER_MYCLASS_H

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <memory>
#include <vector>

template <typename>
class MemoryPooled
{
public:
    void* operator new(std::size_t size);

    void* operator new[](std::size_t size);

    void operator delete(void* p) noexcept;

    void operator delete[](void* p) noexcept;

private:
    inline static std::vector<std::byte> _memory_pool;
    inline static std::vector<void*> _free_list;
};

template <typename T>
void* MemoryPooled<T>::operator new(std::size_t const size)
{
    if (_memory_pool.empty())
    {
        _memory_pool.resize(T::MAX_OBJECTS * sizeof(T));

        for (std::size_t i = 0; i < T::MAX_OBJECTS; i++)
        {
            _free_list.push_back(_memory_pool.data() + i * sizeof(T));
        }
    }

    std::cout << "MyClass::operator new(" << size << ")" << std::endl;

    if (_free_list.empty())
    {
        throw std::bad_alloc();
    }

    auto const object_slot = _free_list.back();
    _free_list.pop_back();

    std::cout << "\treturning " << object_slot << std::endl;
    return object_slot;
}

template <typename T>
void* MemoryPooled<T>::operator new[](std::size_t const size)
{
    std::cout << "MyClass::operator new[](" << size << ")" << std::endl;

    auto p = malloc(size);
    if (p == nullptr)
    {
        throw std::bad_alloc();
    }

    return p;
}

template <typename T>
void MemoryPooled<T>::operator delete(void* const p) noexcept
{
    std::cout << "MyClass::operator delete(" << p << ")" << std::endl;

    _free_list.push_back(p);

    // std::cout << "\tfreed object at index " << object_idx << std::endl;
}

template <typename T>
void MemoryPooled<T>::operator delete[](void* const p) noexcept
{
    std::cout << "MyClass::operator delete[](" << p << ")" << std::endl;

    free(p);
}

class MyClass : public MemoryPooled<MyClass>
{
public:
    MyClass() noexcept {}

    explicit MyClass(
        std::uint32_t const id
    ) noexcept
        : _id(id)
    {}

    std::uint32_t get_id() const noexcept { return _id; }

private:
    friend MemoryPooled;

    static constexpr auto MAX_OBJECTS = 256;

    std::uint32_t _id = 0;
};

#endif //MEMORYPROFILER_MYCLASS_H
