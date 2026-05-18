#include "cracker.hpp"

#include <cstdint>
#include <exception>
#include <functional>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace
{
    using TestFn = std::function<bool()>;

    struct TestCase
    {
        std::string name;
        TestFn fn;
    };

    bool expectTrue(const std::string &name, bool value)
    {
        if (!value)
            std::cerr << "[FAIL] " << name << '\n';
        return value;
    }

    bool expectThrows(
        const std::string &name,
        const std::function<void()> &fn,
        const std::string &expectedMessage)
    {
        try
        {
            fn();
            std::cerr << "[FAIL] " << name << ": exception was not thrown\n";
            return false;
        }
        catch (const std::invalid_argument &e)
        {
            if (std::string(e.what()).find(expectedMessage) == std::string::npos)
            {
                std::cerr << "[FAIL] " << name << ": unexpected message: " << e.what() << '\n';
                return false;
            }
            return true;
        }
        catch (const std::exception &e)
        {
            std::cerr << "[FAIL] " << name << ": unexpected exception: " << e.what() << '\n';
            return false;
        }
    }

    bool test1()
    {
        TreeCracker cracker(Version::v1_21_130, Biome::BIRCH_FOREST_MUTATED);
        const auto input = cracker.groupByChunk({
            BirchConstraint::add(-6, -397).height(11),
            BirchConstraint::add(-7, -399).setFallen(true),
            BirchConstraint::add(-13, -395).height(5),
        });
        return expectTrue("test1", cracker.testSeed(1000000ULL, input));
    }

    bool test2()
    {
        TreeCracker cracker(Version::v1_21_2, Biome::FOREST);
        const auto input = cracker.groupByChunk({
            OakConstraint::add(-133, -418).height(4).leaves("000011001100"),
            OakConstraint::add(-135, -425).height(6).setVine(true).leaves("11??11?10001"),
        });
        return expectTrue("test2", cracker.testSeed(1000000ULL, input));
    }

    bool test3()
    {
        TreeCracker cracker(Version::v1_13_0, Biome::FOREST);
        const auto input = cracker.groupByChunk({
            OakConstraint::add(45, -14).height(4).setVine(true).leaves("010101011100"),
            OakConstraint::add(45, -5).height(4).leaves("000011111111"),
            OakConstraint::add(40, -4).height(6).leaves("000000110001"),
            OakConstraint::add(40, -8).height(4).leaves("101011101111"),
            OakConstraint::add(33, -8).height(4).leaves("1101?00000??"),
            BirchConstraint::add(35, -9).height(6).leaves("10?110?00100"),
            BirchConstraint::add(38, -13).height(6).leaves("1?000?101001"),
        });
        return expectTrue("test3", cracker.testSeed(123ULL, input));
    }

    bool test4()
    {
        TreeCracker cracker(Version::v1_13_0, Biome::FOREST);
        const auto input = cracker.groupByChunk({
            OakConstraint::add(8, -30).height(5).leaves("0?010?100001"),
            OakConstraint::add(1, -22).setFallen(true).setVine(true),
            OakConstraint::add(4, -19).height(6).setVine(true).leaves("011010111000"),
            OakConstraint::add(5, -28).height(4).leaves("100101?110?0"),
            OakConstraint::add(11, -18).height(4).leaves("001110111110"),
            FancyOakConstraint::add(11, -26).height(15),
        });
        return expectTrue("test4", cracker.testSeed(123ULL, input));
    }

    bool test5()
    {
        TreeCracker cracker(Version::v1_21_91, Biome::BIRCH_FOREST_MUTATED);
        const auto input = cracker.groupByChunk({
            BirchConstraint::add(138, -87).setFallen(true),
            BirchConstraint::add(136, -83).height(6).leaves("??0???1?????"),
            BirchConstraint::add(146, -88).height(6),
            BirchConstraint::add(152, -92).setFallen(true),
            BirchConstraint::add(151, -104).height(10),
        });
        return expectTrue("test5", cracker.testSeed(337212763ULL, input));
    }

    bool test6()
    {
        TreeCracker cracker(Version::v1_21_130, Biome::PLAINS);
        const auto input = cracker.groupByChunk({
            FancyOakConstraint::add(-1220, -1098),
        });
        return expectTrue("test6", cracker.testSeed(334ULL, input));
    }

    bool test7()
    {
        TreeCracker cracker(Version::v1_21_130, Biome::SAVANNA);
        const auto input = cracker.groupByChunk({
            AcaciaConstraint::add(1404, 1730).height(9),
            OakConstraint::add(1400, 1731).height(4),
        });
        return expectTrue("test7", cracker.testSeed(334ULL, input));
    }

    bool test8()
    {
        TreeCracker cracker(Version::v1_21_111, Biome::ICE_PLAINS);
        const auto input = cracker.groupByChunk({
            SpruceConstraint::add(-1817, 1116).height(9).setVine(true),
        });
        return expectTrue("test8", cracker.testSeed(334ULL, input));
    }

    bool test9()
    {
        TreeCracker cracker(Version::v1_21_111, Biome::TAIGA);
        const auto input = cracker.groupByChunk({
            SpruceConstraint::add(-917, 908).height(8).setVine(true),
            SpruceConstraint::add(-919, 904).height(8),
            PineConstraint::add(-927, 901).height(8),
        });
        return expectTrue("test9", cracker.testSeed(1234567890ULL, input));
    }

    bool test10()
    {
        TreeCracker cracker(Version::v1_21_111, Biome::TAIGA);
        const auto input = cracker.groupByChunk({
            SpruceConstraint::add(10, 10).height(4),
        });
        return expectTrue("test10", cracker.testSeed(235549ULL, input));
    }

    bool test11()
    {
        TreeCracker cracker(Version::v1_21_111, Biome::FOREST);
        const auto input = cracker.groupByChunk({
            BirchConstraint::add(2, 2).height(7).leaves("001?101?1011"),
            OakConstraint::add(12, 11).height(6).leaves("????????1111"),
        });
        return expectTrue("test11", cracker.testSeed(6776ULL, input));
    }

    bool test12()
    {
        TreeCracker cracker(Version::v1_21_2, Biome::TAIGA);
        const auto input = cracker.groupByChunk({
            SpruceConstraint::add(2515, 4589).height(6),
        });
        return expectTrue("test12", cracker.testSeed(static_cast<uint32_t>(103079215213ULL), input));
    }

    bool test13()
    {
        TreeCracker cracker(Version::v1_21_111, Biome::SNOWY_TAIGA);
        const auto input = cracker.groupByChunk({
            SpruceConstraint::add(2509, 4548).height(8),
            SpruceConstraint::add(2506, 4550).height(8),
            SpruceConstraint::add(2502, 4554).height(8),
            PineConstraint::add(2502, 4546).height(9),
        });
        return expectTrue("test13", cracker.testSeed(static_cast<uint32_t>(103079215213ULL), input));
    }

    bool test14()
    {
        TreeCracker cracker(Version::v1_21_111, Biome::TAIGA);
        const auto input = cracker.groupByChunk({
            SpruceConstraint::add(1364, 3198).height(5).setVine(true),
            SpruceConstraint::add(1364, 3189).height(7),
            PineConstraint::add(1373, 3192).height(11),
        });
        return expectTrue("test14", cracker.testSeed(static_cast<uint32_t>(103079215213ULL), input));
    }

    bool test15()
    {
        TreeCracker cracker(Version::v1_21_120, Biome::FOREST);
        const auto input = cracker.groupByChunk({
            OakConstraint::add(4, 2).height(4).leaves("0?0101111000"),
        });
        return expectTrue("test15", cracker.testSeed(5ULL, input));
    }

    bool test16()
    {
        TreeCracker cracker(Version::v1_21_120, Biome::FOREST);
        const auto input = cracker.groupByChunk({
            BirchConstraint::add(750, 166).height(5),
        });
        return expectTrue("test16", cracker.testSeed(123456ULL, input));
    }

    bool test17()
    {
        TreeCracker cracker(Version::v1_21_130, Biome::SAVANNA);
        const auto input = cracker.groupByChunk({
            OakConstraint::add(-190, -1993).leaves("?1??10??00??"),
            AcaciaConstraint::add(-211, -1956),
            AcaciaConstraint::add(-213, -1979),
            AcaciaConstraint::add(-85, -1995),
            AcaciaConstraint::add(-86, -2003),
        });
        return expectTrue("test17", cracker.testSeed(3628652711ULL, input));
    }

    bool test18()
    {
        TreeCracker cracker(Version::v1_21_130, Biome::CHERRY_GROVE);
        const auto input = cracker.groupByChunk({
            CherryConstraint::add(568, -897),
            CherryConstraint::add(567, -894),
            CherryConstraint::add(570, -887),
            CherryConstraint::add(578, -894),
        });
        return expectTrue("test18", cracker.testSeed(12345ULL, input));
    }

} // namespace

int main()
{
    const std::vector<TestCase> tests = {
        {"test1", test1},
        {"test2", test2},
        {"test3", test3},
        {"test4", test4},
        {"test5", test5},
        {"test6", test6},
        {"test7", test7},
        {"test8", test8},
        {"test9", test9},
        {"test10", test10},
        {"test11", test11},
        {"test12", test12},
        {"test13", test13},
        {"test14", test14},
        {"test15", test15},
        {"test16", test16},
        {"test17", test17},
        {"test18", test18},

    };

    int passed = 0;
    for (const auto &test : tests)
    {
        try
        {
            if (test.fn())
            {
                ++passed;
                std::cout << "[PASS] " << test.name << '\n';
            }
        }
        catch (const std::exception &e)
        {
            std::cerr << "[ERROR] " << test.name << ": " << e.what() << '\n';
        }
    }

    std::cout << passed << "/" << tests.size() << " tests passed\n";
    return passed == static_cast<int>(tests.size()) ? 0 : 1;
}
