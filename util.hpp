#pragma once

#include "mt19937.hpp"
#include <cstdint>

struct BPos;
struct CPos;

struct BPos
{
    int x, y, z;

    constexpr BPos(int x_ = 0, int y_ = 0, int z_ = 0)
        : x(x_), y(y_), z(z_)
    {}

    constexpr CPos toCPos() const;

    constexpr bool operator==(const BPos &o) const
    {
        return x == o.x && z == o.z;
    }
};

struct CPos
{
    int x, z;

    constexpr CPos(int x_ = 0, int z_ = 0)
        : x(x_), z(z_)
    {}

    constexpr BPos toBPos() const;

    constexpr bool operator==(const CPos &o) const
    {
        return x == o.x && z == o.z;
    }
};

constexpr CPos BPos::toCPos() const
{
    return CPos(x >> 4, z >> 4);
}

constexpr BPos CPos::toBPos() const
{
    return BPos(x << 4, 0, z << 4);
}

enum class Version : uint32_t
{
    v1_13_0   = 113000,
    v1_14_0   = 114000,
    v1_16_0   = 116000,
    v1_17_0   = 117000,
    v1_18_0   = 118000,
    v1_19_0   = 119000,
    v1_20_0   = 120000,
    v1_21_0   = 121000,
    v1_21_2   = 121002,
    v1_21_40  = 121040,
    v1_21_51  = 121051,
    v1_21_60  = 121060,
    v1_21_62  = 121062,
    v1_21_70  = 121070,
    v1_21_91  = 121091,
    v1_21_111 = 121111,
    v1_21_120 = 121120,
    v1_21_130 = 121130,
};

constexpr std::uint32_t versionValue(Version version)
{
    return static_cast<std::uint32_t>(version);
}

constexpr bool operator<=(Version a, Version b) { return versionValue(a) <= versionValue(b); }
constexpr bool operator>=(Version a, Version b) { return versionValue(a) >= versionValue(b); }
constexpr bool operator< (Version a, Version b) { return versionValue(a) <  versionValue(b); }
constexpr bool operator> (Version a, Version b) { return versionValue(a) >  versionValue(b); }
constexpr bool operator==(Version a, Version b) { return versionValue(a) == versionValue(b); }

enum class Biome : uint32_t
{
    FOREST,
    FLOWER_FOREST,
    BIRCH_FOREST,
    BIRCH_FOREST_MUTATED,
    TAIGA,
    SNOWY_TAIGA,
    MEGA_TAIGA,
    DARK_FOREST,
    GROVE,
    SAVANNA,
    EXTREME_HILLS_PLUS_TREES,
    PLAINS,
    SUNFLOWER_PLAINS,
    ICE_PLAINS,
    JUNGLE,
    MESA_PLATEAU_STONE,
    // 1.20
    CHERRY_GROVE,
};

enum class Types : uint32_t
{
    OAK,
    BIRCH,
    SUPER_BIRCH,
    FANCY_OAK,
    SPRUCE,
    PINE,
    ACACIA,
    JUNGLE,
    JUNGLE_BUSH,
    MEGA_JUNGLE,
    MEGA_SPRUCE,
    // 1.20
    CHERRY,
};

namespace SeedUtil
{
    inline uint32_t getPopulaionSeed(uint32_t seed, int cx, int cz, MT19937 &random)
    {
        random.setSeed(seed);
        int32_t a = random.nextInt() | 1;
        int32_t b = random.nextInt() | 1;
        return (cx * a + cz * b) ^ seed;
    }

    inline uint32_t getDecorationSeed(uint32_t populationSeed, uint32_t salt)
    {
        return (salt + (populationSeed << 6) + (populationSeed >> 2) + 0x9e3779b9U) ^ populationSeed;
    }

    inline uint32_t getBiomeSalt(Version version, Biome biome)
    {
        bool isOld = version < Version::v1_21_2;
        switch (biome)
        {
        case Biome::FOREST:                   return isOld ? 1252578407 :  950578814;
        case Biome::FLOWER_FOREST:            return isOld ? 3224053725 : 3918596934;
        case Biome::BIRCH_FOREST:             return isOld ? 1715764318 : 1402234087;
        case Biome::BIRCH_FOREST_MUTATED:     return isOld ?  905040449 : 3859759380;
        case Biome::TAIGA:                    return isOld ? 3007966408 :  941134635;
        case Biome::SNOWY_TAIGA:              return isOld ? 3007966408 :  941134635;
        case Biome::MEGA_TAIGA:               return isOld ? 2822246729 :  396232936;
        case Biome::DARK_FOREST:              return isOld ? 2042066867 : 2310265232;
        case Biome::GROVE:                    return isOld ? 1252578407 :  950578814;
        case Biome::SAVANNA:                  return isOld ? 1981121442 : 4227348057;
        case Biome::EXTREME_HILLS_PLUS_TREES: return isOld ? 2539167158 : 3611854935;
        case Biome::PLAINS:                   return isOld ? 2436803491 : 2087843378;
        case Biome::SUNFLOWER_PLAINS:         return isOld ? 2436803491 : 2087843378;
        case Biome::ICE_PLAINS:               return isOld ?  772916719 : 2053231556;
        case Biome::JUNGLE:                   return isOld ? 3761172759 : 1997992150;
        case Biome::MESA_PLATEAU_STONE:       return isOld ?  643275015 : 2784362778;
        case Biome::CHERRY_GROVE:             return                      1398551896;
        default: return 0;
        }
    }
}

using namespace SeedUtil;
