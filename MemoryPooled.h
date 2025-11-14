#ifndef MEMORYPROFILER_MYCLASS_H
#define MEMORYPROFILER_MYCLASS_H

#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <type_traits>
#include <vector>

class OffsetPointer
{
public:
    constexpr OffsetPointer(std::nullptr_t = nullptr) noexcept {}

    constexpr OffsetPointer(std::size_t const offset) noexcept
        : _offset(offset)
    {}

    constexpr operator std::size_t() const noexcept { return _offset; }

    constexpr explicit operator bool() const noexcept { return _offset != std::numeric_limits<std::size_t>::max(); }

    constexpr bool operator==(OffsetPointer const& rhs) const noexcept = default;
    constexpr bool operator!=(OffsetPointer const& rhs) const noexcept = default;

private:
    std::size_t _offset = std::numeric_limits<std::size_t>::max();
};

class MemoryPool
{
public:
    constexpr MemoryPool(
        std::size_t const memory_size,
        std::size_t const granularity
    )
        : _memory(std::make_unique<std::byte[]>(memory_size))
        , _memory_size(memory_size)
        , _granularity(granularity)
        , _free_list(_init_free_list(memory_size, granularity))
    {}

    [[nodiscard]]
    constexpr std::byte* get_memory() const noexcept { return _memory.get(); }

    [[nodiscard]]
    constexpr std::size_t get_memory_size() const noexcept { return _memory_size; }

    [[nodiscard]]
    constexpr std::vector<std::size_t>& get_free_list() noexcept { return _free_list; }

    void extend(std::size_t const new_size)
    {
        auto const old_object_count = _memory_size / _granularity;
        auto const new_object_count = new_size / _granularity;

        _memory_size = new_size;
        _memory = std::make_unique<std::byte[]>(new_size);

        _free_list.reserve(new_object_count);
        for (std::size_t i = old_object_count; i < new_object_count; i++)
        {
            _free_list.push_back(i * _granularity);
        }
    }

    /* TODO: Remove */ std::size_t object_count = 0;
    /* TODO: Remove */ std::size_t max_object_count = 0;

    ~MemoryPool() noexcept
    {
        std::cout << max_object_count << std::endl;
    }

private:
    constexpr static std::vector<std::size_t> _init_free_list(
        std::size_t const memory_size,
        std::size_t const granularity
    )
    {
        std::vector<std::size_t> free_list;

        free_list.reserve(memory_size / granularity);
        for (std::size_t i = 0; i < memory_size / granularity; i++)
        {
            free_list.push_back(i * granularity);
        }

        return free_list;
    }

    std::unique_ptr<std::byte[]> _memory;
    std::size_t _memory_size;
    std::size_t _granularity;
    std::vector<std::size_t> _free_list;
};

class MemoryPoolDeleter
{
public:
    using pointer = OffsetPointer;

    constexpr explicit MemoryPoolDeleter(MemoryPool& memory_pool) noexcept
        : _memory_pool(&memory_pool)
    {}

    constexpr void swap(MemoryPoolDeleter& rhs) noexcept
    {
        using std::swap;

        swap(_memory_pool, rhs._memory_pool);
    }

    constexpr void operator()(pointer const offset) const noexcept
    {
        _memory_pool->get_free_list().push_back(offset);
        // TODO: Call Destructor

        /* TODO: Remove */ _memory_pool->object_count--;
    }

    [[nodiscard]]
    constexpr MemoryPool& get_memory_pool() const noexcept
    {
        return *_memory_pool;
    }

private:
    MemoryPool* _memory_pool;
};

template <typename T>
class MemoryPoolPtr
{
public:
    // ReSharper disable once CppNonExplicitConvertingConstructor
    constexpr MemoryPoolPtr(std::nullptr_t = nullptr) noexcept
        : _auto_free(nullptr, MemoryPoolDeleter(_get_memory_pool()))
    {}

    constexpr MemoryPoolPtr& operator=(std::nullptr_t) noexcept
    {
        MemoryPoolPtr temp;
        swap(temp);

        return *this;
    }

    // ReSharper disable once CppNonExplicitConvertingConstructor
    template <typename U> requires std::is_convertible_v<U*, T*>
    constexpr MemoryPoolPtr(MemoryPoolPtr<U>&& rhs) noexcept
        : _auto_free(std::move(rhs._auto_free))
    {}

    template <typename U> requires std::is_convertible_v<U*, T*>
    constexpr MemoryPoolPtr& operator=(MemoryPoolPtr<U>&& rhs) noexcept
    {
        _auto_free = std::move(rhs._auto_free);

        return *this;
    }

    constexpr void swap(MemoryPoolPtr& rhs) noexcept
    {
        using std::swap;

        swap(_auto_free, rhs._auto_free);
    }

    [[nodiscard]]
    constexpr T* get() const noexcept
    {
        return static_cast<T*>(static_cast<void*>(
            _auto_free.get_deleter().get_memory_pool().get_memory() + _auto_free.get()
        ));
    }

    constexpr explicit operator bool() const noexcept
    {
        return get() != nullptr;
    }

    template <typename U>
    constexpr friend bool operator==(MemoryPoolPtr const& lhs, MemoryPoolPtr<U> const& rhs) noexcept
    {
        return lhs.get() == rhs.get();
    }

    template <typename U>
    constexpr friend bool operator!=(MemoryPoolPtr const& lhs, MemoryPoolPtr<U> const& rhs) noexcept
    {
        return lhs != rhs;
    }

    template <typename U>
    constexpr friend bool operator<(MemoryPoolPtr const& lhs, MemoryPoolPtr<U> const& rhs) noexcept
    {
        return lhs.get() < rhs.get();
    }

    template <typename U>
    constexpr friend bool operator>(MemoryPoolPtr const& lhs, MemoryPoolPtr<U> const& rhs) noexcept
    {
        return rhs < lhs;
    }

    template <typename U>
    constexpr friend bool operator<=(MemoryPoolPtr const& lhs, MemoryPoolPtr<U> const& rhs) noexcept
    {
        return !(lhs > rhs);
    }

    template <typename U>
    constexpr friend bool operator>=(MemoryPoolPtr const& lhs, MemoryPoolPtr<U> const& rhs) noexcept
    {
        return rhs <= lhs;
    }

    template <typename U> requires std::three_way_comparable<T*, U*>
    constexpr friend std::compare_three_way_result_t<T*, U*> operator<=>(MemoryPoolPtr const& lhs, MemoryPoolPtr<U> const& rhs) noexcept
    {
        return lhs.get() <=> rhs.get();
    }

    constexpr std::add_lvalue_reference_t<T> operator*() const noexcept(noexcept(*std::declval<T*>()))
    {
        return *get();
    }

    constexpr T* operator->() const noexcept
    {
        return get();
    }

private:
    template <typename U>
    friend class MemoryPoolPtr;

    static consteval std::size_t get_aligned_size();

    static MemoryPool& _get_memory_pool();

    constexpr explicit MemoryPoolPtr(std::size_t const index) noexcept
        : _auto_free(index, MemoryPoolDeleter(_get_memory_pool()))
    {}

    template <typename U, typename... Args>
    constexpr friend MemoryPoolPtr<U> make_memory_pool_ptr(Args&&... args);

    std::unique_ptr<void, MemoryPoolDeleter> _auto_free;
};

template <typename T>
struct std::hash<MemoryPoolPtr<T>>
{
    constexpr auto operator()(MemoryPoolPtr<T> const& rhs) const noexcept
    {
        return std::hash<T*>()(rhs.get());
    }
};

template <typename>
struct is_memory_pool_owner
{
    constexpr static auto value = true;
};

template <typename T>
constexpr static auto is_memory_pool_owner_v = is_memory_pool_owner<T>::value;

template <typename T>
consteval std::size_t MemoryPoolPtr<T>::get_aligned_size()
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

template <typename T>
MemoryPool& MemoryPoolPtr<T>::_get_memory_pool()
{
    std::size_t initial_pool_size;
    if constexpr (is_memory_pool_owner_v<T>)
    {
        initial_pool_size = T::INITIAL_POOL_SIZE;
    }
    else
    {
        initial_pool_size = 0;
    }

    static MemoryPool memory_pool{
        initial_pool_size * get_aligned_size(),
        get_aligned_size()
    };

    return memory_pool;
}

// TODO: make exception safe
template <typename U, typename... Args>
constexpr MemoryPoolPtr<U> make_memory_pool_ptr(Args&&... args)
{
    static_assert(is_memory_pool_owner_v<U>, "Cannot create a memory pool pointer of a type without a memory pool");

    if (MemoryPoolPtr<U>::_get_memory_pool().get_free_list().empty())
    {
        MemoryPoolPtr<U>::_get_memory_pool().extend(MemoryPoolPtr<U>::_get_memory_pool().get_memory_size() * 2);
    }

    auto const object_offset = MemoryPoolPtr<U>::_get_memory_pool().get_free_list().back();

    new (MemoryPoolPtr<U>::_get_memory_pool().get_memory() + object_offset) U(std::forward<Args>(args)...);

    MemoryPoolPtr<U>::_get_memory_pool().get_free_list().pop_back();

    /* TODO: Remove */ MemoryPoolPtr<U>::_get_memory_pool().object_count++;
    if (MemoryPoolPtr<U>::_get_memory_pool().object_count > MemoryPoolPtr<U>::_get_memory_pool().max_object_count)
    {
        /* TODO: Remove */ MemoryPoolPtr<U>::_get_memory_pool().max_object_count++;
    }

    return MemoryPoolPtr<U>(object_offset);
}

#endif //MEMORYPROFILER_MYCLASS_H
