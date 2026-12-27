// The boards this package ships, read the way the editor reads them: every
// platforms/<id>/<id>.json parses, names itself after its folder, points at a
// boot scene that is there, describes a screen and its size, asks only for
// packages this package requires, and passes the ESP-IDF builder's own checks
// (the chip and display bus reach a shell line, so a typo is refused there,
// not in a build log). A board added later is covered without a change here.
//
// The boot scenes themselves are checked by deki-editor's
// ShippedPlatformTemplates tests.

#include <gtest/gtest.h>

#include "editor/ESPIDFBuilder.h"

#include <deki-editor/build/PlatformConfig.h>
#include <deki/TypeId.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace DekiEditor;
namespace fs = std::filesystem;

namespace
{

const fs::path kPackage = DEKI_HELTEC_BOARDS_DIR;

std::string Read(const fs::path& p)
{
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::vector<fs::path> BoardFiles()
{
    std::vector<fs::path> files;
    for (const auto& dir : fs::directory_iterator(kPackage / "platforms"))
    {
        if (dir.is_directory())
        {
            files.push_back(dir.path() / (dir.path().filename().string() + ".json"));
        }
    }
    std::sort(files.begin(), files.end());
    return files;
}

std::vector<std::string> PackageRequires()
{
    const auto j = nlohmann::json::parse(Read(kPackage / "package.json"));
    return j.value("requires", std::vector<std::string>{});
}

}  // namespace

TEST(HeltecBoards, ThereAreBoards)
{
    EXPECT_GE(BoardFiles().size(), 1u);
}

TEST(HeltecBoards, EveryBoardLoadsAndPassesTheBuildersChecks)
{
    ESPIDFBuilder builder;
    const std::vector<std::string> requires_ = PackageRequires();
    for (const fs::path& file : BoardFiles())
    {
        SCOPED_TRACE(file.string());
        ASSERT_TRUE(fs::exists(file)) << "a board folder needs <id>/<id>.json";

        PlatformConfig config;
        ASSERT_TRUE(PlatformFromJson(Read(file), config));
        EXPECT_EQ(config.id, file.parent_path().filename().string());
        EXPECT_FALSE(config.displayName.empty());
        EXPECT_EQ(config.framework, "espidf");

        const std::vector<std::string> problems = builder.ValidatePlatform(config);
        for (const auto& p : problems)
        {
            ADD_FAILURE() << p;
        }

        EXPECT_GT(config.screenWidth, 0);
        EXPECT_GT(config.screenHeight, 0);
        // A panel cannot report its size; scenes lay out for small glass by it.
        EXPECT_GT(config.screenDiagonalInches, 0.0f);
        EXPECT_TRUE(config.colorFormat == "RGB565" || config.colorFormat == "RGB888" ||
                    config.colorFormat == "RGBA8888")
            << config.colorFormat;

        ASSERT_FALSE(config.bootScene.empty());
        EXPECT_TRUE(fs::exists(kPackage / config.bootScene)) << config.bootScene;

        for (const auto& pkg : config.requiresPackages)
        {
            EXPECT_NE(std::find(requires_.begin(), requires_.end(), pkg), requires_.end())
                << pkg << " is asked for by the board but not required by the package";
        }
    }
}

namespace
{

nlohmann::json T190Step(const std::string& type)
{
    const auto scene =
        nlohmann::json::parse(Read(kPackage / "platforms/heltec_vision_master_t190/boot.scene"));
    for (const auto& child : scene["objects"][0]["children"])
    {
        for (const auto& c : child["components"])
        {
            if (c["type"] == type)
            {
                return c["properties"];
            }
        }
    }
    return nlohmann::json();
}

}  // namespace

// Every step the Setup object lists is one of its children, named by the hash
// of its type: a wrong typeId does not fail, the step just never runs.
TEST(HeltecBoards, EveryBootStepIsListedWithItsType)
{
    const auto scene =
        nlohmann::json::parse(Read(kPackage / "platforms/heltec_vision_master_t190/boot.scene"));
    const auto& setup = scene["objects"][0];
    const auto& list = setup["components"][0]["properties"]["setupComponents"];
    ASSERT_EQ(list.size(), setup["children"].size());
    for (size_t i = 0; i < list.size(); ++i)
    {
        const auto& child = setup["children"][i];
        EXPECT_EQ(list[i]["id"], child["id"]);
        const std::string type = child["components"][0]["type"];
        EXPECT_EQ(list[i]["typeId"].get<uint32_t>(), Deki::HashString(type.c_str())) << type;
    }
}

// The wiring, from Heltec's schematic of the board (HT-VMT190 V0.5,
// 2024-06-19). A change here has to be checked against it.
TEST(HeltecBoards, T190PinsAreTheSchematics)
{
    const auto display = T190Step("DekiDisplay::DisplayPanelComponent");
    EXPECT_EQ(display["csPin"], 39);
    EXPECT_EQ(display["dcPin"], 47);
    EXPECT_EQ(display["rstPin"], 40);
    EXPECT_EQ(display["blPin"], 17);
    EXPECT_EQ(display["panelWidth"], 170);
    EXPECT_EQ(display["panelHeight"], 320);

    const auto bus = T190Step("DekiSpi::SPIBusComponent");
    EXPECT_EQ(bus["sclkPin"], 38);
    EXPECT_EQ(bus["mosiPin"], 48);

    const auto power = T190Step("DekiGpio::GpioPinSetup");
    EXPECT_EQ(power["pin"], 7);
    EXPECT_EQ(power["high"], false);

    const auto lora = T190Step("DekiLora::SX1262LoRaComponent");
    EXPECT_EQ(lora["csPin"], 8);
    EXPECT_EQ(lora["sckPin"], 9);
    EXPECT_EQ(lora["mosiPin"], 10);
    EXPECT_EQ(lora["misoPin"], 11);
    EXPECT_EQ(lora["resetPin"], 12);
    EXPECT_EQ(lora["busyPin"], 13);
    EXPECT_EQ(lora["dio1Pin"], 14);
    EXPECT_NE(lora["spiHost"], bus["spiHost"]);
}
