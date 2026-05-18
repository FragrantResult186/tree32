#pragma once

#include "util.hpp"
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

class SpanRandom
{
public:
    SpanRandom() = default;
    SpanRandom(const uint32_t *values, int position = 0) : values_(values), position_(position) {}

    [[nodiscard]]
    int getPos() const
    {
        return position_;
    }

    void setPos(int position)
    {
        position_ = position;
    }

    void advance(int calls)
    {
        position_ += calls;
    }

    [[nodiscard]]
    int nextInt(int bound)
    {
        if (bound <= 0)
            return 0;

        const std::uint64_t value = values_[position_++];
        const std::uint32_t limit = static_cast<std::uint32_t>(bound);
        return static_cast<int>(value % limit);
    }

    [[nodiscard]]
    int nextInt(int minInclusive, int maxExclusive)
    {
        const int range = maxExclusive - minInclusive;
        return (range > 0) ? minInclusive + nextInt(range) : minInclusive;
    }

    [[nodiscard]]
    bool nextBoolean()
    {
        return (values_[position_++] & 0x08000000u) != 0;
    }

    [[nodiscard]]
    float nextFloat()
    {
        return static_cast<float>(values_[position_++]) * (1.0f / 4294967296.0f);
    }

private:
    const std::uint32_t *values_ = nullptr;
    int position_ = 0;
};

class Tree
{
public:
    virtual ~Tree() = default;

    bool generated = false;
    int x = 0;
    int z = 0;
    int height = 0;
    Biome biome = Biome::FOREST;

    [[nodiscard]]
    virtual Types type() const = 0;

    virtual void reset()
    {
        generated = false;
        x = 0;
        z = 0;
        biome = Biome::FOREST;
    }
};

class OakTree final : public Tree
{
public:
    bool fallen = false;
    bool vine = false;
    bool beehive = false;
    int leaves = 0;

    [[nodiscard]]
    Types type() const override
    {
        return Types::OAK;
    }

    void reset() override
    {
        Tree::reset();
        fallen = false;
        vine = false;
        beehive = false;
        leaves = 0;
    }
};

class BirchTree : public Tree
{
public:
    bool fallen = false;
    bool vine = false;
    bool beehive = false;
    int leaves = 0;

    [[nodiscard]]
    Types type() const override
    {
        return Types::BIRCH;
    }

    void reset() override
    {
        Tree::reset();
        fallen = false;
        vine = false;
        beehive = false;
        leaves = 0;
    }
};

class SuperBirchTree final : public BirchTree
{
public:
    [[nodiscard]]
    Types type() const override
    {
        return Types::SUPER_BIRCH;
    }
};

class FancyOakTree final : public Tree
{
public:
    [[nodiscard]]
    Types type() const override
    {
        return Types::FANCY_OAK;
    }
};

class SpruceTree final : public Tree
{
public:
    bool fallen = false;
    bool vine = false;

    [[nodiscard]]
    Types type() const override
    {
        return Types::SPRUCE;
    }

    void reset() override
    {
        Tree::reset();
        fallen = false;
        vine = false;
    }
};

class PineTree final : public Tree
{
public:
    [[nodiscard]]
    Types type() const override
    {
        return Types::PINE;
    }
};

class AcaciaTree final : public Tree
{
public:
    int direction = 0;
    int bendHeight = 0;
    int horizontalLength = 0;
    bool hasBranch = false;
    int branchDir = 0;
    int branchOffset = 0;
    int branchLength = 0;

    [[nodiscard]]
    Types type() const override
    {
        return Types::ACACIA;
    }

    void reset() override
    {
        Tree::reset();
        direction = 0;
        bendHeight = 0;
        horizontalLength = 0;
        hasBranch = false;
        branchDir = 0;
        branchOffset = 0;
        branchLength = 0;
    }
};

class CherryTree final : public Tree
{
public:
    bool beehive = false;

    [[nodiscard]]
    Types type() const override
    {
        return Types::CHERRY;
    }

    void reset() override
    {
        Tree::reset();
        beehive = false;
    }
};

class TreeModel
{
public:
    static constexpr std::int8_t kUnknownFlag = -1;

    virtual ~TreeModel() = default;

    int x = 0;
    int z = 0;

    [[nodiscard]]
    virtual Types type() const = 0;

    [[nodiscard]]
    virtual bool matches(const Tree &tree) const = 0;

    [[nodiscard]]
    virtual std::unique_ptr<TreeModel> clone() const = 0;

protected:
    [[nodiscard]]
    bool matchesPosition(const Tree &tree) const
    {
        return x == tree.x && z == tree.z;
    }

    template <typename TreeT>
    [[nodiscard]]
    static bool matchesHeight(const TreeT &tree, int minH, int maxH)
    {
        if (minH > 0 && tree.height < minH)
            return false;
        if (maxH > 0 && tree.height > maxH)
            return false;
        return true;
    }

    [[nodiscard]]
    static bool matchesOptionalFlag(std::int8_t expected, bool actual)
    {
        return expected < 0 || actual == (expected != 0);
    }

    template <typename TreeT>
    [[nodiscard]]
    static bool matchesLeaves(const TreeT &tree, int leavesPattern, int leavesKnown)
    {
        return (leavesPattern & leavesKnown) == (tree.leaves & leavesKnown);
    }
};

class TreeConstraint
{
public:
    template <typename Derived, typename = std::enable_if_t<std::is_base_of_v<TreeModel, Derived>>>
    TreeConstraint(Derived constraint)
        : impl_(std::make_unique<Derived>(std::move(constraint)))
    {}

    TreeConstraint(const TreeConstraint &other)
        : impl_(other.impl_->clone())
    {}

    TreeConstraint(TreeConstraint &&) noexcept = default;

    TreeConstraint &operator=(const TreeConstraint &other)
    {
        if (this != &other)
            impl_ = other.impl_->clone();
        return *this;
    }

    TreeConstraint &operator=(TreeConstraint &&) noexcept = default;

    [[nodiscard]]
    int x() const
    {
        return impl_->x;
    }

    [[nodiscard]]
    int z() const
    {
        return impl_->z;
    }

    void setPosition(int x, int z)
    {
        impl_->x = x;
        impl_->z = z;
    }

    [[nodiscard]]
    Types type() const
    {
        return impl_->type();
    }

    [[nodiscard]]
    bool matches(const Tree &tree) const
    {
        return impl_->matches(tree);
    }

private:
    std::unique_ptr<TreeModel> impl_;
};

class OakConstraint final : public TreeModel
{
public:
    static OakConstraint at(int x, int z)
    {
        OakConstraint c;
        c.x = x;
        c.z = z;
        return c;
    }

    static OakConstraint add(int x, int z)
    {
        return at(x, z);
    }

    OakConstraint &withHeight(int height)
    {
        minH = maxH = height;
        return *this;
    }

    OakConstraint &height(int height)
    {
        return withHeight(height);
    }

    OakConstraint &withHeight(int minHeight, int maxHeight)
    {
        minH = minHeight;
        maxH = maxHeight;
        return *this;
    }

    OakConstraint &height(int minHeight, int maxHeight)
    {
        return withHeight(minHeight, maxHeight);
    }

    OakConstraint &withFallen(bool value)
    {
        fallen = value ? 1 : 0;
        return *this;
    }

    OakConstraint &setFallen(bool value)
    {
        return withFallen(value);
    }

    OakConstraint &withVine(bool value)
    {
        vine = value ? 1 : 0;
        return *this;
    }

    OakConstraint &setVine(bool value)
    {
        return withVine(value);
    }

    OakConstraint &withBeehive(bool value)
    {
        beehive = value ? 1 : 0;
        return *this;
    }

    OakConstraint &setBeehive(bool value)
    {
        return withBeehive(value);
    }

    OakConstraint &withLeaves(const char *pattern)
    {
        for (int i = 0; i < 12 && pattern[i]; ++i) {
            if (pattern[i] == '0' || pattern[i] == '1')
            {
                leavesKnown |= 1 << i;
                if (pattern[i] == '1')
                    leavesPattern |= 1 << i;
            }
        }
        return *this;
    }

    OakConstraint &leaves(const char *pattern)
    {
        return withLeaves(pattern);
    }

    [[nodiscard]]
    Types type() const override
    {
        return Types::OAK;
    }

    [[nodiscard]]
    bool matches(const Tree &tree) const override
    {
        const auto *oak = dynamic_cast<const OakTree *>(&tree);
        if (oak == nullptr || !matchesPosition(tree))
            return false;

        return matchesHeight(*oak, minH, maxH) &&
               matchesOptionalFlag(fallen, oak->fallen) &&
               matchesOptionalFlag(vine, oak->vine) &&
               matchesOptionalFlag(beehive, oak->beehive) &&
               matchesLeaves(*oak, leavesPattern, leavesKnown);
    }

    [[nodiscard]]
    std::unique_ptr<TreeModel> clone() const override
    {
        return std::make_unique<OakConstraint>(*this);
    }

private:
    int minH = 0;
    int maxH = 0;
    std::int8_t fallen = kUnknownFlag;
    std::int8_t vine = kUnknownFlag;
    std::int8_t beehive = kUnknownFlag;
    int leavesPattern = 0;
    int leavesKnown = 0;
};

class BirchConstraint final : public TreeModel
{
public:
    static BirchConstraint at(int x, int z)
    {
        BirchConstraint c;
        c.x = x;
        c.z = z;
        return c;
    }

    static BirchConstraint add(int x, int z)
    {
        return at(x, z);
    }

    BirchConstraint &withHeight(int height)
    {
        minH = maxH = height;
        return *this;
    }

    BirchConstraint &height(int height)
    {
        return withHeight(height);
    }

    BirchConstraint &withHeight(int minHeight, int maxHeight)
    {
        minH = minHeight;
        maxH = maxHeight;
        return *this;
    }

    BirchConstraint &height(int minHeight, int maxHeight)
    {
        return withHeight(minHeight, maxHeight);
    }

    BirchConstraint &withFallen(bool value)
    {
        fallen = value ? 1 : 0;
        return *this;
    }

    BirchConstraint &setFallen(bool value)
    {
        return withFallen(value);
    }

    BirchConstraint &withBeehive(bool value)
    {
        beehive = value ? 1 : 0;
        return *this;
    }

    BirchConstraint &setBeehive(bool value)
    {
        return withBeehive(value);
    }

    BirchConstraint &withLeaves(const char *pattern)
    {
        for (int i = 0; i < 12 && pattern[i]; ++i)
        {
            if (pattern[i] == '0' || pattern[i] == '1')
            {
                leavesKnown |= 1 << i;
                if (pattern[i] == '1')
                    leavesPattern |= 1 << i;
            }
        }
        return *this;
    }

    BirchConstraint &leaves(const char *pattern)
    {
        return withLeaves(pattern);
    }

    [[nodiscard]]
    Types type() const override
    {
        return Types::BIRCH;
    }

    [[nodiscard]]
    bool matches(const Tree &tree) const override
    {
        const auto *birch = dynamic_cast<const BirchTree *>(&tree);
        if (birch == nullptr || !matchesPosition(tree))
            return false;

        return matchesHeight(*birch, minH, maxH) &&
               matchesOptionalFlag(fallen, birch->fallen) &&
               matchesOptionalFlag(beehive, birch->beehive) &&
               matchesLeaves(*birch, leavesPattern, leavesKnown);
    }

    [[nodiscard]]
    std::unique_ptr<TreeModel> clone() const override
    {
        return std::make_unique<BirchConstraint>(*this);
    }

private:
    int minH = 0;
    int maxH = 0;
    std::int8_t fallen = kUnknownFlag;
    std::int8_t beehive = kUnknownFlag;
    int leavesPattern = 0;
    int leavesKnown = 0;
};

class FancyOakConstraint final : public TreeModel
{
public:
    static FancyOakConstraint at(int x, int z)
    {
        FancyOakConstraint c;
        c.x = x;
        c.z = z;
        return c;
    }

    static FancyOakConstraint add(int x, int z)
    {
        return at(x, z);
    }

    FancyOakConstraint &withHeight(int height)
    {
        minH = maxH = height;
        return *this;
    }

    FancyOakConstraint &height(int height)
    {
        return withHeight(height);
    }

    FancyOakConstraint &withHeight(int minHeight, int maxHeight)
    {
        minH = minHeight;
        maxH = maxHeight;
        return *this;
    }

    FancyOakConstraint &height(int minHeight, int maxHeight)
    {
        return withHeight(minHeight, maxHeight);
    }

    [[nodiscard]]
    Types type() const override
    {
        return Types::FANCY_OAK;
    }

    [[nodiscard]]
    bool matches(const Tree &tree) const override
    {
        const auto *oak = dynamic_cast<const FancyOakTree *>(&tree);
        if (oak == nullptr || !matchesPosition(tree))
            return false;

        return matchesHeight(*oak, minH, maxH);
    }

    [[nodiscard]]
    std::unique_ptr<TreeModel> clone() const override
    {
        return std::make_unique<FancyOakConstraint>(*this);
    }

private:
    int minH = 0;
    int maxH = 0;
};

class SpruceConstraint final : public TreeModel
{
public:
    static SpruceConstraint at(int x, int z)
    {
        SpruceConstraint c;
        c.x = x;
        c.z = z;
        return c;
    }

    static SpruceConstraint add(int x, int z)
    {
        return at(x, z);
    }

    SpruceConstraint &withHeight(int height)
    {
        minH = maxH = height;
        return *this;
    }

    SpruceConstraint &height(int height)
    {
        return withHeight(height);
    }

    SpruceConstraint &withHeight(int minHeight, int maxHeight)
    {
        minH = minHeight;
        maxH = maxHeight;
        return *this;
    }

    SpruceConstraint &height(int minHeight, int maxHeight)
    {
        return withHeight(minHeight, maxHeight);
    }

    SpruceConstraint &withFallen(bool value)
    {
        fallen = value ? 1 : 0;
        return *this;
    }

    SpruceConstraint &setFallen(bool value)
    {
        return withFallen(value);
    }

    SpruceConstraint &withVine(bool value)
    {
        vine = value ? 1 : 0;
        return *this;
    }

    SpruceConstraint &setVine(bool value)
    {
        return withVine(value);
    }

    [[nodiscard]]
    Types type() const override
    {
        return Types::SPRUCE;
    }

    [[nodiscard]]
    bool matches(const Tree &tree) const override
    {
        const auto *spruce = dynamic_cast<const SpruceTree *>(&tree);
        if (spruce == nullptr || !matchesPosition(tree))
            return false;

        return matchesHeight(*spruce, minH, maxH) &&
               matchesOptionalFlag(fallen, spruce->fallen) &&
               matchesOptionalFlag(vine, spruce->vine);
    }

    [[nodiscard]]
    std::unique_ptr<TreeModel> clone() const override
    {
        return std::make_unique<SpruceConstraint>(*this);
    }

private:
    int minH = 0;
    int maxH = 0;
    std::int8_t fallen = kUnknownFlag;
    std::int8_t vine = kUnknownFlag;
};

class PineConstraint final : public TreeModel
{
public:
    static PineConstraint at(int x, int z)
    {
        PineConstraint c;
        c.x = x;
        c.z = z;
        return c;
    }

    static PineConstraint add(int x, int z)
    {
        return at(x, z);
    }

    PineConstraint &withHeight(int height)
    {
        minH = maxH = height;
        return *this;
    }

    PineConstraint &height(int height)
    {
        return withHeight(height);
    }

    PineConstraint &withHeight(int minHeight, int maxHeight)
    {
        minH = minHeight;
        maxH = maxHeight;
        return *this;
    }

    PineConstraint &height(int minHeight, int maxHeight)
    {
        return withHeight(minHeight, maxHeight);
    }

    [[nodiscard]]
    Types type() const override
    {
        return Types::PINE;
    }

    [[nodiscard]]
    bool matches(const Tree &tree) const override
    {
        const auto *pine = dynamic_cast<const PineTree *>(&tree);
        if (pine == nullptr || !matchesPosition(tree))
            return false;

        return matchesHeight(*pine, minH, maxH);
    }

    [[nodiscard]]
    std::unique_ptr<TreeModel> clone() const override
    {
        return std::make_unique<PineConstraint>(*this);
    }

private:
    int minH = 0;
    int maxH = 0;
};

class AcaciaConstraint final : public TreeModel
{
public:
    static AcaciaConstraint at(int x, int z)
    {
        AcaciaConstraint c;
        c.x = x;
        c.z = z;
        return c;
    }

    static AcaciaConstraint add(int x, int z)
    {
        return at(x, z);
    }

    AcaciaConstraint &withHeight(int height)
    {
        minH = maxH = height;
        return *this;
    }

    AcaciaConstraint &height(int height)
    {
        return withHeight(height);
    }

    AcaciaConstraint &withHeight(int minHeight, int maxHeight)
    {
        minH = minHeight;
        maxH = maxHeight;
        return *this;
    }

    AcaciaConstraint &height(int minHeight, int maxHeight)
    {
        return withHeight(minHeight, maxHeight);
    }

    AcaciaConstraint &withDirection(int value)
    {
        direction = value;
        return *this;
    }

    AcaciaConstraint &directionValue(int value)
    {
        return withDirection(value);
    }

    AcaciaConstraint &withBendHeight(int value)
    {
        bendHeight = value;
        return *this;
    }

    AcaciaConstraint &bendHeightValue(int value)
    {
        return withBendHeight(value);
    }

    AcaciaConstraint &withHorizontalLength(int value)
    {
        horizontalLength = value;
        return *this;
    }

    AcaciaConstraint &horizontalLengthValue(int value)
    {
        return withHorizontalLength(value);
    }

    AcaciaConstraint &withBranch(bool value)
    {
        hasBranch = value ? 1 : 0;
        if (!value)
        {
            branchDir = -1;
            branchOffset = -1;
            branchLength = -1;
        }
        return *this;
    }

    AcaciaConstraint &setBranch(bool value)
    {
        return withBranch(value);
    }

    AcaciaConstraint &withBranch(int directionValue, int offset, int length)
    {
        hasBranch = 1;
        branchDir = directionValue;
        branchOffset = offset;
        branchLength = length;
        return *this;
    }

    AcaciaConstraint &branch(int directionValue, int offset, int length)
    {
        return withBranch(directionValue, offset, length);
    }

    [[nodiscard]]
    Types type() const override
    {
        return Types::ACACIA;
    }

    [[nodiscard]]
    bool matches(const Tree &tree) const override
    {
        const auto *acacia = dynamic_cast<const AcaciaTree *>(&tree);
        if (acacia == nullptr || !matchesPosition(tree))
            return false;

        if (!matchesHeight(*acacia, minH, maxH))
            return false;
        if (direction >= 0 && direction != acacia->direction)
            return false;
        if (bendHeight >= 0 && bendHeight != acacia->bendHeight)
            return false;
        if (horizontalLength >= 0 && horizontalLength != acacia->horizontalLength)
            return false;
        if (!matchesOptionalFlag(hasBranch, acacia->hasBranch))
            return false;
        if (hasBranch <= 0)
            return true;
        if (branchDir >= 0 && branchDir != acacia->branchDir)
            return false;
        if (branchOffset >= 0 && branchOffset != acacia->branchOffset)
            return false;
        if (branchLength >= 0 && branchLength != acacia->branchLength)
            return false;
        return true;
    }

    [[nodiscard]]
    std::unique_ptr<TreeModel> clone() const override
    {
        return std::make_unique<AcaciaConstraint>(*this);
    }

private:
    int minH = 0;
    int maxH = 0;
    int direction = -1;
    int bendHeight = -1;
    int horizontalLength = -1;
    std::int8_t hasBranch = kUnknownFlag;
    int branchDir = -1;
    int branchOffset = -1;
    int branchLength = -1;
};

class CherryConstraint final : public TreeModel
{
public:
    static CherryConstraint at(int x, int z)
    {
        CherryConstraint c;
        c.x = x;
        c.z = z;
        return c;
    }

    static CherryConstraint add(int x, int z)
    {
        return at(x, z);
    }

    CherryConstraint &withBeehive(bool value)
    {
        beehive = value ? 1 : 0;
        return *this;
    }

    CherryConstraint &setBeehive(bool value)
    {
        return withBeehive(value);
    }

    [[nodiscard]]
    Types type() const override
    {
        return Types::CHERRY;
    }

    [[nodiscard]]
    bool matches(const Tree &tree) const override
    {
        const auto *cherry = dynamic_cast<const CherryTree *>(&tree);
        if (cherry == nullptr || !matchesPosition(tree))
            return false;

        return matchesOptionalFlag(beehive, cherry->beehive);
    }

    [[nodiscard]]
    std::unique_ptr<TreeModel> clone() const override
    {
        return std::make_unique<CherryConstraint>(*this);
    }

private:
    std::int8_t beehive = kUnknownFlag;
};

struct ChunkConstraints
{
    std::vector<TreeConstraint> constraints;
    CPos chunkPos;
    int maxErrors = 0;

    ChunkConstraints() = default;

    ChunkConstraints(std::vector<TreeConstraint> cs, int me = 0)
        : maxErrors(me)
    {
        if (cs.empty())
            throw std::invalid_argument("empty constraints");

        chunkPos = BPos(cs[0].x(), 0, cs[0].z()).toCPos();
        constraints.reserve(cs.size());
        for (auto &c : cs)
        {
            c.setPosition(getLocalPos(c.x()), getLocalPos(c.z()));
            constraints.push_back(c);
        }
    }

    [[nodiscard]]
    int requiredMatches() const
    {
        return static_cast<int>(constraints.size()) - maxErrors;
    }

private:
    static int getLocalPos(int value)
    {
        return ((value % 16) + 16) % 16;
    }
};

class TreeCracker
{
public:
    TreeCracker(Version v, Biome b);

    bool testSeed(uint32_t seed, const ChunkConstraints &chunk);
    bool testSeed(uint32_t seed, const std::vector<ChunkConstraints> &chunks);

    std::vector<ChunkConstraints> groupByChunk(
        const std::vector<TreeConstraint> &trees, int maxErrors = 0);

private:
    Version version_;
    Biome biome_;
    MT19937 random_;
    int maxCalls_ = 0;
    int maxTreeCallSpan_ = 0;

    struct CallOutcome
    {
        std::int8_t tree = -1;
        int calls = 0;

        void set(std::int8_t treeIndex, int callCount)
        {
            tree = treeIndex;
            calls = callCount;
        }
    };

    struct CallOutcomes
    {
        bool computed = false;
        int len = 0;
        CallOutcome outcomes[3];
        void reset()
        {
            computed = false;
            len = 0;
        }
    };

    std::vector<uint32_t> callsBuf_;
    std::vector<CallOutcomes> outcomesCache_;

    std::vector<uint32_t> cacheEpoch_;
    uint32_t currentEpoch_ = 1;

    void setupSeed(uint32_t worldSeed, int cx, int cz);
    void computeOutcomes(int pos, CallOutcomes &out, const ChunkConstraints &chunk, SpanRandom &random);
    bool bruteforce(int pos, int treeAttempts, int foundTrees, const ChunkConstraints &chunk, SpanRandom &random);
};
