#include "cracker.hpp"

#include <algorithm>
#include <bit>
#include <cstdint>
#include <functional>
#include <string>

namespace TreeSim
{
    using Callback = std::function<void(SpanRandom &, Tree &)>;
    using ConstraintMask = unsigned int;

    constexpr int kTopLeafCalls = 4;
    constexpr int k_tall_grass_feature = 23 * 6;
    constexpr int k_forest_feature_v12140 = 161;
    constexpr int k_scatter_tall_grass_feature = 32 * 6;
    constexpr int k_scatter_leaf_litter_feature = 96 * 6;

    static float biomeBaseTreeCount(Biome biome);

    static int countBits(int value)
    {
        return std::popcount(static_cast<unsigned int>(value));
    }

    static bool isBiomeSupported(Version version, Biome biome)
    {
        switch (biome)
        {
        case Biome::CHERRY_GROVE: return version >= Version::v1_20_0;
        default: return true;
        }
    }

    static bool isTreeSupported(Biome biome, Types type)
    {
        switch (biome)
        {
        case Biome::FOREST:
        case Biome::FLOWER_FOREST:
            return type == Types::BIRCH ||
                   type == Types::FANCY_OAK ||
                   type == Types::OAK;

        case Biome::TAIGA:
        case Biome::SNOWY_TAIGA:
        case Biome::GROVE:
            return type == Types::PINE ||
                   type == Types::SPRUCE;

        case Biome::MEGA_TAIGA:
            return type == Types::MEGA_SPRUCE ||
                   type == Types::PINE ||
                   type == Types::SPRUCE;

        case Biome::SAVANNA:
        case Biome::EXTREME_HILLS_PLUS_TREES:
            return type == Types::OAK ||
                   type == Types::ACACIA;

        case Biome::BIRCH_FOREST:
            return type == Types::BIRCH;

        case Biome::BIRCH_FOREST_MUTATED:
            return type == Types::BIRCH ||
                   type == Types::SUPER_BIRCH ||
                   type == Types::BIRCH;

        case Biome::PLAINS:
        case Biome::SUNFLOWER_PLAINS:
            return type == Types::FANCY_OAK ||
                   type == Types::OAK;

        case Biome::ICE_PLAINS:
            return type == Types::SPRUCE;

        case Biome::CHERRY_GROVE:
            return type == Types::CHERRY;

        default:
            return false;
        }
    }

    static void consumeTreeDecorations(Version version, Biome biome, SpanRandom &random)
    {
        if (version >= Version::v1_21_70)
        {
            if (biome == Biome::FOREST)
            {
                random.advance(k_scatter_tall_grass_feature);
                random.advance(k_scatter_leaf_litter_feature);
            }
            return;
        }

        if (version >= Version::v1_21_60 && version <= Version::v1_21_62)
            return;

        if (version >= Version::v1_21_40 && version <= Version::v1_21_51)
        {
            if (biome == Biome::FOREST)
                random.advance(k_forest_feature_v12140);
            return;
        }

        random.advance(k_tall_grass_feature);
    }

    static int maxDecorationCalls(Version version, Biome biome)
    {
        if (version >= Version::v1_21_70)
        {
            switch (biome)
            {
            case Biome::FOREST: return k_scatter_tall_grass_feature + k_scatter_leaf_litter_feature;
            default:            return 0;
            }
        }
        else if (version >= Version::v1_21_60)
        {
            return 0;
        }
        else if (version >= Version::v1_21_40)
        {
            switch (biome)
            {
            case Biome::FOREST: return k_forest_feature_v12140;
            default:            return 0;
            }
        }
        else
        {
            return k_tall_grass_feature;
        }
    }

    static int maxTreeCount(Biome biome)
    {
        const float base = biomeBaseTreeCount(biome);
        if (base >= 10.0f) return 12; // 10 + 2
        if (base >= 1.0f) return 3; // 1 + 2
        return 1;
    }

    static int maxTreeSelectionCalls(Biome biome)
    {
        switch (biome)
        {
        case Biome::FOREST:
        case Biome::FLOWER_FOREST:
        case Biome::BIRCH_FOREST_MUTATED:
            return 2;

        case Biome::MEGA_TAIGA:
            return 3;

        case Biome::TAIGA:
        case Biome::SNOWY_TAIGA:
        case Biome::GROVE:
        case Biome::SAVANNA:
        case Biome::EXTREME_HILLS_PLUS_TREES:
        case Biome::PLAINS:
        case Biome::SUNFLOWER_PLAINS:
            return 1;

        case Biome::BIRCH_FOREST:
        case Biome::ICE_PLAINS:
        case Biome::DARK_FOREST:
        case Biome::JUNGLE:
        case Biome::MESA_PLATEAU_STONE:
        case Biome::CHERRY_GROVE:
        default:
            return 0;
        }
    }

    static int maxTypeCalls(Version version, Biome biome, Types type)
    {
        const int decorationCalls = maxDecorationCalls(version, biome);

        switch (type)
        {
        case Types::OAK:
            if (version >= Version::v1_17_0)
                return 27 + decorationCalls;
            return 43 + decorationCalls;

        case Types::BIRCH:
            return 18 + decorationCalls;

        case Types::SUPER_BIRCH:
            return 31 + decorationCalls;

        case Types::FANCY_OAK:
            return 33 + decorationCalls;

        case Types::SPRUCE:
            if (version >= Version::v1_21_2)
                return 39 + decorationCalls;
            return 43 + decorationCalls;

        case Types::PINE:
            return 3 + decorationCalls;

        case Types::ACACIA:
            return 8 + decorationCalls;

        case Types::CHERRY:
            return 2;

        default:
            return 43 + decorationCalls;
        }
    }

    static int maxTreeBodyCalls(Version version, Biome biome)
    {
        switch (biome)
        {
        case Biome::FOREST:
        case Biome::FLOWER_FOREST:
            return std::max({
                maxTypeCalls(version, biome, Types::OAK),
                maxTypeCalls(version, biome, Types::BIRCH),
                maxTypeCalls(version, biome, Types::FANCY_OAK),
            });

        case Biome::TAIGA:
        case Biome::SNOWY_TAIGA:
        case Biome::GROVE:
            return std::max({
                maxTypeCalls(version, biome, Types::SPRUCE),
                maxTypeCalls(version, biome, Types::PINE),
            });

        case Biome::MEGA_TAIGA:
            return std::max({
                maxTypeCalls(version, biome, Types::SPRUCE),
                maxTypeCalls(version, biome, Types::PINE),
                maxTypeCalls(version, biome, Types::MEGA_SPRUCE),
            });

        case Biome::SAVANNA:
        case Biome::EXTREME_HILLS_PLUS_TREES:
            return std::max({
                maxTypeCalls(version, biome, Types::OAK),
                maxTypeCalls(version, biome, Types::ACACIA),
            });

        case Biome::BIRCH_FOREST:
            return maxTypeCalls(version, biome, Types::BIRCH);

        case Biome::BIRCH_FOREST_MUTATED:
            return std::max({
                maxTypeCalls(version, biome, Types::BIRCH),
                maxTypeCalls(version, biome, Types::SUPER_BIRCH),
            });

        case Biome::PLAINS:
        case Biome::SUNFLOWER_PLAINS:
            return std::max({
                maxTypeCalls(version, biome, Types::OAK),
                maxTypeCalls(version, biome, Types::FANCY_OAK),
            });

        case Biome::ICE_PLAINS:
            return maxTypeCalls(version, biome, Types::SPRUCE);

        case Biome::DARK_FOREST:
        case Biome::JUNGLE:
        case Biome::MESA_PLATEAU_STONE:
        case Biome::CHERRY_GROVE:
        default:
            return maxTypeCalls(version, biome, Types::OAK);
        }
    }

    static int maxTreeCallSpan(Version version, Biome biome)
    {
        return 2 + maxTreeSelectionCalls(biome) + maxTreeBodyCalls(version, biome);
    }

    static int maxCallsFor(Version version, Biome biome)
    {
        return 2 + maxTreeCount(biome) * maxTreeCallSpan(version, biome);
    }

    template <typename TreeT>
    static void placeVines(TreeT &tree, SpanRandom &random)
    {
        if (!tree.vine)
            return;
        random.advance(tree.height * 4);
        // for (int y = 0; y < tree.height; ++y) {
        //     for (int d = 0; d < 4; ++d) {
        //         random.advance(1);
        //     }
        // }
    }

    template <typename TreeT>
    static void placeCornerLeaves(TreeT &tree, SpanRandom &random)
    {
        tree.leaves = 0;
        for (int i = 0; i < 12; ++i) {
            tree.leaves |= random.nextInt(2) << i;
        }
    }

    template <typename TreeT>
    static bool hasBeehive(TreeT &tree, SpanRandom &random)
    {
        return random.nextFloat() < 0.035f;
    }

    template <typename TreeT>
    static bool hasVines(TreeT &tree, SpanRandom &random)
    {
        return tree.fallen || random.nextInt(12) == 0;
    }

    template <typename TreeT>
    static bool isFallen(TreeT &tree, SpanRandom &random)
    {
        return random.nextInt(80) == 0;
    }

    template <typename TreeT>
    static void prepareSpawn(TreeT &tree, SpanRandom &random, const Callback &callback)
    {
        tree.generated = false;

        SpanRandom preview = random;
        if constexpr (requires(const TreeT &t) { t.fallen; t.vine; t.height; })
        {
            if (tree.fallen)
                placeVines(tree, preview);
        }

        callback(preview, tree);
        tree.generated = true;
    }

    template <typename TreeT>
    static void placeFallenTrunk(TreeT &tree, SpanRandom &random, const Callback &callback)
    {
        tree.height = 1;
        const int direction = random.nextInt(4);
        const int trunkLength = tree.height - 2;
        const int offset = random.nextInt(2) + 2;
        prepareSpawn(tree, random, callback);

        // place mushrooms
        for (int i = 0; i < trunkLength; ++i) {
            if (random.nextInt(10) == 0)
                random.advance(1); // color
        }

        placeVines(tree, random);
    }

    static Types getRandomTreeType(Biome biome, SpanRandom &random)
    {
        switch (biome)
        {
        case Biome::FOREST:
        case Biome::FLOWER_FOREST:
            if (random.nextInt(5) == 0)
                return Types::BIRCH;
            if (random.nextInt(10) == 0)
                return Types::FANCY_OAK;
            return Types::OAK;

        case Biome::TAIGA:
        case Biome::SNOWY_TAIGA:
        case Biome::GROVE:
            if (random.nextInt(3) == 0)
                return Types::PINE;
            return Types::SPRUCE;

        case Biome::MEGA_TAIGA:
            if (random.nextInt(3) == 0 && random.nextInt(13) != 0)
                return Types::MEGA_SPRUCE;
            if (random.nextInt(3) == 0)
                return Types::PINE;
            return Types::SPRUCE;

        case Biome::SAVANNA:
        case Biome::EXTREME_HILLS_PLUS_TREES:
            if (random.nextInt(5) == 0)
                return Types::OAK;
            return Types::ACACIA;

        case Biome::BIRCH_FOREST:
            return Types::BIRCH;

        case Biome::BIRCH_FOREST_MUTATED:
            if (random.nextInt(5) == 0)
                return Types::BIRCH;
            if (random.nextBoolean())
                return Types::SUPER_BIRCH;
            return Types::BIRCH;

        case Biome::PLAINS:
        case Biome::SUNFLOWER_PLAINS:
            if (random.nextInt(3) == 0)
                return Types::FANCY_OAK;
            return Types::OAK;

        case Biome::ICE_PLAINS:
            return Types::SPRUCE;

        default:
            return Types::OAK;
        }
    }

    static void generateOak(Version version, Biome biome, OakTree &tree, SpanRandom &random, const Callback &callback)
    {
        if (version >= Version::v1_17_0)
        {
            tree.fallen = isFallen(tree, random);
            tree.vine = hasVines(tree, random);
            tree.height = 4 + random.nextInt(3);
            prepareSpawn(tree, random, callback);

            if (tree.fallen)
            {
                placeFallenTrunk(tree, random, callback);
            }
            else
            {
                placeCornerLeaves(tree, random);
                if (biome == Biome::FOREST)
                    tree.beehive = hasBeehive(tree, random);
            }
        }
        else
        {
            tree.height = 4 + random.nextInt(3);
            prepareSpawn(tree, random, callback);
            tree.fallen = isFallen(tree, random);
            tree.vine = hasVines(tree, random);

            if (tree.fallen)
            {
                placeFallenTrunk(tree, random, callback);
            }
            else
            {
                placeVines(tree, random);
                placeCornerLeaves(tree, random);
                random.advance(kTopLeafCalls);
            }
        }

        callback(random, tree);
    }

    static void generateBirch(Version version, Biome, BirchTree &tree, SpanRandom &random, const Callback &callback)
    {
        if (version >= Version::v1_17_0)
        {
            tree.fallen = isFallen(tree, random);
            tree.height = 5 + random.nextInt(3);
            prepareSpawn(tree, random, callback);

            if (tree.fallen)
            {
                placeFallenTrunk(tree, random, callback);
            }
            else
            {
                placeCornerLeaves(tree, random);
                tree.beehive = hasBeehive(tree, random);
            }
        }
        else
        {
            tree.height = 5 + random.nextInt(3);
            prepareSpawn(tree, random, callback);
            tree.fallen = isFallen(tree, random);

            if (tree.fallen)
            {
                placeFallenTrunk(tree, random, callback);
            }
            else
            {
                placeCornerLeaves(tree, random);
                random.advance(kTopLeafCalls);
            }
        }

        callback(random, tree);
    }

    static void generateSuperBirch(
        Version version,
        Biome,
        SuperBirchTree &tree,
        SpanRandom &random,
        const Callback &callback)
    {
        if (version >= Version::v1_17_0)
        {
            tree.fallen = isFallen(tree, random);
            tree.height = 5 + random.nextInt(3);
            prepareSpawn(tree, random, callback);
            tree.height += random.nextInt(7);

            if (tree.fallen)
            {
                placeFallenTrunk(tree, random, callback);
            }
            else
            {
                placeCornerLeaves(tree, random);
                tree.beehive = hasBeehive(tree, random);
            }
        }
        else
        {
            tree.height = 5 + random.nextInt(3);
            prepareSpawn(tree, random, callback);
            tree.height += random.nextInt(7);
            tree.fallen = isFallen(tree, random);

            if (tree.fallen)
            {
                placeFallenTrunk(tree, random, callback);
            }
            else
            {
                placeCornerLeaves(tree, random);
                random.advance(kTopLeafCalls);
                tree.beehive = hasBeehive(tree, random);
            }
        }

        callback(random, tree);
    }

    static void generateFancyOak(
        Version,
        Biome,
        FancyOakTree &tree,
        SpanRandom &random,
        const Callback &callback)
    {
        tree.height = 5 + random.nextInt(12);
        prepareSpawn(tree, random, callback);

        const int branchesPerLayer = tree.height >= 11 ? 2 : 1;
        const int branchLayerCount = static_cast<int>((0x876654432110LL >> ((tree.height - 5) * 4)) & 0xf);
        const int branchCount = branchLayerCount * branchesPerLayer;
        random.advance(branchCount * 2);

        callback(random, tree);
    }

    static void generateSpruce(
        Version version,
        Biome,
        SpruceTree &tree,
        SpanRandom &random,
        const Callback &callback)
    {
        if (version >= Version::v1_21_2)
        {
            tree.fallen = isFallen(tree, random);
            tree.vine = hasVines(tree, random);
            tree.height = random.nextInt(6, 10);
            prepareSpawn(tree, random, callback);
            tree.height += random.nextInt(-2, 1);
            random.advance(2);

            if (tree.fallen)
            {
                placeFallenTrunk(tree, random, callback);
            }
            else
            {
                random.advance(2);
            }
        }
        else
        {
            tree.height = random.nextInt(6, 10);
            prepareSpawn(tree, random, callback);
            random.advance(2);
            tree.height += random.nextInt(-2, 1);
            tree.fallen = isFallen(tree, random);

            if (tree.fallen)
            {
                placeFallenTrunk(tree, random, callback);
            }
            else
            {
                tree.vine = hasVines(tree, random);
                placeVines(tree, random);
            }

            random.advance(1);
        }

        callback(random, tree);
    }

    static void generatePine(Version, Biome, PineTree &tree, SpanRandom &random, const Callback &callback)
    {
        tree.height = 7 + random.nextInt(5);
        prepareSpawn(tree, random, callback);

        const int leafStart = tree.height - random.nextInt(2) - 3;
        const int maxRadius = (tree.height - leafStart) + 1;
        if (maxRadius > 0)
            random.advance(1);

        callback(random, tree);
    }

    static void generateAcacia(
        Version,
        Biome,
        AcaciaTree &tree,
        SpanRandom &random,
        const Callback &callback)
    {
        tree.height = 5 + random.nextInt(3) + random.nextInt(3);
        prepareSpawn(tree, random, callback);

        tree.direction = random.nextInt(4);
        tree.bendHeight = tree.height - random.nextInt(4) - 1;
        tree.horizontalLength = random.nextInt(3) + 1;
        tree.hasBranch = false;
        tree.branchDir = 0;
        tree.branchOffset = 0;
        tree.branchLength = 0;

        const int branchDirection = random.nextInt(4);
        if (branchDirection != tree.direction)
        {
            tree.hasBranch = true;
            tree.branchDir = branchDirection;
            tree.branchOffset = tree.bendHeight - random.nextInt(2) - 1;
            tree.branchLength = random.nextInt(3);
        }

        callback(random, tree);
    }

    template <typename TreeT, typename Generator>
    static void generateTypedTree(
        Version version,
        Biome biome,
        int x,
        int z,
        const Callback &callback,
        const Generator &generator)
    {
        TreeT tree;
        tree.reset();
        tree.biome = biome;
        tree.x = x;
        tree.z = z;

        auto treeCallback = [&](SpanRandom &preview, Tree &generatedTree)
        {
            generatedTree.generated = true;
            consumeTreeDecorations(version, biome, preview);
            callback(preview, generatedTree);
        };

        generator(tree, treeCallback);
    }

    static void generateTree(Version version, Biome biome, SpanRandom &random, const Callback &callback)
    {
        const Types type = getRandomTreeType(biome, random);
        // order: zyx
        const int z = random.nextInt(1, 15);
        const int x = random.nextInt(1, 15);

        switch (type)
        {
        case Types::OAK:
            generateTypedTree<OakTree>(
                version, biome, x, z, callback,
                [&](OakTree &tree, const Callback &treeCallback)
                {
                    generateOak(version, biome, tree, random, treeCallback);
                });
            break;

        case Types::BIRCH:
            generateTypedTree<BirchTree>(
                version, biome, x, z, callback,
                [&](BirchTree &tree, const Callback &treeCallback)
                {
                    generateBirch(version, biome, tree, random, treeCallback);
                });
            break;

        case Types::SUPER_BIRCH:
            generateTypedTree<SuperBirchTree>(
                version, biome, x, z, callback,
                [&](SuperBirchTree &tree, const Callback &treeCallback)
                {
                    generateSuperBirch(version, biome, tree, random, treeCallback);
                });
            break;

        case Types::FANCY_OAK:
            generateTypedTree<FancyOakTree>(
                version, biome, x, z, callback,
                [&](FancyOakTree &tree, const Callback &treeCallback)
                {
                    generateFancyOak(version, biome, tree, random, treeCallback);
                });
            break;

        case Types::SPRUCE:
            generateTypedTree<SpruceTree>(
                version, biome, x, z, callback,
                [&](SpruceTree &tree, const Callback &treeCallback)
                {
                    generateSpruce(version, biome, tree, random, treeCallback);
                });
            break;

        case Types::PINE:
            generateTypedTree<PineTree>(
                version, biome, x, z, callback,
                [&](PineTree &tree, const Callback &treeCallback)
                {
                    generatePine(version, biome, tree, random, treeCallback);
                });
            break;

        case Types::ACACIA:
            generateTypedTree<AcaciaTree>(
                version, biome, x, z, callback,
                [&](AcaciaTree &tree, const Callback &treeCallback)
                {
                    generateAcacia(version, biome, tree, random, treeCallback);
                });
            break;

        default:
            break;
        }
    }

    static float biomeBaseTreeCount(Biome biome)
    {
        switch (biome)
        {
        case Biome::FOREST:
        case Biome::FLOWER_FOREST:
        case Biome::BIRCH_FOREST:
        case Biome::BIRCH_FOREST_MUTATED:
        case Biome::TAIGA:
        case Biome::SNOWY_TAIGA:
        case Biome::MEGA_TAIGA:
        case Biome::DARK_FOREST:
        case Biome::GROVE:
            return 10.0f;

        case Biome::SAVANNA:
        case Biome::EXTREME_HILLS_PLUS_TREES:
            return 1.0f;

        case Biome::PLAINS:
        case Biome::SUNFLOWER_PLAINS:
        case Biome::ICE_PLAINS:
        default:
            return 0.1f;
        }
    }

    static int setupTreeCount(Biome biome, SpanRandom &random)
    {
        const float base = biomeBaseTreeCount(biome);

        if (random.nextInt(10) == 0)
            return static_cast<int>(base * random.nextFloat());

        if (base < 1.0f)
            return random.nextFloat() < base ? 1 : 0;

        const int bonus = std::max(0, random.nextInt(10) - 7);
        return base + bonus;
    }

    static void generateCherryTree(CherryTree &tree, SpanRandom &positionRandom, SpanRandom &beehiveRandom)
    {
        tree.reset();
        tree.generated = true;
        tree.biome = Biome::CHERRY_GROVE;
        tree.x = positionRandom.nextInt(16);
        tree.z = positionRandom.nextInt(16);
        tree.beehive = beehiveRandom.nextInt(20) == 19;
    }

    static bool bruteforceCherry(
        int treeIndex,
        ConstraintMask matchedConstraints,
        const CherryTree trees[5],
        const ChunkConstraints &chunk)
    {
        const int matchedCount = countBits(static_cast<int>(matchedConstraints));
        const int needed = chunk.requiredMatches();

        if (matchedCount >= needed)
            return true;

        if (treeIndex == 5)
            return false;

        if (matchedCount + (5 - treeIndex) < needed)
            return false;

        if (bruteforceCherry(treeIndex + 1, matchedConstraints, trees, chunk))
            return true;

        for (std::size_t i = 0; i < chunk.constraints.size(); ++i)
        {
            const ConstraintMask bit = ConstraintMask{1} << i;
            if ((matchedConstraints & bit) != 0)
                continue;
            if (!chunk.constraints[i].matches(trees[treeIndex]))
                continue;
            if (bruteforceCherry(treeIndex + 1, matchedConstraints | bit, trees, chunk))
                return true;
        }

        return false;
    }

    static bool testCherryChunk(const ChunkConstraints &chunk, SpanRandom &random)
    {
        CherryTree trees[5];
        SpanRandom positionRandom = random;
        SpanRandom beehiveRandom = random;

        for (CherryTree &tree : trees)
            generateCherryTree(tree, positionRandom, beehiveRandom);

        return bruteforceCherry(0, 0, trees, chunk);
    }
} // namespace TreeSim

namespace
{
    const char *biomeName(Biome biome)
    {
        switch (biome)
        {
        case Biome::FOREST:                   return "FOREST";
        case Biome::FLOWER_FOREST:            return "FLOWER_FOREST";
        case Biome::BIRCH_FOREST:             return "BIRCH_FOREST";
        case Biome::BIRCH_FOREST_MUTATED:     return "BIRCH_FOREST_MUTATED";
        case Biome::TAIGA:                    return "TAIGA";
        case Biome::SNOWY_TAIGA:              return "SNOWY_TAIGA";
        case Biome::MEGA_TAIGA:               return "MEGA_TAIGA";
        case Biome::DARK_FOREST:              return "DARK_FOREST";
        case Biome::GROVE:                    return "GROVE";
        case Biome::SAVANNA:                  return "SAVANNA";
        case Biome::EXTREME_HILLS_PLUS_TREES: return "EXTREME_HILLS_PLUS_TREES";
        case Biome::PLAINS:                   return "PLAINS";
        case Biome::SUNFLOWER_PLAINS:         return "SUNFLOWER_PLAINS";
        case Biome::ICE_PLAINS:               return "ICE_PLAINS";
        case Biome::JUNGLE:                   return "JUNGLE";
        case Biome::MESA_PLATEAU_STONE:       return "MESA_PLATEAU_STONE";
        case Biome::CHERRY_GROVE:             return "CHERRY_GROVE";
        default: return "UNKNOWN_BIOME";
        }
    }

    const char *typeName(Types type)
    {
        switch (type)
        {
        case Types::OAK:         return "OAK";
        case Types::BIRCH:       return "BIRCH";
        case Types::SUPER_BIRCH: return "SUPER_BIRCH";
        case Types::FANCY_OAK:   return "FANCY_OAK";
        case Types::SPRUCE:      return "SPRUCE";
        case Types::PINE:        return "PINE";
        case Types::ACACIA:      return "ACACIA";
        case Types::JUNGLE:      return "JUNGLE";
        case Types::JUNGLE_BUSH: return "JUNGLE_BUSH";
        case Types::MEGA_JUNGLE: return "MEGA_JUNGLE";
        case Types::MEGA_SPRUCE: return "MEGA_SPRUCE";
        case Types::CHERRY:      return "CHERRY";
        default: return "UNKNOWN_TREE";
        }
    }

    void validateTreeConstraint(Biome biome, const TreeConstraint &tree)
    {
        if (TreeSim::isTreeSupported(biome, tree.type()))
            return;

        throw std::invalid_argument("Tree type " + std::string(typeName(tree.type())) + " is not supported in biome " + biomeName(biome));
    }

    void validateTreeConstraints(Biome biome, const std::vector<TreeConstraint> &trees)
    {
        for (const auto &tree : trees)
            validateTreeConstraint(biome, tree);
    }

    void validateChunkConstraints(Biome biome, const ChunkConstraints &chunk)
    {
        for (const auto &tree : chunk.constraints)
            validateTreeConstraint(biome, tree);
    }
}

TreeCracker::TreeCracker(Version version, Biome biome)
    : version_(version),
      biome_(biome),
      maxCalls_(TreeSim::maxCallsFor(version, biome)),
      maxTreeCallSpan_(TreeSim::maxTreeCallSpan(version, biome))
{
    if (!TreeSim::isBiomeSupported(version, biome))
        throw std::runtime_error("Biome is not supported by this version");
    callsBuf_.resize(maxCalls_, 0);
    outcomesCache_.resize(maxCalls_);
    cacheEpoch_.resize(maxCalls_, 0);
}

void TreeCracker::setupSeed(uint32_t seed, int cx, int cz)
{
    const uint32_t populationSeed = getPopulaionSeed(seed, cx, cz, random_);

    if (version_ <= Version::v1_13_0)
    {
        random_.setSeed(populationSeed);
        random_.advance(2814);
    }
    else
    {
        const uint32_t salt = getBiomeSalt(version_, biome_);
        const uint32_t decorationSeed = getDecorationSeed(populationSeed, salt);
        random_.setSeed(decorationSeed);
    }

    random_.fillNext(callsBuf_.data(), callsBuf_.size());
}

void TreeCracker::computeOutcomes(
    int pos,
    CallOutcomes &out,
    const ChunkConstraints &chunk,
    SpanRandom &random)
{
    out.len = 0;
    random.setPos(pos);

    auto callback = [&](SpanRandom &preview, Tree &tree)
    {
        const int callsUsed = preview.getPos() - pos;
        std::int8_t matchedConstraint = -1;

        if (tree.generated)
        {
            for (std::size_t i = 0; i < chunk.constraints.size(); ++i)
            {
                if (chunk.constraints[i].matches(tree))
                {
                    matchedConstraint = static_cast<std::int8_t>(i);
                    break;
                }
            }
        }

        out.outcomes[out.len++].set(matchedConstraint, callsUsed);
    };

    TreeSim::generateTree(version_, biome_, random, callback);
    out.computed = true;
}

bool TreeCracker::bruteforce(
    int pos,
    int treeAttempts,
    int foundTrees,
    const ChunkConstraints &chunk,
    SpanRandom &random)
{
    const int needed = chunk.requiredMatches();
    const int matchedTrees = TreeSim::countBits(foundTrees);

    if (treeAttempts == 0)
        return matchedTrees >= needed;

    if (needed - matchedTrees > treeAttempts)
        return false;

    if (pos > maxCalls_ - maxTreeCallSpan_)
        return false;

    CallOutcomes &out = outcomesCache_[pos];
    if (cacheEpoch_[pos] != currentEpoch_)
    {
        computeOutcomes(pos, out, chunk, random);
        cacheEpoch_[pos] = currentEpoch_;
    }

    if (out.len == 1)
    {
        const auto &outcome = out.outcomes[0];
        const int nextFoundTrees = (outcome.tree >= 0) ? foundTrees | (1 << outcome.tree) : foundTrees;
        return bruteforce(pos + outcome.calls, treeAttempts - 1, nextFoundTrees, chunk, random);
    }

    for (int i = 0; i < out.len; ++i)
    {
        const auto &outcome = out.outcomes[i];
        const int nextFoundTrees = (outcome.tree >= 0) ? foundTrees | (1 << outcome.tree) : foundTrees;
        const int nextMatchedTrees = TreeSim::countBits(nextFoundTrees);

        if (nextMatchedTrees >= needed)
            return true;

        if (needed - nextMatchedTrees > treeAttempts - 1)
            continue;

        if (bruteforce(pos + outcome.calls, treeAttempts - 1, nextFoundTrees, chunk, random))
            return true;
    }

    return false;
}

bool TreeCracker::testSeed(uint32_t seed, const ChunkConstraints &chunk)
{
    validateChunkConstraints(biome_, chunk);
    setupSeed(seed, chunk.chunkPos.x, chunk.chunkPos.z);

    SpanRandom random(callsBuf_.data(), 0);
    if (biome_ == Biome::CHERRY_GROVE)
        return TreeSim::testCherryChunk(chunk, random);

    const int treeCount = TreeSim::setupTreeCount(biome_, random);
    const int startPos = random.getPos();

    ++currentEpoch_;
    if (currentEpoch_ == 0)
    {
        std::fill(cacheEpoch_.begin(), cacheEpoch_.end(), 0);
        currentEpoch_ = 1;
    }

    if (treeCount == 0)
        return chunk.requiredMatches() <= 0;

    return bruteforce(startPos, treeCount, 0, chunk, random);
}

bool TreeCracker::testSeed(uint32_t seed, const std::vector<ChunkConstraints> &chunks)
{
    std::vector<const ChunkConstraints *> sorted;
    sorted.reserve(chunks.size());
    for (const auto &chunk : chunks)
        sorted.push_back(&chunk);

    std::sort(
        sorted.begin(),
        sorted.end(),
        [](const ChunkConstraints *left, const ChunkConstraints *right)
        {
            return left->requiredMatches() > right->requiredMatches();
        });

    for (const auto *chunk : sorted)
    {
        if (!testSeed(seed, *chunk))
            return false;
    }

    return true;
}

std::vector<ChunkConstraints> TreeCracker::groupByChunk(
    const std::vector<TreeConstraint> &trees,
    int maxErrors)
{
    validateTreeConstraints(biome_, trees);

    using ChunkGroup = std::pair<CPos, std::vector<TreeConstraint>>;
    std::vector<ChunkGroup> groups;

    for (const auto &tree : trees)
    {
        const CPos chunkPos = BPos(tree.x(), 0, tree.z()).toCPos();
        const auto sameChunk = [&](const ChunkGroup &group) { return group.first == chunkPos; };
        auto groupIt = std::find_if(groups.begin(), groups.end(), sameChunk);

        if (groupIt == groups.end())
            groups.push_back({chunkPos, {tree}});
        else
            groupIt->second.push_back(tree);
    }

    std::vector<ChunkConstraints> treeGroups;
    treeGroups.reserve(groups.size());
    for (auto &group : groups)
        treeGroups.emplace_back(group.second, maxErrors);
    return treeGroups;
}
