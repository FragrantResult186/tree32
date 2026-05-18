/*
 * A C-program for MT19937, with initialization improved 2002/1/26.
 * Coded by Takuji Nishimura and Makoto Matsumoto.
 *
 * Copyright (C) 1997 - 2002, Makoto Matsumoto and Takuji Nishimura,
 * All rights reserved.
 *
 * http://www.math.sci.hiroshima-u.ac.jp/~m-mat/MT/emt.html
 */
#include "mt19937.hpp"

uint32_t MT19937::seed_; 

MT19937::MT19937(uint32_t seed_value) noexcept
{
    setSeed(seed_value);
}

MT19937::MT19937(const std::array<uint32_t, 624> &seed_array) noexcept
{
    setSeed(seed_array);
}

void MT19937::init_element(size_t i) noexcept
{
    uint32_t prev = mt_[i - 1];
    mt_[i] = 0x6c078965UL * (prev ^ (prev >> 30)) + static_cast<uint32_t>(i);
}

void MT19937::setSeed(uint32_t seed_value) noexcept
{
    seed_  = seed_value;
    mt_[0] = seed_value;

    for (size_t i = 1; i <= PERIOD; ++i)
        init_element(i);

    index_fast_ = PERIOD + 1;
    index_      = SIZE;
}

void MT19937::setSeed(const std::array<uint32_t, 624> &seed_array) noexcept
{
    mt_         = seed_array;
    index_fast_ = SIZE;
    index_      = SIZE;
}

void MT19937::lazy_init_one() noexcept
{
    if (index_fast_ >= SIZE) return;
    init_element(index_fast_);
    ++index_fast_;
}

void MT19937::twist(size_t i, size_t next_i, size_t source_idx) noexcept
{
    uint32_t y = (mt_[i] & 0x80000000UL) | (mt_[next_i] & 0x7FFFFFFFUL);
    mt_[i] = mt_[source_idx] ^ (y >> 1) ^ ((y & 1) ? MAGIC : 0);
}

void MT19937::generate_numbers() noexcept
{
    size_t i = 0;
    for (; i < DIFF; ++i)
    {
        twist(i, i + 1, i + PERIOD);
        lazy_init_one();
    }
    for (; i < SIZE - 1; ++i)
    {
        twist(i, i + 1, i - DIFF);
    }
    twist(SIZE - 1, 0, PERIOD - 1); 
    index_ = 0;
}

uint32_t MT19937::temper(uint32_t y) const noexcept
{
    y ^= (y >> 11);
    y ^= (y <<  7) & 0x9d2c5680UL;
    y ^= (y << 15) & 0xefc60000UL;
    y ^= (y >> 18);
    return y;
}

uint32_t MT19937::operator()() noexcept
{
    if (index_ == UNINITIALIZED) {
        for (size_t i = 1; i < SIZE; ++i)
            init_element(i);
        index_fast_ = SIZE;
        index_      = SIZE;
    }

    if (index_ == SIZE)
        generate_numbers();

    return temper(mt_[index_++]);
}

uint32_t MT19937::next() noexcept
{
    return operator()();
}

// ==================== Utility Methods ====================

int MT19937::nextInt()
{
    return static_cast<int>(next() >> 1);
}

int MT19937::nextInt(int n)
{
    if (n <= 0) return 0;
    return static_cast<int>(next() % static_cast<uint32_t>(n));
}

int MT19937::nextInt(int a, int b)
{
    if (a >= b) return a;
    return a + nextInt(b - a);
}

bool MT19937::nextBoolean() noexcept
{
    return (next() & 0x08000000UL) != 0;
}

float MT19937::nextFloat() noexcept
{
    return static_cast<float>(next()) * (1.0f / 4294967296.0f);
}

double MT19937::nextDouble() noexcept
{
    return next() * (1.0 / 4294967296.0);
}

void MT19937::advance(size_t steps) noexcept
{
    for (size_t i = 0; i < steps; ++i) next();
}

void MT19937::fillNext(uint32_t *dst, size_t count) noexcept
{
    if (dst == nullptr) return;
    for (size_t i = 0; i < count; ++i) dst[i] = next();
}

std::array<uint32_t, 624> MT19937::getState() noexcept
{
    while (index_fast_ < SIZE) lazy_init_one();
    return mt_;
}

void MT19937::setState(const std::array<uint32_t, 624> &state) noexcept
{
    mt_         = state;
    index_fast_ = SIZE;
    index_      = SIZE;
}

uint32_t MT19937::getSeed() noexcept
{
    return seed_;
}
