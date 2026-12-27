#ifndef MOD_MYHOME_DEF_H
#define MOD_MYHOME_DEF_H

#include "Common.h"
#include "ObjectGuid.h"
#include "Weather.h"
#include <array>
#include <ctime>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace MyHome
{
    // =========================
    // 模块默认 Entry ID 定义
    // =========================
    constexpr uint32 NPC_MYHOME_STEWARD          = 202701;

    constexpr uint32 NPC_MYHOME_PET_CHICKEN      = 202702;
    constexpr uint32 NPC_MYHOME_PET_CRAB         = 202703;
    constexpr uint32 NPC_MYHOME_PET_PARROT       = 202704;
    constexpr uint32 NPC_MYHOME_PET_CAT          = 202705;

    constexpr uint32 NPC_MYHOME_PASTURE_CHICKEN  = 202706;
    constexpr uint32 NPC_MYHOME_PASTURE_SHEEP    = 202707;
    constexpr uint32 NPC_MYHOME_PASTURE_PIG      = 202708;

    constexpr uint32 GO_MYHOME_PLOT              = 405401;
    constexpr uint32 GO_MYHOME_CROP_STAGE_1      = 405402; // 刚种下
    constexpr uint32 GO_MYHOME_CROP_STAGE_2      = 405403; // 生长中 / 已浇水
    constexpr uint32 GO_MYHOME_CROP_STAGE_3      = 405404; // 已成熟
    constexpr uint32 GO_MYHOME_CROP_STAGE_4      = 405405; // 已枯萎

    constexpr uint32 GO_MYHOME_FERRY             = 405441;
    constexpr uint32 GO_MYHOME_BEACH_CLAM        = 405442;
    constexpr uint32 GO_MYHOME_BEACH_BOTTLE      = 405443;

    constexpr uint32 ITEM_MYHOME_HEARTHSTONE     = 405450;

    // 常用原生 3.3.5a 物品 ID（奖励/烹饪/种子消耗可选）
    constexpr uint32 ITEM_PEACEBLOOM             = 2447;
    constexpr uint32 ITEM_SILVERLEAF             = 765;
    constexpr uint32 ITEM_SUNGRASS               = 8838;
    constexpr uint32 ITEM_GOLDEN_SANSAM          = 13464;
    constexpr uint32 ITEM_ICE_THORN              = 36906;
    constexpr uint32 ITEM_FROST_LOTUS            = 36908;
    constexpr uint32 ITEM_SMALL_EGG              = 6889;
    constexpr uint32 ITEM_TENDER_WOLF_MEAT       = 12203;
    constexpr uint32 ITEM_JUNGLE_STEW_MEAT       = 27668;
    constexpr uint32 ITEM_CLAM_MEAT              = 5503;
    constexpr uint32 ITEM_REFRESHING_WATER       = 159;

    // 数量限制
    constexpr uint8 MAX_HOME_LEVEL               = 5;
    constexpr uint8 MAX_FARM_PLOTS               = 16;
    constexpr uint8 MAX_DECOR_SLOTS              = 6;
    constexpr uint8 MAX_SHOWCASE_SLOTS           = 4;
    constexpr uint8 MAX_PASTURE_ANIMALS          = 3;
    constexpr uint8 MAX_BEACH_NODES              = 3;
    constexpr uint8 FENCE_SEGMENT_COUNT          = 12;

    // 解锁分类
    enum UnlockCategory : uint8
    {
        UNLOCK_CAT_HOUSE  = 1,
        UNLOCK_CAT_FENCE  = 2,
        UNLOCK_CAT_DECOR  = 3,
        UNLOCK_CAT_BUNDLE = 4
    };

    // 作物生长阶段
    enum CropStage : uint8
    {
        CROP_STAGE_PLANTED  = 1,
        CROP_STAGE_GROWING  = 2,
        CROP_STAGE_MATURE   = 3,
        CROP_STAGE_WITHERED = 4
    };

    // =========================
    // 位置与配置
    // =========================
    struct HomePos
    {
        uint32 mapId = 1;
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        float o = 0.0f;
    };

    struct MyHomeConfig
    {
        bool enable = true;
        uint32 mapId = 1;
        uint32 areaId = 2317;
        uint32 phaseBase = 1000000000;

        bool requireUnlock = false;
        uint8 requireMinLevel = 1;
        uint32 unlockCostGold = 100;
        uint32 paidTokenItemId = 0;
        uint32 unlockTokenCost = 0;

        HomePos mainIslandPos = { 1, -11850.0f, -4550.0f, 15.0f, 0.0f };
        HomePos subIslandPos  = { 1, -11720.0f, -4680.0f, 15.0f, 0.0f };

        uint32 witherHours = 48;
        uint8 subIslandUnlockLevel = 3;
        uint32 companionBuffSpellId = 48161; // 真言术：韧（可配置为任意有益法术，0=不施放）
        uint32 hearthstoneItemId = ITEM_MYHOME_HEARTHSTONE;

        // 原生设施 Entry ID
        uint32 goMailboxEntry = 144129;
        uint32 goCampfireEntry = 144180;
        uint32 goAnvilEntry = 192628;
        uint32 goForgeEntry = 144133;
        uint32 npcDummyNormalEntry = 31144;
        uint32 npcDummyBossEntry = 31146;
        uint32 goFishSchool1Entry = 180683;
        uint32 goFishSchool2Entry = 180751;

        // 功能开关
        bool enableFacilities = true;
        bool enablePasture = true;
        bool enableBeachLoot = true;
        bool enableShowcase = true;
        bool enableWeatherMusic = true;
        bool enableVisit = true;
        bool debugLog = false;
    };

    // =========================
    // 数据库持久化结构
    // =========================
    struct HomePlotData
    {
        uint32 accountId = 0;
        uint8 slotId = 0;
        uint8 cropId = 0;
        uint64 plantedTime = 0;
        bool watered = false;
        bool friendWatered = false;
        uint8 growthStage = CROP_STAGE_PLANTED;
    };

    struct HomeAccountData
    {
        uint32 accountId = 0;
        bool unlocked = false;
        uint8 level = 1;
        uint32 coins = 0;

        uint8 houseStyle = 1;
        uint8 fenceStyle = 1;
        std::array<uint8, MAX_DECOR_SLOTS> decorSlots = { 0, 0, 0, 0, 0, 0 };

        uint32 companionEntry = NPC_MYHOME_PET_CHICKEN;
        uint32 companionIntimacy = 0;
        std::array<uint32, MAX_SHOWCASE_SLOTS> showcaseEntries = { 0, 0, 0, 0 };

        uint32 weatherId = WEATHER_STATE_FINE;
        uint32 musicId = 0;
        bool allowVisit = true;

        uint32 dailyResetDay = 0;
        uint8 dailyFarmCount = 0;
        bool dailyPetFed = false;
        uint8 dailyPastureFedMask = 0;
        uint8 dailyBeachMask = 0;
        bool dailyTaskClaimed = false;
        uint8 dailyFriendWaterCount = 0;

        std::unordered_map<uint8, HomePlotData> plots;
        std::unordered_set<uint16> unlocks; // (category << 8) | styleId
    };

    inline uint16 MakeUnlockKey(UnlockCategory cat, uint8 styleId)
    {
        return static_cast<uint16>((static_cast<uint16>(cat) << 8) | styleId);
    }

    // =========================
    // 运行时场景（按房主账号）
    // =========================
    struct ActiveHomeScene
    {
        uint32 ownerAccountId = 0;
        bool isFullScene = false; // false 表示未解锁，仅刷新管家供激活
        std::unordered_set<ObjectGuid> visitors;

        ObjectGuid stewardGuid;
        std::vector<ObjectGuid> spawnedGos;
        std::vector<ObjectGuid> spawnedCreatures;

        std::unordered_map<ObjectGuid, uint8> plotGoToSlot;
        std::unordered_map<uint8, ObjectGuid> plotSlotToGo;
        std::unordered_map<uint8, ObjectGuid> plotSlotToCropGo;
        std::unordered_map<ObjectGuid, uint8> beachGoToIdx;
        std::unordered_map<ObjectGuid, uint8> pastureCreatureToIdx;
    };

    // =========================
    // 静态玩法目录
    // =========================
    struct CropDef
    {
        uint8 id;
        char const* name;
        uint32 growSeconds;      // 基础成熟时长（秒）
        uint32 seedCostGold;     // 播种消耗金币（银币级别填0）
        uint32 rewardItemId;
        uint32 rewardItemCount;
        uint32 rewardCoins;      // 收获奖励家园币
        uint32 rewardGold;       // 收获奖励金币（金）
        uint8 minHomeLevel;
    };

    struct StyleDef
    {
        uint8 id;
        uint32 goEntry;
        char const* name;
        uint32 goldCost;         // 金币价格（0=不收金币）
        uint32 coinCost;         // 家园币价格（0=不收家园币）
        uint32 tokenCost;        // 付费代币价格（配置 PaidTokenItemId > 0 时生效）
        bool defaultUnlocked;
    };

    struct ThemeBundleDef
    {
        uint8 id;
        char const* name;
        char const* desc;
        uint8 houseStyleId;
        uint8 fenceStyleId;
        std::array<uint8, MAX_DECOR_SLOTS> decorStyleIds;
        uint32 goldCost;
        uint32 coinCost;
        uint32 tokenCost;        // 支持付费一键解锁整套主题
    };

    struct LevelUpgradeDef
    {
        uint8 targetLevel;
        uint8 plotCount;
        uint32 goldCost;
        uint32 coinCost;
        char const* unlockDesc;
    };

    struct CompanionPresetDef
    {
        uint32 entry;
        char const* name;
        uint32 minIntimacy;
    };

    struct PastureAnimalDef
    {
        uint8 idx;
        uint32 entry;
        char const* name;
        uint32 rewardItemId;
        uint32 rewardCount;
        uint32 rewardCoins;
    };

    struct WeatherDef
    {
        uint32 stateId;
        float intensity;
        char const* name;
    };

    struct MusicDef
    {
        uint32 musicId;
        char const* name;
    };

    inline std::vector<CropDef> const& GetCropCatalog()
    {
        static std::vector<CropDef> const catalog =
        {
            { 1, "海岛宁神花（1小时·日常速收）",   3600,  0,  ITEM_PEACEBLOOM,    4, 15,  2, 1 },
            { 2, "南海太阳草（2小时·炼金佳品）",   7200,  1,  ITEM_SUNGRASS,      4, 30,  5, 1 },
            { 3, "金棘黄金参（6小时·高产作物）",   21600, 3,  ITEM_GOLDEN_SANSAM, 5, 65, 12, 2 },
            { 4, "潮汐冰棘花（12小时·每日一熟）",  43200, 8,  ITEM_ICE_THORN,     5, 140, 25, 3 },
            { 5, "海岛霜莲花（24小时·稀世奇珍）",  86400, 20, ITEM_FROST_LOTUS,   2, 280, 50, 4 }
        };
        return catalog;
    }

    inline std::vector<StyleDef> const& GetHouseStyles()
    {
        static std::vector<StyleDef> const catalog =
        {
            { 1, 405411, "海岛探险帐篷",   0,    0,    0,  true  },
            { 2, 405412, "海盗大型营帐",   50,   120,  2,  false },
            { 3, 405413, "经典人类木屋",   150,  300,  5,  false },
            { 4, 405414, "农家庄园小屋",   200,  400,  6,  false },
            { 5, 405415, "双层海景豪宅",   500,  900,  12, false },
            { 6, 405416, "北地风情木屋",   350,  650,  8,  false },
            { 7, 405417, "翡翠精灵树屋",   800,  1400, 18, false },
            { 8, 405418, "铁匠大师工坊",   600,  1000, 15, false }
        };
        return catalog;
    }

    inline std::vector<StyleDef> const& GetFenceStyles()
    {
        static std::vector<StyleDef> const catalog =
        {
            { 1, 405421, "海盗木栅栏",     0,   0,   0, true  },
            { 2, 405422, "港口酒桶路障",   60,  150, 3, false },
            { 3, 405423, "狮像石柱围栏",   180, 400, 6, false },
            { 4, 405424, "烈焰火盆围栏",   260, 600, 9, false }
        };
        return catalog;
    }

    inline std::vector<StyleDef> const& GetDecorStyles()
    {
        static std::vector<StyleDef> const catalog =
        {
            { 1, 405431, "沉船藏宝箱",     30,  80,  1, false },
            { 2, 405432, "船长储物箱",     30,  80,  1, false },
            { 3, 405433, "港口木桶堆",     20,  50,  1, true  },
            { 4, 405434, "古老狮像",       100, 220, 4, false },
            { 5, 405435, "烈焰火盆",       80,  180, 3, false },
            { 6, 405436, "营地篝火",       40,  100, 2, true  },
            { 7, 405437, "农家木栅装饰",   25,  60,  1, true  },
            { 8, 405438, "探险小帐篷",     120, 260, 4, false }
        };
        return catalog;
    }

    inline std::vector<ThemeBundleDef> const& GetThemeBundles()
    {
        static std::vector<ThemeBundleDef> const catalog =
        {
            { 1, "海盗藏宝套装",   "海盗营帐+木栅+宝箱酒桶篝火",     2, 1, { 1, 2, 3, 6, 5, 1 }, 120,  280,  5  },
            { 2, "宁静田园套装",   "农家小屋+木栅+木桶篝火装饰",     4, 1, { 3, 6, 7, 3, 7, 2 }, 260,  550,  9  },
            { 3, "皇家庄园套装",   "双层豪宅+狮像围栏+狮像火盆宝箱", 5, 3, { 4, 5, 1, 4, 5, 2 }, 750,  1400, 18 },
            { 4, "翡翠秘境套装",   "精灵树屋+火盆围栏+火盆帐篷狮像", 7, 4, { 5, 8, 4, 5, 6, 8 }, 1100, 2000, 25 },
            { 5, "大师工坊套装",   "铁匠工坊+酒桶围栏+火盆木箱篝火", 8, 2, { 5, 2, 3, 6, 5, 2 }, 820,  1500, 20 }
        };
        return catalog;
    }

    inline std::vector<LevelUpgradeDef> const& GetLevelUpgrades()
    {
        static std::vector<LevelUpgradeDef> const catalog =
        {
            { 2, 8,  200,  300,  "8块农田 + 铁砧/熔炉/木桩 + 牧场家畜 + 2号展示位" },
            { 3, 12, 500,  800,  "12块农田 + 解锁副岛(赶海/私家渔场) + 3号展示位" },
            { 4, 14, 1000, 1500, "14块农田 + 首领级训练木桩 + 霜莲花种子 + 4号展示位" },
            { 5, 16, 2000, 3000, "16块满配农田 + 尊享海岛之主称号提示" }
        };
        return catalog;
    }

    inline std::vector<CompanionPresetDef> const& GetCompanionPresets()
    {
        static std::vector<CompanionPresetDef> const catalog =
        {
            { NPC_MYHOME_PET_CHICKEN, "元气小黄鸡",   0   },
            { NPC_MYHOME_PET_CRAB,    "沙滩寄居蟹",   20  },
            { NPC_MYHOME_PET_PARROT,  "南海小鹦鹉",   50  },
            { NPC_MYHOME_PET_CAT,     "橘色招财猫",   100 }
        };
        return catalog;
    }

    inline std::vector<PastureAnimalDef> const& GetPastureAnimals()
    {
        static std::vector<PastureAnimalDef> const catalog =
        {
            { 0, NPC_MYHOME_PASTURE_CHICKEN, "散养母鸡", ITEM_SMALL_EGG,        4, 10 },
            { 1, NPC_MYHOME_PASTURE_SHEEP,   "海岛绵羊", ITEM_TENDER_WOLF_MEAT, 3, 12 },
            { 2, NPC_MYHOME_PASTURE_PIG,     "南海香猪", ITEM_JUNGLE_STEW_MEAT, 3, 15 }
        };
        return catalog;
    }

    inline std::vector<WeatherDef> const& GetWeatherPresets()
    {
        static std::vector<WeatherDef> const catalog =
        {
            { WEATHER_STATE_FINE,          0.0f, "晴空万里" },
            { WEATHER_STATE_FOG,           0.6f, "海滨薄雾" },
            { WEATHER_STATE_LIGHT_RAIN,    0.5f, "热带细雨" },
            { WEATHER_STATE_HEAVY_RAIN,    0.9f, "南海暴雨" },
            { WEATHER_STATE_LIGHT_SNOW,    0.6f, "浪漫初雪" },
            { WEATHER_STATE_LIGHT_SANDSTORM, 0.5f, "金色沙风" },
            { WEATHER_STATE_THUNDERS,      0.8f, "雷鸣闪电" }
        };
        return catalog;
    }

    inline std::vector<MusicDef> const& GetMusicPresets()
    {
        static std::vector<MusicDef> const catalog =
        {
            { 0,     "默认海浪声（静音）" },
            { 7019,  "酒馆悠闲小调" },
            { 8455,  "达拉然静谧旋律" },
            { 12325, "灰熊丘陵风笛" },
            { 11810, "嚎风峡湾海风" },
            { 2532,  "藏宝海湾港湾" }
        };
        return catalog;
    }

    inline uint8 GetPlotCountForLevel(uint8 level)
    {
        switch (level)
        {
            case 1: return 4;
            case 2: return 8;
            case 3: return 12;
            case 4: return 14;
            default: return MAX_FARM_PLOTS;
        }
    }

    inline uint8 GetShowcaseCountForLevel(uint8 level)
    {
        return level >= MAX_SHOWCASE_SLOTS ? MAX_SHOWCASE_SLOTS : level;
    }

    inline CropDef const* FindCrop(uint8 cropId)
    {
        for (auto const& c : GetCropCatalog())
            if (c.id == cropId)
                return &c;
        return nullptr;
    }

    inline StyleDef const* FindStyle(UnlockCategory cat, uint8 styleId)
    {
        std::vector<StyleDef> const* list = nullptr;
        switch (cat)
        {
            case UNLOCK_CAT_HOUSE: list = &GetHouseStyles(); break;
            case UNLOCK_CAT_FENCE: list = &GetFenceStyles(); break;
            case UNLOCK_CAT_DECOR: list = &GetDecorStyles(); break;
            default: return nullptr;
        }
        for (auto const& s : *list)
            if (s.id == styleId)
                return &s;
        return nullptr;
    }

    inline ThemeBundleDef const* FindBundle(uint8 bundleId)
    {
        for (auto const& b : GetThemeBundles())
            if (b.id == bundleId)
                return &b;
        return nullptr;
    }
}

#endif // MOD_MYHOME_DEF_H
