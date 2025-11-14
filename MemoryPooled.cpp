#include "MemoryPooled.h"

#include <random>
#include <unordered_set>

static constexpr bool USE_POOLING = true;
static constexpr bool INDIRECT_ACCESS = false;

template <typename T>
using pointer_t = std::conditional_t<USE_POOLING, MemoryPoolPtr<T>, std::unique_ptr<T>>;

class ValueHolder
{
public:
    explicit constexpr ValueHolder(int const value) noexcept
        : _value(value)
    {}

    virtual constexpr ~ValueHolder() noexcept = default;

    [[nodiscard]]
    constexpr int get_value() const noexcept { return _value; }

    static constexpr auto INITIAL_POOL_SIZE = 170000;

private:
    int _value;
};

template <>
struct is_memory_pool_owner<ValueHolder>
{
    constexpr static auto value = false;
};

struct ValueHolderPointerHash
{
    std::uint64_t operator()(pointer_t<ValueHolder> const& value_holder) const
    {
        return std::hash<int>()(value_holder->get_value());
    }
};

class Small final : public ValueHolder
{
public:
    explicit constexpr Small(int const value) noexcept
        : ValueHolder(value)
    {}

private:
    std::byte value[1]{};
};

class Medium final : public ValueHolder
{
public:
    explicit constexpr Medium(int const value) noexcept
        : ValueHolder(value)
    {}

private:
    std::byte value[33]{};
};

class Big final : public ValueHolder
{
public:
    explicit constexpr Big(int const value) noexcept
        : ValueHolder(value)
    {}

private:
    std::byte value[257]{};
};

template <typename T, typename... Args>
pointer_t<T> make_pointer(Args&&... args)
{
    if constexpr (USE_POOLING)
    {
        return make_memory_pool_ptr<T>(std::forward<Args>(args)...);
    }
    else
    {
        return std::make_unique<T>(std::forward<Args>(args)...);
    }
}

pointer_t<ValueHolder> create_random_object(std::mt19937_64& rng)
{
    static std::uniform_int_distribution value_distribution(
        std::numeric_limits<std::size_t>::min(),
        std::numeric_limits<std::size_t>::max()
    );
    static std::uniform_int_distribution type_distribution(0, 2);

    auto const value = value_distribution(rng);

    switch (type_distribution(rng))
    {
    case 0:
        return make_pointer<Small>(value);

    case 1:
        return make_pointer<Medium>(value);

    case 2:
        return make_pointer<Big>(value);

    default:
        throw std::runtime_error("An unexpected type value was chosen.");
    }
}

int main()
{
    static std::mt19937_64 rng(42); // NOLINT(*-msc51-cpp)

    std::unordered_set<
        pointer_t<ValueHolder>,
        std::conditional_t<INDIRECT_ACCESS, ValueHolderPointerHash, std::hash<pointer_t<ValueHolder>>>
    > objects;

    for (int i = 0; i < 1000000 * 5; i++)
    {
        static std::uniform_int_distribution<std::size_t> action_distribution(0, ValueHolder::INITIAL_POOL_SIZE);

        if (auto const action_value = action_distribution(rng);
            action_value < objects.size())
        {
            objects.erase(objects.begin());
        }
        else
        {
            objects.insert(create_random_object(rng));
        }
    }

    return 0;
}
