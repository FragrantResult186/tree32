#ifndef MT19937_HPP_
#define MT19937_HPP_

#include <cstdint>
#include <cstddef>
#include <vector>
#include <array>

class MT19937
{
public:
    using tree_type = uint32_t;

    explicit MT19937(uint32_t seed = 5489U) noexcept;
    explicit MT19937(const std::array<uint32_t, 624> &seed_array) noexcept;

    void setSeed(uint32_t seed_value) noexcept;
    void setSeed(const std::array<uint32_t, 624> &seed_array) noexcept;

    uint32_t operator()() noexcept;
    uint32_t next() noexcept;

    int nextInt();
    int nextInt(int n);
    int nextInt(int a, int b);
    bool nextBoolean() noexcept;
    float nextFloat() noexcept;
    double nextDouble() noexcept;

    void advance(size_t steps) noexcept;
    void fillNext(uint32_t *dst, size_t count) noexcept;

    std::array<uint32_t, 624> getState() noexcept;
    void setState(const std::array<uint32_t, 624> &state) noexcept;

    static uint32_t getSeed() noexcept;

private:
    void generate_numbers() noexcept;
    void lazy_init_one() noexcept;
    void init_element(size_t i) noexcept; // mt_[i] = f(mt_[i-1], i)
    void twist(size_t i, size_t next_i, size_t source_idx) noexcept;
    uint32_t temper(uint32_t y) const noexcept;

    static constexpr size_t SIZE = 624;
    static constexpr size_t PERIOD = 397;
    static constexpr size_t DIFF = SIZE - PERIOD;
    static constexpr uint32_t MAGIC = 0x9908b0dfUL;

    static constexpr size_t UNINITIALIZED = SIZE + 1;

    std::array<uint32_t, SIZE> mt_{};
    size_t index_ = UNINITIALIZED;
    size_t index_fast_ = SIZE;

    static uint32_t seed_;
};

#endif // MT19937_HPP_
