#include "MemoryPooled.h"

#include <random>
#include <unordered_set>

static constexpr bool USE_POOLING = true;
static constexpr bool INDIRECT_ACCESS = false;

struct Empty {};

class ValueHolder
{
public:
    explicit constexpr ValueHolder(int const value) noexcept
        : _value(value)
    {}

    virtual constexpr ~ValueHolder() noexcept = default;

    constexpr int get_value() const noexcept { return _value; }

    static constexpr auto INITIAL_POOL_SIZE = 200000;

private:
    int _value;
};

struct ValueHolderPointerHash
{
    std::uint64_t operator()(std::unique_ptr<ValueHolder> const& value_holder) const
    {
        return std::hash<int>()(value_holder->get_value());
    }
};

class Small final
    : public ValueHolder
    , public std::conditional_t<USE_POOLING, MemoryPooled<Small>, Empty>
{
public:
    explicit constexpr Small(int const value) noexcept
        : ValueHolder(value)
    {}

private:
    std::byte value[1]{};
};

class Medium final
    : public ValueHolder
    , public std::conditional_t<USE_POOLING, MemoryPooled<Medium>, Empty>
{
public:
    explicit constexpr Medium(int const value) noexcept
        : ValueHolder(value)
    {}

private:
    std::byte value[33]{};
};

class Big final
    : public ValueHolder
    , public std::conditional_t<USE_POOLING, MemoryPooled<Big>, Empty>
{
public:
    explicit constexpr Big(int const value) noexcept
        : ValueHolder(value)
    {}

private:
    std::byte value[257]{};
};

std::unique_ptr<ValueHolder> create_random_object(std::mt19937_64& rng)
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
        return std::make_unique<Small>(value);

    case 1:
        return std::make_unique<Medium>(value);

    case 2:
        return std::make_unique<Big>(value);

    default:
        throw std::runtime_error("An unexpected type value was chosen.");
    }
}

int main()
{
    static std::mt19937_64 rng(42);

    std::unordered_set<
        std::unique_ptr<ValueHolder>,
        std::conditional_t<INDIRECT_ACCESS, ValueHolderPointerHash, std::hash<std::unique_ptr<ValueHolder>>>
    > objects;

    for (int i = 0; i < 1000000 * 5; i++)
    {
        static std::uniform_int_distribution<std::size_t> action_distribution(0, 1000000);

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

    std::cout << "Max Small count:" << max_object_count<Small> << std::endl;
    std::cout << "Max Medium count:" << max_object_count<Medium> << std::endl;
    std::cout << "Max Big count:" << max_object_count<Big> << std::endl;

    return 0;
}
