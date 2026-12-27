#include "HomeMgr.h"
#include "Chat.h"
#include "Config.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DatabaseEnv.h"
#include "GameObject.h"
#include "ItemTemplate.h"
#include "Log.h"
#include "Map.h"
#include "MapMgr.h"
#include "MiscPackets.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PetDefines.h"
#include "Player.h"
#include "Random.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>

using namespace Home;

namespace
{
    constexpr float PI_F = 3.14159265f;
    constexpr uint32 COPPER_PER_GOLD = 10000;

    std::array<char const*, 13> const VALID_POS_KEYS =
    {
        "main", "sub", "steward", "house", "farm", "fence",
        "ferry1", "ferry2", "stable", "pasture", "dummy", "beach", "fish"
    };

    HomePos OffsetPos(HomePos const& base, float dx, float dy, float dz, float o)
    {
        return { base.mapId, base.x + dx, base.y + dy, base.z + dz, o };
    }

    std::string GetLocalizedSpellName(SpellInfo const* si, Player* player)
    {
        if (!si)
            return "";
        LocaleConstant loc = player->GetSession()->GetSessionDbcLocale();
        if (loc < si->SpellName.size() && si->SpellName[loc] && si->SpellName[loc][0])
            return si->SpellName[loc];
        if (si->SpellName[LOCALE_enUS] && si->SpellName[LOCALE_enUS][0])
            return si->SpellName[LOCALE_enUS];
        return "";
    }
}

HomeMgr* HomeMgr::instance()
{
    static HomeMgr inst;
    return &inst;
}

bool HomeMgr::IsValidPosKey(std::string const& key)
{
    for (char const* k : VALID_POS_KEYS)
        if (key == k)
            return true;
    return false;
}

void HomeMgr::LoadConfig()
{
    _config.enable               = sConfigMgr->GetOption<bool>("Home.Enable", true);
    _config.mapId                = sConfigMgr->GetOption<uint32>("Home.MapId", 1);
    _config.areaId               = sConfigMgr->GetOption<uint32>("Home.AreaId", 2317);
    _config.phaseBase            = sConfigMgr->GetOption<uint32>("Home.PhaseBase", 1000000000);

    _config.requireUnlock        = sConfigMgr->GetOption<bool>("Home.RequireUnlock", false);
    _config.requireMinLevel      = static_cast<uint8>(sConfigMgr->GetOption<uint32>("Home.RequireMinLevel", 1));
    _config.unlockCostGold       = sConfigMgr->GetOption<uint32>("Home.UnlockCostGold", 100);
    _config.paidTokenItemId      = sConfigMgr->GetOption<uint32>("Home.PaidTokenItemId", 0);
    _config.unlockTokenCost      = sConfigMgr->GetOption<uint32>("Home.UnlockTokenCost", 0);

    _config.mainIslandPos.mapId  = _config.mapId;
    _config.mainIslandPos.x      = sConfigMgr->GetOption<float>("Home.MainIsland.X", -11850.0f);
    _config.mainIslandPos.y      = sConfigMgr->GetOption<float>("Home.MainIsland.Y", -4550.0f);
    _config.mainIslandPos.z      = sConfigMgr->GetOption<float>("Home.MainIsland.Z", 15.0f);
    _config.mainIslandPos.o      = sConfigMgr->GetOption<float>("Home.MainIsland.O", 0.0f);

    _config.subIslandPos.mapId   = _config.mapId;
    _config.subIslandPos.x       = sConfigMgr->GetOption<float>("Home.SubIsland.X", -11720.0f);
    _config.subIslandPos.y       = sConfigMgr->GetOption<float>("Home.SubIsland.Y", -4680.0f);
    _config.subIslandPos.z       = sConfigMgr->GetOption<float>("Home.SubIsland.Z", 15.0f);
    _config.subIslandPos.o       = sConfigMgr->GetOption<float>("Home.SubIsland.O", 0.0f);

    _config.witherHours          = sConfigMgr->GetOption<uint32>("Home.WitherHours", 48);
    _config.subIslandUnlockLevel = static_cast<uint8>(std::clamp<uint32>(sConfigMgr->GetOption<uint32>("Home.SubIslandUnlockLevel", 3), 1, MAX_HOME_LEVEL));
    _config.companionBuffSpellId = sConfigMgr->GetOption<uint32>("Home.CompanionBuffSpellId", 48161);
    _config.hearthstoneItemId    = sConfigMgr->GetOption<uint32>("Home.HearthstoneItemId", ITEM_HOME_HEARTHSTONE);

    _config.goMailboxEntry       = sConfigMgr->GetOption<uint32>("Home.Facility.MailboxEntry", 144129);
    _config.goCampfireEntry      = sConfigMgr->GetOption<uint32>("Home.Facility.CampfireEntry", 144180);
    _config.goAnvilEntry         = sConfigMgr->GetOption<uint32>("Home.Facility.AnvilEntry", 192628);
    _config.goForgeEntry         = sConfigMgr->GetOption<uint32>("Home.Facility.ForgeEntry", 144133);
    _config.npcDummyNormalEntry  = sConfigMgr->GetOption<uint32>("Home.Facility.DummyNormalEntry", 31144);
    _config.npcDummyBossEntry    = sConfigMgr->GetOption<uint32>("Home.Facility.DummyBossEntry", 31146);
    _config.goFishSchool1Entry   = sConfigMgr->GetOption<uint32>("Home.Facility.FishSchool1Entry", 180683);
    _config.goFishSchool2Entry   = sConfigMgr->GetOption<uint32>("Home.Facility.FishSchool2Entry", 180751);

    _config.enableFacilities     = sConfigMgr->GetOption<bool>("Home.EnableFacilities", true);
    _config.enablePasture        = sConfigMgr->GetOption<bool>("Home.EnablePasture", true);
    _config.enableBeachLoot      = sConfigMgr->GetOption<bool>("Home.EnableBeachLoot", true);
    _config.enableShowcase       = sConfigMgr->GetOption<bool>("Home.EnableShowcase", true);
    _config.enableWeatherMusic   = sConfigMgr->GetOption<bool>("Home.EnableWeatherMusic", true);
    _config.enableVisit          = sConfigMgr->GetOption<bool>("Home.EnableVisit", true);
    _config.debugLog             = sConfigMgr->GetOption<bool>("Home.DebugLog", false);

    if (_config.phaseBase < 100000)
        _config.phaseBase = 1000000000;
}

void HomeMgr::EnsureTables()
{
    CharacterDatabase.Execute(R"(
        CREATE TABLE IF NOT EXISTS `模块_家园_账号信息` (
          `account_id` INT UNSIGNED NOT NULL,
          `是否已激活` TINYINT UNSIGNED NOT NULL DEFAULT 0,
          `家园等级` TINYINT UNSIGNED NOT NULL DEFAULT 1,
          `家园币` INT UNSIGNED NOT NULL DEFAULT 0,
          `房屋样式` TINYINT UNSIGNED NOT NULL DEFAULT 1,
          `围栏样式` TINYINT UNSIGNED NOT NULL DEFAULT 1,
          `装饰槽位` VARCHAR(64) NOT NULL DEFAULT '0,0,0,0,0,0',
          `伴侣宠物编号` INT UNSIGNED NOT NULL DEFAULT 202702,
          `宠物好感度` INT UNSIGNED NOT NULL DEFAULT 0,
          `展示槽位` VARCHAR(128) NOT NULL DEFAULT '0,0,0,0',
          `天气编号` INT UNSIGNED NOT NULL DEFAULT 0,
          `音乐编号` INT UNSIGNED NOT NULL DEFAULT 0,
          `允许串门` TINYINT UNSIGNED NOT NULL DEFAULT 1,
          `每日重置天数` INT UNSIGNED NOT NULL DEFAULT 0,
          `今日收获次数` TINYINT UNSIGNED NOT NULL DEFAULT 0,
          `今日已喂宠` TINYINT UNSIGNED NOT NULL DEFAULT 0,
          `今日牧场喂养掩码` TINYINT UNSIGNED NOT NULL DEFAULT 0,
          `今日赶海拾取掩码` TINYINT UNSIGNED NOT NULL DEFAULT 0,
          `今日日常已领` TINYINT UNSIGNED NOT NULL DEFAULT 0,
          `今日帮浇次数` TINYINT UNSIGNED NOT NULL DEFAULT 0,
          PRIMARY KEY (`account_id`)
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='家园模块-账号共享信息';
    )");

    CharacterDatabase.Execute(R"(
        CREATE TABLE IF NOT EXISTS `模块_家园_农田地块` (
          `account_id` INT UNSIGNED NOT NULL,
          `地块编号` TINYINT UNSIGNED NOT NULL,
          `作物编号` TINYINT UNSIGNED NOT NULL DEFAULT 1,
          `种植时间` BIGINT UNSIGNED NOT NULL DEFAULT 0,
          `是否已浇水` TINYINT UNSIGNED NOT NULL DEFAULT 0,
          `好友已浇水` TINYINT UNSIGNED NOT NULL DEFAULT 0,
          `生长阶段` TINYINT UNSIGNED NOT NULL DEFAULT 1,
          PRIMARY KEY (`account_id`, `地块编号`)
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='家园模块-农田地块状态';
    )");

    CharacterDatabase.Execute(R"(
        CREATE TABLE IF NOT EXISTS `模块_家园_已解锁外观` (
          `account_id` INT UNSIGNED NOT NULL,
          `外观分类` TINYINT UNSIGNED NOT NULL,
          `样式编号` TINYINT UNSIGNED NOT NULL,
          PRIMARY KEY (`account_id`, `外观分类`, `样式编号`)
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='家园模块-已解锁外观与套装';
    )");

    CharacterDatabase.Execute(R"(
        CREATE TABLE IF NOT EXISTS `模块_家园_坐标锚点` (
          `锚点名称` VARCHAR(32) NOT NULL,
          `map_id` INT UNSIGNED NOT NULL DEFAULT 1,
          `x` FLOAT NOT NULL DEFAULT 0,
          `y` FLOAT NOT NULL DEFAULT 0,
          `z` FLOAT NOT NULL DEFAULT 0,
          `o` FLOAT NOT NULL DEFAULT 0,
          PRIMARY KEY (`锚点名称`)
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='家园模块-校准坐标锚点';
    )");
}

void HomeMgr::LoadPositionsFromDB()
{
    _positions.clear();
    QueryResult res = CharacterDatabase.Query("SELECT `锚点名称`, `map_id`, `x`, `y`, `z`, `o` FROM `模块_家园_坐标锚点`");
    if (!res)
        return;

    do
    {
        Field* f = res->Fetch();
        std::string key = f[0].Get<std::string>();
        HomePos pos;
        pos.mapId = f[1].Get<uint32>();
        pos.x = f[2].Get<float>();
        pos.y = f[3].Get<float>();
        pos.z = f[4].Get<float>();
        pos.o = f[5].Get<float>();
        _positions[key] = pos;
    } while (res->NextRow());
}

void HomeMgr::SavePosition(std::string const& key, HomePos const& pos)
{
    if (!IsValidPosKey(key))
        return;

    _positions[key] = pos;
    std::ostringstream oss;
    oss << "REPLACE INTO `模块_家园_坐标锚点` (`锚点名称`, `map_id`, `x`, `y`, `z`, `o`) VALUES ('"
        << key << "', " << pos.mapId << ", " << pos.x << ", " << pos.y << ", " << pos.z << ", " << pos.o << ")";
    CharacterDatabase.Execute(oss.str());
}

HomePos HomeMgr::GetAnchorPos(std::string const& key) const
{
    auto it = _positions.find(key);
    if (it != _positions.end())
        return it->second;

    HomePos mainBase = _config.mainIslandPos;
    auto mit = _positions.find("main");
    if (mit != _positions.end())
        mainBase = mit->second;

    HomePos subBase = _config.subIslandPos;
    auto sit = _positions.find("sub");
    if (sit != _positions.end())
        subBase = sit->second;

    if (key == "main")    return mainBase;
    if (key == "sub")     return subBase;
    if (key == "steward") return OffsetPos(mainBase,  3.5f,  2.5f, 0.0f, PI_F);
    if (key == "house")   return OffsetPos(mainBase,  0.0f, 16.0f, 0.0f, -PI_F * 0.5f);
    if (key == "fence")   return OffsetPos(mainBase,  0.0f,  5.0f, 0.0f, 0.0f);
    if (key == "farm")    return OffsetPos(mainBase, -6.0f, -6.0f, 0.0f, 0.0f);
    if (key == "ferry1")  return OffsetPos(mainBase, 16.0f, -2.0f, 0.0f, 0.0f);
    if (key == "ferry2")  return OffsetPos(subBase,  -6.0f,  0.0f, 0.0f, PI_F);
    if (key == "stable")  return OffsetPos(mainBase, -12.0f, 8.0f, 0.0f, 0.0f);
    if (key == "pasture") return OffsetPos(mainBase, 11.0f,  8.0f, 0.0f, PI_F);
    if (key == "dummy")   return OffsetPos(mainBase, 10.0f, -9.0f, 0.0f, PI_F * 0.5f);
    if (key == "beach")   return OffsetPos(subBase,   8.0f, -4.0f, 0.0f, 0.0f);
    if (key == "fish")    return OffsetPos(subBase,  12.0f,  8.0f, 0.0f, 0.0f);
    return mainBase;
}

uint32 HomeMgr::GetCurrentDayIndex() const
{
    // 按 UTC+8（北京时间）自然日切换
    return static_cast<uint32>((std::time(nullptr) + 8 * 3600) / 86400);
}

void HomeMgr::CheckDailyReset(HomeAccountData& acc)
{
    uint32 today = GetCurrentDayIndex();
    if (acc.dailyResetDay == today)
        return;

    acc.dailyResetDay = today;
    acc.dailyFarmCount = 0;
    acc.dailyPetFed = false;
    acc.dailyPastureFedMask = 0;
    acc.dailyBeachMask = 0;
    acc.dailyTaskClaimed = false;
    acc.dailyFriendWaterCount = 0;
    SaveAccount(acc);
}

HomeAccountData& HomeMgr::GetOrLoadAccount(uint32 accountId)
{
    auto it = _accounts.find(accountId);
    if (it != _accounts.end())
    {
        CheckDailyReset(it->second);
        return it->second;
    }

    HomeAccountData acc;
    acc.accountId = accountId;

    QueryResult res = CharacterDatabase.Query(
        "SELECT `是否已激活`, `家园等级`, `家园币`, `房屋样式`, `围栏样式`, `装饰槽位`, "
        "`伴侣宠物编号`, `宠物好感度`, `展示槽位`, `天气编号`, `音乐编号`, `允许串门`, "
        "`每日重置天数`, `今日收获次数`, `今日已喂宠`, `今日牧场喂养掩码`, `今日赶海拾取掩码`, "
        "`今日日常已领`, `今日帮浇次数` "
        "FROM `模块_家园_账号信息` WHERE `account_id` = " + std::to_string(accountId));

    if (res)
    {
        Field* f = res->Fetch();
        acc.unlocked             = f[0].Get<uint8>() != 0;
        acc.level                = std::clamp<uint8>(f[1].Get<uint8>(), 1, MAX_HOME_LEVEL);
        acc.coins                = f[2].Get<uint32>();
        acc.houseStyle           = f[3].Get<uint8>();
        acc.fenceStyle           = f[4].Get<uint8>();

        std::string decorStr = f[5].Get<std::string>();
        {
            std::istringstream ss(decorStr);
            std::string tok;
            for (size_t i = 0; i < MAX_DECOR_SLOTS && std::getline(ss, tok, ','); ++i)
                acc.decorSlots[i] = static_cast<uint8>(std::strtoul(tok.c_str(), nullptr, 10));
        }

        acc.companionEntry       = f[6].Get<uint32>();
        acc.companionIntimacy    = f[7].Get<uint32>();

        std::string showStr = f[8].Get<std::string>();
        {
            std::istringstream ss(showStr);
            std::string tok;
            for (size_t i = 0; i < MAX_SHOWCASE_SLOTS && std::getline(ss, tok, ','); ++i)
                acc.showcaseEntries[i] = static_cast<uint32>(std::strtoul(tok.c_str(), nullptr, 10));
        }

        acc.weatherId            = f[9].Get<uint32>();
        acc.musicId              = f[10].Get<uint32>();
        acc.allowVisit           = f[11].Get<uint8>() != 0;
        acc.dailyResetDay        = f[12].Get<uint32>();
        acc.dailyFarmCount       = f[13].Get<uint8>();
        acc.dailyPetFed          = f[14].Get<uint8>() != 0;
        acc.dailyPastureFedMask  = f[15].Get<uint8>();
        acc.dailyBeachMask       = f[16].Get<uint8>();
        acc.dailyTaskClaimed     = f[17].Get<uint8>() != 0;
        acc.dailyFriendWaterCount = f[18].Get<uint8>();
    }
    else
    {
        acc.unlocked = !_config.requireUnlock;
        acc.dailyResetDay = GetCurrentDayIndex();
        SaveAccount(acc);
    }

    if (QueryResult pres = CharacterDatabase.Query(
            "SELECT `地块编号`, `作物编号`, `种植时间`, `是否已浇水`, `好友已浇水`, `生长阶段` "
            "FROM `模块_家园_农田地块` WHERE `account_id` = " + std::to_string(accountId)))
    {
        do
        {
            Field* f = pres->Fetch();
            HomePlotData p;
            p.accountId     = accountId;
            p.slotId        = f[0].Get<uint8>();
            p.cropId        = f[1].Get<uint8>();
            p.plantedTime   = f[2].Get<uint64>();
            p.watered       = f[3].Get<uint8>() != 0;
            p.friendWatered = f[4].Get<uint8>() != 0;
            p.growthStage   = f[5].Get<uint8>();
            acc.plots[p.slotId] = p;
        } while (pres->NextRow());
    }

    if (QueryResult ures = CharacterDatabase.Query(
            "SELECT `外观分类`, `样式编号` FROM `模块_家园_已解锁外观` WHERE `account_id` = " + std::to_string(accountId)))
    {
        do
        {
            Field* f = ures->Fetch();
            acc.unlocks.insert(MakeUnlockKey(static_cast<UnlockCategory>(f[0].Get<uint8>()), f[1].Get<uint8>()));
        } while (ures->NextRow());
    }

    auto [insIt, _] = _accounts.emplace(accountId, std::move(acc));
    CheckDailyReset(insIt->second);
    return insIt->second;
}

void HomeMgr::SaveAccount(HomeAccountData const& acc)
{
    std::ostringstream decorSs;
    for (size_t i = 0; i < MAX_DECOR_SLOTS; ++i)
    {
        if (i) decorSs << ',';
        decorSs << static_cast<uint32>(acc.decorSlots[i]);
    }

    std::ostringstream showSs;
    for (size_t i = 0; i < MAX_SHOWCASE_SLOTS; ++i)
    {
        if (i) showSs << ',';
        showSs << acc.showcaseEntries[i];
    }

    std::ostringstream oss;
    oss << "REPLACE INTO `模块_家园_账号信息` ("
        << "`account_id`, `是否已激活`, `家园等级`, `家园币`, `房屋样式`, `围栏样式`, `装饰槽位`, "
        << "`伴侣宠物编号`, `宠物好感度`, `展示槽位`, `天气编号`, `音乐编号`, `允许串门`, "
        << "`每日重置天数`, `今日收获次数`, `今日已喂宠`, `今日牧场喂养掩码`, `今日赶海拾取掩码`, "
        << "`今日日常已领`, `今日帮浇次数`) VALUES ("
        << acc.accountId << ", "
        << (acc.unlocked ? 1 : 0) << ", "
        << static_cast<uint32>(acc.level) << ", "
        << acc.coins << ", "
        << static_cast<uint32>(acc.houseStyle) << ", "
        << static_cast<uint32>(acc.fenceStyle) << ", '"
        << decorSs.str() << "', "
        << acc.companionEntry << ", "
        << acc.companionIntimacy << ", '"
        << showSs.str() << "', "
        << acc.weatherId << ", "
        << acc.musicId << ", "
        << (acc.allowVisit ? 1 : 0) << ", "
        << acc.dailyResetDay << ", "
        << static_cast<uint32>(acc.dailyFarmCount) << ", "
        << (acc.dailyPetFed ? 1 : 0) << ", "
        << static_cast<uint32>(acc.dailyPastureFedMask) << ", "
        << static_cast<uint32>(acc.dailyBeachMask) << ", "
        << (acc.dailyTaskClaimed ? 1 : 0) << ", "
        << static_cast<uint32>(acc.dailyFriendWaterCount) << ")";
    CharacterDatabase.Execute(oss.str());
}

void HomeMgr::SavePlot(HomePlotData const& plot)
{
    std::ostringstream oss;
    oss << "REPLACE INTO `模块_家园_农田地块` ("
        << "`account_id`, `地块编号`, `作物编号`, `种植时间`, `是否已浇水`, `好友已浇水`, `生长阶段`) VALUES ("
        << plot.accountId << ", "
        << static_cast<uint32>(plot.slotId) << ", "
        << static_cast<uint32>(plot.cropId) << ", "
        << plot.plantedTime << ", "
        << (plot.watered ? 1 : 0) << ", "
        << (plot.friendWatered ? 1 : 0) << ", "
        << static_cast<uint32>(plot.growthStage) << ")";
    CharacterDatabase.Execute(oss.str());
}

void HomeMgr::DeletePlot(uint32 accountId, uint8 slotId)
{
    CharacterDatabase.Execute(
        "DELETE FROM `模块_家园_农田地块` WHERE `account_id` = " + std::to_string(accountId) +
        " AND `地块编号` = " + std::to_string(slotId));
}

bool HomeMgr::HasUnlock(HomeAccountData const& acc, UnlockCategory cat, uint8 styleId) const
{
    if (cat != UNLOCK_CAT_BUNDLE)
    {
        if (StyleDef const* s = FindStyle(cat, styleId))
            if (s->defaultUnlocked)
                return true;
    }
    return acc.unlocks.count(MakeUnlockKey(cat, styleId)) > 0;
}

void HomeMgr::AddUnlock(HomeAccountData& acc, UnlockCategory cat, uint8 styleId)
{
    acc.unlocks.insert(MakeUnlockKey(cat, styleId));
    CharacterDatabase.Execute(
        "REPLACE INTO `模块_家园_已解锁外观` (`account_id`, `外观分类`, `样式编号`) VALUES (" +
        std::to_string(acc.accountId) + ", " + std::to_string(static_cast<uint32>(cat)) + ", " + std::to_string(styleId) + ")");
}

void HomeMgr::SendMsg(Player* player, std::string const& msg) const
{
    if (player && player->GetSession())
        ChatHandler(player->GetSession()).PSendSysMessage("|cff33ccff[南海家园]|r " + msg);
}

std::string HomeMgr::GetTokenItemName() const
{
    if (_config.paidTokenItemId == 0)
        return "付费代币";
    if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(_config.paidTokenItemId))
        if (!proto->Name1.empty())
            return proto->Name1;
    return "代币#" + std::to_string(_config.paidTokenItemId);
}

std::string HomeMgr::FormatCost(uint32 goldCost, uint32 coinCost, uint32 tokenCost) const
{
    std::ostringstream oss;
    bool first = true;
    if (goldCost > 0)
    {
        oss << goldCost << "金";
        first = false;
    }
    if (coinCost > 0)
    {
        if (!first) oss << "+";
        oss << coinCost << "家园币";
        first = false;
    }
    if (_config.paidTokenItemId > 0 && tokenCost > 0)
    {
        if (!first) oss << " 或 ";
        oss << tokenCost << "×" << GetTokenItemName();
    }
    std::string s = oss.str();
    return s.empty() ? "免费" : s;
}

bool HomeMgr::TryPay(Player* player, HomeAccountData& acc, uint32 goldCost, uint32 coinCost, uint32 tokenCost, bool usePaidToken, std::string const& reason)
{
    if (!player)
        return false;

    if (usePaidToken)
    {
        if (_config.paidTokenItemId == 0 || tokenCost == 0)
        {
            SendMsg(player, "当前服务器未开启代币支付，请使用游戏内货币。");
            return false;
        }
        if (!player->HasItemCount(_config.paidTokenItemId, tokenCost))
        {
            SendMsg(player, "你的[" + GetTokenItemName() + "]不足（需要 " + std::to_string(tokenCost) + " 个）。");
            return false;
        }
        player->DestroyItemCount(_config.paidTokenItemId, tokenCost, true);
        if (_config.debugLog)
            LOG_INFO("module", "Home: account {} paid {} token(s) for {}", acc.accountId, tokenCost, reason);
        return true;
    }

    uint32 copperCost = (goldCost > 200000U) ? (200000U * COPPER_PER_GOLD) : (goldCost * COPPER_PER_GOLD);
    if (copperCost > 0 && !player->HasEnoughMoney(copperCost))
    {
        SendMsg(player, "金币不足（需要 " + std::to_string(goldCost) + " 金）。");
        return false;
    }
    if (coinCost > 0 && acc.coins < coinCost)
    {
        SendMsg(player, "家园币不足（需要 " + std::to_string(coinCost) + " 家园币，当前 " + std::to_string(acc.coins) + "）。");
        return false;
    }

    if (copperCost > 0)
        player->ModifyMoney(-static_cast<int32>(copperCost));
    if (coinCost > 0)
        acc.coins -= coinCost;
    if (_config.debugLog)
        LOG_INFO("module", "Home: account {} paid {}g + {} coins for {}", acc.accountId, goldCost, coinCost, reason);
    return true;
}

float HomeMgr::SnapToGround(Map* map, uint32 phaseMask, float x, float y, float fallbackZ) const
{
    if (!map)
        return fallbackZ;
    float gz = map->GetHeight(phaseMask, x, y, fallbackZ + 8.0f, true);
    if (gz > INVALID_HEIGHT + 1.0f && std::fabs(gz - fallbackZ) < 40.0f)
        return gz;
    return fallbackZ;
}

GameObject* HomeMgr::SpawnHomeGameObject(Map* map, uint32 phaseMask, uint32 entry, float x, float y, float z, float o)
{
    if (!map || entry == 0)
        return nullptr;

    GameObjectTemplate const* goinfo = sObjectMgr->GetGameObjectTemplate(entry);
    if (!goinfo)
    {
        LOG_ERROR("module", "Home: gameobject_template {} not found!", entry);
        return nullptr;
    }

    GameObject* go = new GameObject();
    G3D::Quat rot(0.0f, 0.0f, std::sin(o * 0.5f), std::cos(o * 0.5f));
    if (!go->Create(map->GenerateLowGuid<HighGuid::GameObject>(), entry, map, phaseMask, x, y, z, o, rot, 100, GO_STATE_READY))
    {
        delete go;
        return nullptr;
    }

    go->SetRespawnTime(0);
    go->SetSpawnedByDefault(false);
    map->AddToMap(go);
    return go;
}

Creature* HomeMgr::SpawnHomeCreature(Map* map, uint32 phaseMask, uint32 entry, float x, float y, float z, float o, bool isDummy)
{
    if (!map || entry == 0)
        return nullptr;

    if (!sObjectMgr->GetCreatureTemplate(entry))
    {
        LOG_ERROR("module", "Home: creature_template {} not found!", entry);
        return nullptr;
    }

    Position pos(x, y, z, o);
    Creature* cr = map->SummonCreature(entry, pos, nullptr, 0, nullptr, 0, 0, false);
    if (!cr)
        return nullptr;

    cr->SetPhaseMask(phaseMask, true);
    cr->SetReactState(REACT_PASSIVE);
    if (!isDummy)
    {
        cr->SetImmuneToAll(true);
        cr->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
    }
    return cr;
}

uint32 HomeMgr::GetCropGoEntry(uint8 stage) const
{
    switch (stage)
    {
        case CROP_STAGE_PLANTED:  return GO_HOME_CROP_STAGE_1;
        case CROP_STAGE_GROWING:  return GO_HOME_CROP_STAGE_2;
        case CROP_STAGE_MATURE:   return GO_HOME_CROP_STAGE_3;
        case CROP_STAGE_WITHERED: return GO_HOME_CROP_STAGE_4;
        default: return GO_HOME_CROP_STAGE_1;
    }
}

uint32 HomeMgr::CalcEffectiveGrowSeconds(HomePlotData const& plot, CropDef const* crop) const
{
    if (!crop)
        return 3600;
    float factor = 1.0f;
    if (plot.watered)
        factor -= 0.25f;
    if (plot.friendWatered)
        factor -= 0.10f;
    return static_cast<uint32>(crop->growSeconds * std::max(0.5f, factor));
}

bool HomeMgr::EvaluatePlotGrowth(HomePlotData& plot, time_t now) const
{
    CropDef const* crop = FindCrop(plot.cropId);
    if (!crop)
        return false;

    uint8 oldStage = plot.growthStage;
    uint32 growSec = CalcEffectiveGrowSeconds(plot, crop);
    uint64 matureAt = plot.plantedTime + growSec;
    uint64 witherAt = _config.witherHours > 0 ? matureAt + static_cast<uint64>(_config.witherHours) * 3600ULL : 0;

    if (static_cast<uint64>(now) >= matureAt)
    {
        if (witherAt > 0 && static_cast<uint64>(now) >= witherAt)
            plot.growthStage = CROP_STAGE_WITHERED;
        else
            plot.growthStage = CROP_STAGE_MATURE;
    }
    else
    {
        plot.growthStage = plot.watered ? CROP_STAGE_GROWING : CROP_STAGE_PLANTED;
    }

    return plot.growthStage != oldStage;
}

uint32 HomeMgr::GetPlotRemainingSeconds(HomePlotData const& plot, time_t now) const
{
    CropDef const* crop = FindCrop(plot.cropId);
    if (!crop)
        return 0;
    uint64 matureAt = plot.plantedTime + CalcEffectiveGrowSeconds(plot, crop);
    if (static_cast<uint64>(now) >= matureAt)
        return 0;
    return static_cast<uint32>(matureAt - static_cast<uint64>(now));
}

std::string HomeMgr::FormatRemainingTime(uint32 seconds) const
{
    if (seconds == 0)
        return "已成熟";
    uint32 h = seconds / 3600;
    uint32 m = (seconds % 3600) / 60;
    uint32 s = seconds % 60;
    std::ostringstream oss;
    if (h > 0) oss << h << "小时";
    if (m > 0 || h > 0) oss << m << "分";
    oss << s << "秒";
    return oss.str();
}

void HomeMgr::SpawnHomeScene(uint32 ownerAccountId, Map* map)
{
    if (!map)
        return;

    auto existingIt = _activeScenes.find(ownerAccountId);
    if (existingIt != _activeScenes.end() &&
        (!existingIt->second.spawnedGos.empty() || !existingIt->second.spawnedCreatures.empty()))
    {
        std::unordered_set<ObjectGuid> savedVisitors = existingIt->second.visitors;
        DespawnHomeScene(ownerAccountId, map);
        _activeScenes[ownerAccountId].visitors = std::move(savedVisitors);
    }

    HomeAccountData& acc = GetOrLoadAccount(ownerAccountId);
    ActiveHomeScene& scene = _activeScenes[ownerAccountId];
    scene.ownerAccountId = ownerAccountId;
    scene.isFullScene = acc.unlocked;

    uint32 phaseMask = GetHomePhaseMask(ownerAccountId);

    // 始终生成家园管家 NPC（未解锁时也能对话激活）
    HomePos stewardPos = GetAnchorPos("steward");
    stewardPos.z = SnapToGround(map, phaseMask, stewardPos.x, stewardPos.y, stewardPos.z);
    if (Creature* steward = SpawnHomeCreature(map, phaseMask, NPC_HOME_STEWARD, stewardPos.x, stewardPos.y, stewardPos.z, stewardPos.o))
    {
        scene.stewardGuid = steward->GetGUID();
        scene.spawnedCreatures.push_back(steward->GetGUID());
    }

    if (!acc.unlocked)
        return;

    // 1. 主宅建筑
    if (StyleDef const* house = FindStyle(UNLOCK_CAT_HOUSE, acc.houseStyle))
    {
        HomePos hp = GetAnchorPos("house");
        hp.z = SnapToGround(map, phaseMask, hp.x, hp.y, hp.z);
        if (GameObject* go = SpawnHomeGameObject(map, phaseMask, house->goEntry, hp.x, hp.y, hp.z, hp.o))
            scene.spawnedGos.push_back(go->GetGUID());
    }

    // 2. 院落围栏（12段环形布置，留正面入口缺口）
    if (acc.fenceStyle > 0)
    {
        if (StyleDef const* fence = FindStyle(UNLOCK_CAT_FENCE, acc.fenceStyle))
        {
            HomePos fc = GetAnchorPos("fence");
            float radius = 16.0f;
            for (uint8 i = 0; i < FENCE_SEGMENT_COUNT; ++i)
            {
                if (i == 9) continue; // 南侧留入口通道
                float angle = (2.0f * PI_F * i) / FENCE_SEGMENT_COUNT;
                float fx = fc.x + std::cos(angle) * radius;
                float fy = fc.y + std::sin(angle) * radius;
                float fz = SnapToGround(map, phaseMask, fx, fy, fc.z);
                float fo = angle + PI_F * 0.5f;
                if (GameObject* go = SpawnHomeGameObject(map, phaseMask, fence->goEntry, fx, fy, fz, fo))
                    scene.spawnedGos.push_back(go->GetGUID());
            }
        }
    }

    // 3. 6 个院落自由摆件槽位
    HomePos mainPos = GetAnchorPos("main");
    static std::array<std::pair<float, float>, MAX_DECOR_SLOTS> const decorOffsets = {{
        { -5.0f,  10.0f }, {  5.0f,  10.0f },
        { -8.0f,   2.0f }, {  8.0f,   2.0f },
        { -5.0f,  -2.0f }, {  5.0f,  -2.0f }
    }};
    for (uint8 i = 0; i < MAX_DECOR_SLOTS; ++i)
    {
        if (acc.decorSlots[i] == 0)
            continue;
        if (StyleDef const* decor = FindStyle(UNLOCK_CAT_DECOR, acc.decorSlots[i]))
        {
            float dx = mainPos.x + decorOffsets[i].first;
            float dy = mainPos.y + decorOffsets[i].second;
            float dz = SnapToGround(map, phaseMask, dx, dy, mainPos.z);
            if (GameObject* go = SpawnHomeGameObject(map, phaseMask, decor->goEntry, dx, dy, dz, mainPos.o))
                scene.spawnedGos.push_back(go->GetGUID());
        }
    }

    // 4. 农田地块与作物（4列规整网格）
    HomePos farmPos = GetAnchorPos("farm");
    uint8 plotCount = GetPlotCountForLevel(acc.level);
    time_t now = std::time(nullptr);
    for (uint8 slot = 1; slot <= plotCount; ++slot)
    {
        uint8 idx = slot - 1;
        uint8 row = idx / 4;
        uint8 col = idx % 4;
        float px = farmPos.x + col * 3.8f;
        float py = farmPos.y - row * 3.8f;
        float pz = SnapToGround(map, phaseMask, px, py, farmPos.z);

        if (GameObject* plotGo = SpawnHomeGameObject(map, phaseMask, GO_HOME_PLOT, px, py, pz, 0.0f))
        {
            scene.spawnedGos.push_back(plotGo->GetGUID());
            scene.plotGoToSlot[plotGo->GetGUID()] = slot;
            scene.plotSlotToGo[slot] = plotGo->GetGUID();

            auto pit = acc.plots.find(slot);
            if (pit != acc.plots.end())
            {
                if (EvaluatePlotGrowth(pit->second, now))
                    SavePlot(pit->second);

                uint32 cropEntry = GetCropGoEntry(pit->second.growthStage);
                if (GameObject* cropGo = SpawnHomeGameObject(map, phaseMask, cropEntry, px, py, pz + 0.25f, 0.0f))
                {
                    cropGo->SetGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
                    scene.spawnedGos.push_back(cropGo->GetGUID());
                    scene.plotSlotToCropGo[slot] = cropGo->GetGUID();
                }
            }
        }
    }

    // 5. 便民设施（随家园等级解锁）
    if (_config.enableFacilities)
    {
        float mbx = mainPos.x + 6.0f, mby = mainPos.y + 4.0f;
        if (GameObject* mb = SpawnHomeGameObject(map, phaseMask, _config.goMailboxEntry, mbx, mby, SnapToGround(map, phaseMask, mbx, mby, mainPos.z), mainPos.o))
            scene.spawnedGos.push_back(mb->GetGUID());

        float cfx = mainPos.x + 1.5f, cfy = mainPos.y - 1.5f;
        if (GameObject* cf = SpawnHomeGameObject(map, phaseMask, _config.goCampfireEntry, cfx, cfy, SnapToGround(map, phaseMask, cfx, cfy, mainPos.z), 0.0f))
            scene.spawnedGos.push_back(cf->GetGUID());

        if (acc.level >= 2)
        {
            HomePos dm = GetAnchorPos("dummy");
            float ax = dm.x - 4.0f, ay = dm.y;
            if (GameObject* av = SpawnHomeGameObject(map, phaseMask, _config.goAnvilEntry, ax, ay, SnapToGround(map, phaseMask, ax, ay, dm.z), 0.0f))
                scene.spawnedGos.push_back(av->GetGUID());
            float fgx = dm.x - 6.5f, fgy = dm.y;
            if (GameObject* fg = SpawnHomeGameObject(map, phaseMask, _config.goForgeEntry, fgx, fgy, SnapToGround(map, phaseMask, fgx, fgy, dm.z), 0.0f))
                scene.spawnedGos.push_back(fg->GetGUID());
            if (Creature* d1 = SpawnHomeCreature(map, phaseMask, _config.npcDummyNormalEntry, dm.x, dm.y, SnapToGround(map, phaseMask, dm.x, dm.y, dm.z), dm.o, true))
                scene.spawnedCreatures.push_back(d1->GetGUID());
        }

        if (acc.level >= 4)
        {
            HomePos dm = GetAnchorPos("dummy");
            float bx = dm.x + 3.5f, by = dm.y;
            if (Creature* d2 = SpawnHomeCreature(map, phaseMask, _config.npcDummyBossEntry, bx, by, SnapToGround(map, phaseMask, bx, by, dm.z), dm.o, true))
                scene.spawnedCreatures.push_back(d2->GetGUID());
        }
    }

    // 6. 坐骑/宠物展厅
    if (_config.enableShowcase)
    {
        HomePos st = GetAnchorPos("stable");
        uint8 maxShow = GetShowcaseCountForLevel(acc.level);
        for (uint8 i = 0; i < maxShow; ++i)
        {
            uint32 entry = acc.showcaseEntries[i];
            if (entry == 0)
                continue;
            float sx = st.x + (i % 2) * 3.5f;
            float sy = st.y + (i / 2) * 3.5f;
            float sz = SnapToGround(map, phaseMask, sx, sy, st.z);
            if (Creature* cr = SpawnHomeCreature(map, phaseMask, entry, sx, sy, sz, st.o))
                scene.spawnedCreatures.push_back(cr->GetGUID());
        }
    }

    // 7. 牧场家畜（Lv2+）
    if (_config.enablePasture && acc.level >= 2)
    {
        HomePos ps = GetAnchorPos("pasture");
        for (auto const& animal : GetPastureAnimals())
        {
            float ax = ps.x + animal.idx * 2.8f;
            float ay = ps.y;
            float az = SnapToGround(map, phaseMask, ax, ay, ps.z);
            if (Creature* cr = SpawnHomeCreature(map, phaseMask, animal.entry, ax, ay, az, ps.o))
            {
                scene.spawnedCreatures.push_back(cr->GetGUID());
                scene.pastureCreatureToIdx[cr->GetGUID()] = animal.idx;
            }
        }
    }

    // 8. 副岛渡口与内容（达到解锁等级）
    if (acc.level >= _config.subIslandUnlockLevel)
    {
        HomePos f1 = GetAnchorPos("ferry1");
        f1.z = SnapToGround(map, phaseMask, f1.x, f1.y, f1.z);
        if (GameObject* go1 = SpawnHomeGameObject(map, phaseMask, GO_HOME_FERRY, f1.x, f1.y, f1.z, f1.o))
            scene.spawnedGos.push_back(go1->GetGUID());

        HomePos f2 = GetAnchorPos("ferry2");
        f2.z = SnapToGround(map, phaseMask, f2.x, f2.y, f2.z);
        if (GameObject* go2 = SpawnHomeGameObject(map, phaseMask, GO_HOME_FERRY, f2.x, f2.y, f2.z, f2.o))
            scene.spawnedGos.push_back(go2->GetGUID());

        // 副岛赶海拾取物（每日刷新）
        if (_config.enableBeachLoot)
        {
            HomePos bp = GetAnchorPos("beach");
            for (uint8 i = 0; i < MAX_BEACH_NODES; ++i)
            {
                if (acc.dailyBeachMask & (1u << i))
                    continue;
                uint32 entry = (i % 2 == 0) ? GO_HOME_BEACH_CLAM : GO_HOME_BEACH_BOTTLE;
                float bx = bp.x + i * 5.0f;
                float by = bp.y + (i == 1 ? 3.5f : -1.5f);
                float bz = SnapToGround(map, phaseMask, bx, by, bp.z);
                if (GameObject* lootGo = SpawnHomeGameObject(map, phaseMask, entry, bx, by, bz, 0.0f))
                {
                    scene.spawnedGos.push_back(lootGo->GetGUID());
                    scene.beachGoToIdx[lootGo->GetGUID()] = i;
                }
            }
        }

        // 副岛专属渔场
        if (_config.enableFacilities)
        {
            HomePos fp = GetAnchorPos("fish");
            if (GameObject* s1 = SpawnHomeGameObject(map, phaseMask, _config.goFishSchool1Entry, fp.x, fp.y, fp.z, 0.0f))
                scene.spawnedGos.push_back(s1->GetGUID());
            if (GameObject* s2 = SpawnHomeGameObject(map, phaseMask, _config.goFishSchool2Entry, fp.x + 6.0f, fp.y + 4.0f, fp.z, 0.0f))
                scene.spawnedGos.push_back(s2->GetGUID());
        }
    }
}

void HomeMgr::DespawnHomeScene(uint32 ownerAccountId, Map* /*map*/)
{
    auto it = _activeScenes.find(ownerAccountId);
    if (it == _activeScenes.end())
        return;

    Map* homeMap = sMapMgr->FindBaseMap(_config.mapId);
    ActiveHomeScene& scene = it->second;
    if (homeMap)
    {
        for (ObjectGuid const& g : scene.spawnedGos)
        {
            if (GameObject* go = homeMap->GetGameObject(g))
            {
                go->SetRespawnTime(0);
                go->Delete();
            }
        }
        for (ObjectGuid const& g : scene.spawnedCreatures)
        {
            if (Creature* cr = homeMap->GetCreature(g))
                cr->DespawnOrUnsummon();
        }
    }

    _activeScenes.erase(it);
}

void HomeMgr::RefreshHomeScene(uint32 ownerAccountId, Map* map)
{
    auto it = _activeScenes.find(ownerAccountId);
    if (it == _activeScenes.end() || !map)
        return;

    std::unordered_set<ObjectGuid> savedVisitors = it->second.visitors;
    DespawnHomeScene(ownerAccountId, map);
    SpawnHomeScene(ownerAccountId, map);
    _activeScenes[ownerAccountId].visitors = std::move(savedVisitors);
}

void HomeMgr::RefreshAllActiveScenes()
{
    Map* map = sMapMgr->FindBaseMap(_config.mapId);
    if (!map)
        return;

    std::vector<uint32> ownerIds;
    ownerIds.reserve(_activeScenes.size());
    for (auto const& [id, _] : _activeScenes)
        ownerIds.push_back(id);

    for (uint32 id : ownerIds)
        RefreshHomeScene(id, map);
}

void HomeMgr::HandlePlayerEnterHome(Player* player)
{
    if (!player || !_config.enable)
        return;

    ObjectGuid pGuid = player->GetGUID();
    uint32 ownAccountId = player->GetSession()->GetAccountId();

    auto visIt = _visitingOwner.find(pGuid);
    bool isVisiting = (visIt != _visitingOwner.end());

    // GM 开启 .gm on 且未指定 visit 时保持通配相位以便全局巡检
    if (player->IsGameMaster() && !isVisiting)
    {
        SendMsg(player, "你处于 GM 全局巡检模式；如需单独进入某人家园，请使用 .home visit <玩家名>。");
        return;
    }

    uint32 targetOwnerId = isVisiting ? visIt->second : ownAccountId;

    // 若玩家已在目标家园，无需重复切换
    auto activeIt = _playerActiveOwner.find(pGuid);
    if (activeIt != _playerActiveOwner.end() && activeIt->second == targetOwnerId)
        return;

    if (activeIt != _playerActiveOwner.end())
        HandlePlayerLeaveHome(player, false);

    HomeAccountData& acc = GetOrLoadAccount(targetOwnerId);
    uint32 phaseMask = GetHomePhaseMask(targetOwnerId);

    player->SetPhaseMask(phaseMask, true);
    _playerActiveOwner[pGuid] = targetOwnerId;

    ActiveHomeScene& scene = _activeScenes[targetOwnerId];
    scene.ownerAccountId = targetOwnerId;
    scene.visitors.insert(pGuid);

    if (scene.stewardGuid.IsEmpty())
        SpawnHomeScene(targetOwnerId, player->GetMap());

    // 应用天气与背景音乐
    if (_config.enableWeatherMusic)
    {
        ApplyWeather(player, acc.weatherId);
        if (acc.musicId > 0)
            player->PlayDirectMusic(acc.musicId, player);
    }

    if (targetOwnerId == ownAccountId)
    {
        if (!acc.unlocked)
            SendMsg(player, "欢迎来到南海家园！请与眼前的[家园管家]对话激活你的专属双岛。");
        else
        {
            SpawnCompanionPet(player, acc);
            SendMsg(player, "欢迎回到你的南海家园（Lv." + std::to_string(acc.level) + " · 家园币 " + std::to_string(acc.coins) + "）。");
        }
    }
    else
    {
        SendMsg(player, "你已进入账号 #" + std::to_string(targetOwnerId) + " 的南海家园（Lv." + std::to_string(acc.level) + "）。");
    }
}

void HomeMgr::HandlePlayerLeaveHome(Player* player, bool isLogout)
{
    if (!player)
        return;

    ObjectGuid pGuid = player->GetGUID();
    auto it = _playerActiveOwner.find(pGuid);
    if (it == _playerActiveOwner.end())
    {
        _visitingOwner.erase(pGuid);
        return;
    }

    uint32 ownerId = it->second;
    _playerActiveOwner.erase(it);
    _visitingOwner.erase(pGuid);

    DespawnCompanionPet(player);

    if (!isLogout)
    {
        WorldPackets::Misc::Weather fine(WEATHER_STATE_FINE, 0.0f);
        player->SendDirectMessage(fine.Write());

        uint32 restorePhase = player->IsGameMaster() ? PHASEMASK_ANYWHERE : PHASEMASK_NORMAL;
        player->SetPhaseMask(restorePhase, true);
    }

    auto scIt = _activeScenes.find(ownerId);
    if (scIt != _activeScenes.end())
    {
        scIt->second.visitors.erase(pGuid);
        if (scIt->second.visitors.empty())
            DespawnHomeScene(ownerId, sMapMgr->FindBaseMap(_config.mapId));
    }
}

bool HomeMgr::IsHomePosition(uint32 mapId, float x, float y, float z) const
{
    if (mapId != _config.mapId)
        return false;
    Map* homeMap = sMapMgr->FindBaseMap(mapId);
    return homeMap && homeMap->GetAreaId(PHASEMASK_NORMAL, x, y, z) == _config.areaId;
}

bool HomeMgr::IsActiveCompanion(ObjectGuid creatureGuid) const
{
    for (auto const& [_, petGuid] : _companionGuids)
        if (petGuid == creatureGuid)
            return true;
    return false;
}

bool HomeMgr::IsActiveSceneCreature(ObjectGuid creatureGuid) const
{
    for (auto const& [_, scene] : _activeScenes)
        for (ObjectGuid const& g : scene.spawnedCreatures)
            if (g == creatureGuid)
                return true;
    return false;
}

uint32 HomeMgr::GetPlayerActiveOwner(ObjectGuid playerGuid) const
{
    auto it = _playerActiveOwner.find(playerGuid);
    return it != _playerActiveOwner.end() ? it->second : 0;
}

ActiveHomeScene* HomeMgr::GetActiveScene(uint32 ownerAccountId)
{
    auto it = _activeScenes.find(ownerAccountId);
    return it != _activeScenes.end() ? &it->second : nullptr;
}

bool HomeMgr::FindPlotByGameObject(ObjectGuid goGuid, uint32& outOwnerAccountId, uint8& outSlotId) const
{
    for (auto const& [ownerId, scene] : _activeScenes)
    {
        auto it = scene.plotGoToSlot.find(goGuid);
        if (it != scene.plotGoToSlot.end())
        {
            outOwnerAccountId = ownerId;
            outSlotId = it->second;
            return true;
        }
    }
    return false;
}

bool HomeMgr::FindBeachNodeByGameObject(ObjectGuid goGuid, uint32& outOwnerAccountId, uint8& outIdx) const
{
    for (auto const& [ownerId, scene] : _activeScenes)
    {
        auto it = scene.beachGoToIdx.find(goGuid);
        if (it != scene.beachGoToIdx.end())
        {
            outOwnerAccountId = ownerId;
            outIdx = it->second;
            return true;
        }
    }
    return false;
}

bool HomeMgr::FindPastureByCreature(ObjectGuid crGuid, uint32& outOwnerAccountId, uint8& outIdx) const
{
    for (auto const& [ownerId, scene] : _activeScenes)
    {
        auto it = scene.pastureCreatureToIdx.find(crGuid);
        if (it != scene.pastureCreatureToIdx.end())
        {
            outOwnerAccountId = ownerId;
            outIdx = it->second;
            return true;
        }
    }
    return false;
}

void HomeMgr::SetVisitingOwner(ObjectGuid playerGuid, uint32 ownerAccountId)
{
    _visitingOwner[playerGuid] = ownerAccountId;
}

void HomeMgr::ClearVisitingOwner(ObjectGuid playerGuid)
{
    _visitingOwner.erase(playerGuid);
}

bool HomeMgr::TeleportToHome(Player* player, uint32 targetOwnerAccountId, bool toSubIsland)
{
    if (!player || !_config.enable)
        return false;

    if (player->IsInCombat() || player->IsInFlight() || player->InBattleground() || player->InArena())
    {
        SendMsg(player, "战斗中、飞行中或战场竞技场内无法传送到南海家园。");
        return false;
    }

    HomeAccountData& acc = GetOrLoadAccount(targetOwnerAccountId);
    if (toSubIsland && (!acc.unlocked || acc.level < _config.subIslandUnlockLevel))
    {
        SendMsg(player, "副岛需要家园达到 Lv." + std::to_string(_config.subIslandUnlockLevel) + " 才会解锁。");
        return false;
    }

    uint32 ownAccountId = player->GetSession()->GetAccountId();
    if (targetOwnerAccountId != ownAccountId)
        SetVisitingOwner(player->GetGUID(), targetOwnerAccountId);
    else
        ClearVisitingOwner(player->GetGUID());

    HomePos dest = GetAnchorPos(toSubIsland ? "sub" : "main");
    bool sameOwnerInHome = (GetPlayerActiveOwner(player->GetGUID()) == targetOwnerAccountId &&
                            IsHomeArea(player->GetMapId(), player->GetAreaId()));
    if (sameOwnerInHome)
        DespawnCompanionPet(player);

    if (!player->TeleportTo(dest.mapId, dest.x, dest.y, dest.z, dest.o))
        return false;

    // 若玩家已在同一片海岛区域（不会触发 OnPlayerUpdateArea），直接确保场景刷新
    if (IsHomeArea(player->GetMapId(), player->GetAreaId()))
    {
        HandlePlayerEnterHome(player);
        if (sameOwnerInHome && targetOwnerAccountId == ownAccountId && acc.unlocked)
            SpawnCompanionPet(player, acc, &dest);
    }

    return true;
}

bool HomeMgr::LeaveToHomebind(Player* player)
{
    if (!player)
        return false;
    if (player->IsInCombat())
    {
        SendMsg(player, "战斗中无法离开家园。");
        return false;
    }
    HandlePlayerLeaveHome(player, false);
    return player->TeleportTo(player->m_homebindMapId, player->m_homebindX, player->m_homebindY, player->m_homebindZ, player->GetOrientation());
}

bool HomeMgr::TryUnlockHome(Player* player, bool usePaidToken)
{
    if (!player)
        return false;

    uint32 accId = player->GetSession()->GetAccountId();
    HomeAccountData& acc = GetOrLoadAccount(accId);
    if (acc.unlocked)
    {
        SendMsg(player, "你的南海家园已经激活过了。");
        return true;
    }

    if (player->GetLevel() < _config.requireMinLevel)
    {
        SendMsg(player, "需要角色达到 " + std::to_string(_config.requireMinLevel) + " 级才能激活家园。");
        return false;
    }

    if (!TryPay(player, acc, _config.unlockCostGold, 0, _config.unlockTokenCost, usePaidToken, "unlock_home"))
        return false;

    acc.unlocked = true;
    SaveAccount(acc);
    RefreshHomeScene(accId, player->GetMap());
    SpawnCompanionPet(player, acc);
    SendMsg(player, "恭喜！你的南海双岛家园已正式激活！快去种下第一批作物吧。");
    return true;
}

bool HomeMgr::TryUpgradeHomeLevel(Player* player)
{
    if (!player)
        return false;

    uint32 accId = player->GetSession()->GetAccountId();
    HomeAccountData& acc = GetOrLoadAccount(accId);
    if (!acc.unlocked)
        return false;

    if (acc.level >= MAX_HOME_LEVEL)
    {
        SendMsg(player, "你的家园已经是满级 Lv.5 了！");
        return false;
    }

    uint8 nextLv = acc.level + 1;
    LevelUpgradeDef const* def = nullptr;
    for (auto const& u : GetLevelUpgrades())
        if (u.targetLevel == nextLv)
            def = &u;

    if (!def)
        return false;

    if (!TryPay(player, acc, def->goldCost, def->coinCost, 0, false, "upgrade_level"))
        return false;

    acc.level = nextLv;
    SaveAccount(acc);
    RefreshHomeScene(accId, player->GetMap());
    SendMsg(player, "家园已成功升级至 Lv." + std::to_string(acc.level) + "！新解锁：" + def->unlockDesc);
    return true;
}

void HomeMgr::RefreshPlotCropVisual(uint32 ownerAccountId, uint8 slotId, Map* map)
{
    ActiveHomeScene* scene = GetActiveScene(ownerAccountId);
    if (!scene || !map)
        return;

    // 删除旧作物模型
    auto oldIt = scene->plotSlotToCropGo.find(slotId);
    if (oldIt != scene->plotSlotToCropGo.end())
    {
        if (GameObject* oldGo = map->GetGameObject(oldIt->second))
        {
            oldGo->SetRespawnTime(0);
            oldGo->Delete();
        }
        scene->plotSlotToCropGo.erase(oldIt);
    }

    HomeAccountData& acc = GetOrLoadAccount(ownerAccountId);
    auto pit = acc.plots.find(slotId);
    if (pit == acc.plots.end())
        return;

    auto goIt = scene->plotSlotToGo.find(slotId);
    if (goIt == scene->plotSlotToGo.end())
        return;

    GameObject* plotGo = map->GetGameObject(goIt->second);
    if (!plotGo)
        return;

    uint32 phaseMask = GetHomePhaseMask(ownerAccountId);
    uint32 cropEntry = GetCropGoEntry(pit->second.growthStage);
    if (GameObject* cropGo = SpawnHomeGameObject(map, phaseMask, cropEntry,
            plotGo->GetPositionX(), plotGo->GetPositionY(), plotGo->GetPositionZ() + 0.25f, 0.0f))
    {
        cropGo->SetGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
        scene->spawnedGos.push_back(cropGo->GetGUID());
        scene->plotSlotToCropGo[slotId] = cropGo->GetGUID();
    }
}

bool HomeMgr::PlantCrop(Player* player, uint8 slotId, uint8 cropId)
{
    if (!player)
        return false;

    uint32 accId = player->GetSession()->GetAccountId();
    HomeAccountData& acc = GetOrLoadAccount(accId);
    if (slotId == 0 || slotId > GetPlotCountForLevel(acc.level))
        return false;

    if (acc.plots.count(slotId) > 0)
    {
        SendMsg(player, "这块田地里已经有作物了。");
        return false;
    }

    CropDef const* crop = FindCrop(cropId);
    if (!crop)
        return false;

    if (acc.level < crop->minHomeLevel)
    {
        SendMsg(player, "该作物需要家园达到 Lv." + std::to_string(crop->minHomeLevel) + " 才能种植。");
        return false;
    }

    if (!TryPay(player, acc, crop->seedCostGold, 0, 0, false, "plant_crop"))
        return false;

    HomePlotData plot;
    plot.accountId = accId;
    plot.slotId = slotId;
    plot.cropId = cropId;
    plot.plantedTime = static_cast<uint64>(std::time(nullptr));
    plot.watered = false;
    plot.friendWatered = false;
    plot.growthStage = CROP_STAGE_PLANTED;

    acc.plots[slotId] = plot;
    SavePlot(plot);
    RefreshPlotCropVisual(accId, slotId, player->GetMap());
    SendMsg(player, std::string("已在 ") + std::to_string(slotId) + " 号田地种下【" + crop->name + "】，浇水可加速生长！");
    return true;
}

bool HomeMgr::WaterPlot(Player* player, uint32 ownerAccountId, uint8 slotId)
{
    if (!player)
        return false;

    uint32 callerAccId = player->GetSession()->GetAccountId();
    bool isOwner = (callerAccId == ownerAccountId);

    HomeAccountData& ownerAcc = GetOrLoadAccount(ownerAccountId);
    auto pit = ownerAcc.plots.find(slotId);
    if (pit == ownerAcc.plots.end())
        return false;

    HomePlotData& plot = pit->second;
    time_t now = std::time(nullptr);
    EvaluatePlotGrowth(plot, now);

    if (plot.growthStage == CROP_STAGE_MATURE || plot.growthStage == CROP_STAGE_WITHERED)
    {
        SendMsg(player, "该作物不需要浇水了。");
        return false;
    }

    if (isOwner)
    {
        if (plot.watered)
        {
            SendMsg(player, "这块作物已经浇过水了。剩余：" + FormatRemainingTime(GetPlotRemainingSeconds(plot, now)));
            return false;
        }
        plot.watered = true;
        EvaluatePlotGrowth(plot, now);
        SavePlot(plot);
        RefreshPlotCropVisual(ownerAccountId, slotId, player->GetMap());
        SendMsg(player, "浇水成功！生长速度提升 25%。剩余：" + FormatRemainingTime(GetPlotRemainingSeconds(plot, now)));
        return true;
    }
    else
    {
        HomeAccountData& visitorAcc = GetOrLoadAccount(callerAccId);
        if (plot.friendWatered)
        {
            SendMsg(player, "这块作物今天已经被好友帮忙浇过水了。");
            return false;
        }
        if (visitorAcc.dailyFriendWaterCount >= 5)
        {
            SendMsg(player, "你今天帮好友浇水的奖励次数已达上限（5次）。");
            return false;
        }

        plot.friendWatered = true;
        EvaluatePlotGrowth(plot, now);
        SavePlot(plot);
        RefreshPlotCropVisual(ownerAccountId, slotId, player->GetMap());

        visitorAcc.dailyFriendWaterCount++;
        visitorAcc.coins += 10;
        SaveAccount(visitorAcc);

        ownerAcc.coins += 10;
        SaveAccount(ownerAcc);

        SendMsg(player, "帮忙浇水成功！你和房主各获得 10 家园币，作物生长再快 10%！");
        return true;
    }
}

bool HomeMgr::HarvestPlot(Player* player, uint8 slotId)
{
    if (!player)
        return false;

    uint32 accId = player->GetSession()->GetAccountId();
    HomeAccountData& acc = GetOrLoadAccount(accId);
    auto pit = acc.plots.find(slotId);
    if (pit == acc.plots.end())
        return false;

    time_t now = std::time(nullptr);
    EvaluatePlotGrowth(pit->second, now);

    if (pit->second.growthStage != CROP_STAGE_MATURE)
    {
        SendMsg(player, "该作物尚未成熟或已枯萎，无法收获。");
        return false;
    }

    CropDef const* crop = FindCrop(pit->second.cropId);
    if (crop)
    {
        if (crop->rewardItemId > 0 && crop->rewardItemCount > 0)
            player->AddItem(crop->rewardItemId, crop->rewardItemCount);
        if (crop->rewardGold > 0)
            player->ModifyMoney(static_cast<int32>(crop->rewardGold * COPPER_PER_GOLD));
        acc.coins += crop->rewardCoins;
    }

    acc.dailyFarmCount++;
    acc.plots.erase(pit);
    DeletePlot(accId, slotId);
    SaveAccount(acc);
    RefreshPlotCropVisual(accId, slotId, player->GetMap());

    SendMsg(player, std::string("收获成功！") + (crop ? std::string("获得 ") + std::to_string(crop->rewardCoins) + " 家园币与 " + std::to_string(crop->rewardGold) + " 金币及作物材料。" : ""));
    return true;
}

bool HomeMgr::ClearWitheredPlot(Player* player, uint8 slotId)
{
    if (!player)
        return false;

    uint32 accId = player->GetSession()->GetAccountId();
    HomeAccountData& acc = GetOrLoadAccount(accId);
    auto pit = acc.plots.find(slotId);
    if (pit == acc.plots.end())
        return false;

    acc.plots.erase(pit);
    DeletePlot(accId, slotId);
    RefreshPlotCropVisual(accId, slotId, player->GetMap());
    SendMsg(player, "已铲除枯萎作物，现在可以重新播种了。");
    return true;
}

uint32 HomeMgr::WaterAllPlots(Player* player)
{
    if (!player)
        return 0;

    uint32 accId = player->GetSession()->GetAccountId();
    HomeAccountData& acc = GetOrLoadAccount(accId);
    time_t now = std::time(nullptr);
    uint32 count = 0;

    for (auto& [slot, plot] : acc.plots)
    {
        EvaluatePlotGrowth(plot, now);
        if (plot.growthStage == CROP_STAGE_PLANTED && !plot.watered)
        {
            plot.watered = true;
            EvaluatePlotGrowth(plot, now);
            SavePlot(plot);
            RefreshPlotCropVisual(accId, slot, player->GetMap());
            ++count;
        }
    }

    SendMsg(player, count > 0 ? ("一键浇水完成，共浇灌 " + std::to_string(count) + " 块农田。") : "当前没有需要浇水的农田。");
    return count;
}

uint32 HomeMgr::HarvestAllPlots(Player* player)
{
    if (!player)
        return 0;

    uint32 accId = player->GetSession()->GetAccountId();
    HomeAccountData& acc = GetOrLoadAccount(accId);
    time_t now = std::time(nullptr);

    std::vector<uint8> matureSlots;
    for (auto& [slot, plot] : acc.plots)
    {
        EvaluatePlotGrowth(plot, now);
        if (plot.growthStage == CROP_STAGE_MATURE)
            matureSlots.push_back(slot);
    }

    for (uint8 slot : matureSlots)
        HarvestPlot(player, slot);

    if (matureSlots.empty())
        SendMsg(player, "当前没有已成熟的作物。");
    else
        SendMsg(player, "一键收获完成，共收获 " + std::to_string(matureSlots.size()) + " 块农田！");

    return static_cast<uint32>(matureSlots.size());
}

bool HomeMgr::UnlockAndApplyStyle(Player* player, UnlockCategory cat, uint8 styleId, uint8 slotIdx, bool usePaidToken)
{
    if (!player)
        return false;

    uint32 accId = player->GetSession()->GetAccountId();
    HomeAccountData& acc = GetOrLoadAccount(accId);
    StyleDef const* style = FindStyle(cat, styleId);
    if (!style)
        return false;

    if (!HasUnlock(acc, cat, styleId))
    {
        if (!TryPay(player, acc, style->goldCost, style->coinCost, style->tokenCost, usePaidToken, style->name))
            return false;
        AddUnlock(acc, cat, styleId);
    }

    if (cat == UNLOCK_CAT_HOUSE)
        acc.houseStyle = styleId;
    else if (cat == UNLOCK_CAT_FENCE)
        acc.fenceStyle = styleId;
    else if (cat == UNLOCK_CAT_DECOR && slotIdx < MAX_DECOR_SLOTS)
        acc.decorSlots[slotIdx] = styleId;

    SaveAccount(acc);
    RefreshHomeScene(accId, player->GetMap());
    SendMsg(player, std::string("已应用外观：【") + style->name + "】！");
    return true;
}

bool HomeMgr::ClearDecorSlot(Player* player, uint8 slotIdx)
{
    if (!player || slotIdx >= MAX_DECOR_SLOTS)
        return false;

    uint32 accId = player->GetSession()->GetAccountId();
    HomeAccountData& acc = GetOrLoadAccount(accId);
    acc.decorSlots[slotIdx] = 0;
    SaveAccount(acc);
    RefreshHomeScene(accId, player->GetMap());
    SendMsg(player, "已清空 " + std::to_string(slotIdx + 1) + " 号装饰槽位。");
    return true;
}

bool HomeMgr::ApplyThemeBundle(Player* player, uint8 bundleId, bool usePaidToken)
{
    if (!player)
        return false;

    uint32 accId = player->GetSession()->GetAccountId();
    HomeAccountData& acc = GetOrLoadAccount(accId);
    ThemeBundleDef const* b = FindBundle(bundleId);
    if (!b)
        return false;

    if (!HasUnlock(acc, UNLOCK_CAT_BUNDLE, bundleId))
    {
        if (!TryPay(player, acc, b->goldCost, b->coinCost, b->tokenCost, usePaidToken, b->name))
            return false;
        AddUnlock(acc, UNLOCK_CAT_BUNDLE, bundleId);
        // 一键套装解锁时同步永久解锁套件包含的所有单品
        AddUnlock(acc, UNLOCK_CAT_HOUSE, b->houseStyleId);
        AddUnlock(acc, UNLOCK_CAT_FENCE, b->fenceStyleId);
        for (uint8 d : b->decorStyleIds)
            if (d > 0)
                AddUnlock(acc, UNLOCK_CAT_DECOR, d);
    }

    acc.houseStyle = b->houseStyleId;
    acc.fenceStyle = b->fenceStyleId;
    acc.decorSlots = b->decorStyleIds;
    SaveAccount(acc);
    RefreshHomeScene(accId, player->GetMap());
    SendMsg(player, std::string("已一键切换至主题套装：【") + b->name + "】！");
    return true;
}

void HomeMgr::SpawnCompanionPet(Player* player, HomeAccountData const& acc, HomePos const* overridePos)
{
    if (!player || acc.companionEntry == 0)
        return;

    DespawnCompanionPet(player);

    Map* homeMap = sMapMgr->FindBaseMap(_config.mapId);
    if (!homeMap)
        homeMap = player->GetMap();
    if (!homeMap)
        return;

    uint32 phaseMask = GetHomePhaseMask(acc.accountId);
    float px = (overridePos ? overridePos->x : player->GetPositionX()) + 2.0f;
    float py = overridePos ? overridePos->y : player->GetPositionY();
    float pz = overridePos ? overridePos->z : player->GetPositionZ();
    float po = overridePos ? overridePos->o : player->GetOrientation();
    pz = SnapToGround(homeMap, phaseMask, px, py, pz);

    if (Creature* pet = SpawnHomeCreature(homeMap, phaseMask, acc.companionEntry, px, py, pz, po))
    {
        pet->GetMotionMaster()->MoveFollow(player, PET_FOLLOW_DIST, player->GetFollowAngle());
        _companionGuids[player->GetGUID()] = pet->GetGUID();
    }
}

void HomeMgr::DespawnCompanionPet(Player* player)
{
    if (!player)
        return;

    auto it = _companionGuids.find(player->GetGUID());
    if (it == _companionGuids.end())
        return;

    if (Map* homeMap = sMapMgr->FindBaseMap(_config.mapId))
        if (Creature* pet = homeMap->GetCreature(it->second))
            pet->DespawnOrUnsummon();

    _companionGuids.erase(it);
}

bool HomeMgr::SetCompanionEntry(Player* player, uint32 entry, std::string const& name)
{
    if (!player)
        return false;

    uint32 accId = player->GetSession()->GetAccountId();
    HomeAccountData& acc = GetOrLoadAccount(accId);
    acc.companionEntry = entry;
    SaveAccount(acc);
    SpawnCompanionPet(player, acc);
    SendMsg(player, "跟随伴侣宠物已切换为：【" + name + "】。");
    return true;
}

bool HomeMgr::FeedCompanionPet(Player* player)
{
    if (!player)
        return false;

    uint32 accId = player->GetSession()->GetAccountId();
    HomeAccountData& acc = GetOrLoadAccount(accId);
    if (acc.dailyPetFed)
    {
        SendMsg(player, "今天已经喂过你的伴侣宠物了，当前好感度：" + std::to_string(acc.companionIntimacy) + "。");
        return false;
    }

    acc.dailyPetFed = true;
    acc.companionIntimacy += 10;
    acc.coins += 20;
    SaveAccount(acc);

    if (_config.companionBuffSpellId > 0)
        player->CastSpell(player, _config.companionBuffSpellId, true);

    SendMsg(player, "你的伴侣宠物开心地蹭了蹭你！好感度 +10（当前 " + std::to_string(acc.companionIntimacy) + "），获得 20 家园币与家园祝福！");
    return true;
}

bool HomeMgr::FeedPastureAnimal(Player* player, uint8 idx)
{
    if (!player || idx >= MAX_PASTURE_ANIMALS)
        return false;

    uint32 accId = player->GetSession()->GetAccountId();
    HomeAccountData& acc = GetOrLoadAccount(accId);
    if (acc.dailyPastureFedMask & (1u << idx))
    {
        SendMsg(player, "这只牧场动物今天已经喂过了，明天再来照料吧。");
        return false;
    }

    PastureAnimalDef const& animal = GetPastureAnimals()[idx];
    acc.dailyPastureFedMask |= static_cast<uint8>(1u << idx);
    acc.coins += animal.rewardCoins;
    SaveAccount(acc);

    player->AddItem(animal.rewardItemId, animal.rewardCount);
    SendMsg(player, std::string("照料【") + animal.name + "】完成！收获食材与 " + std::to_string(animal.rewardCoins) + " 家园币。");
    return true;
}

bool HomeMgr::SetShowcaseEntry(Player* player, uint8 slotIdx, uint32 entry, std::string const& name)
{
    if (!player || slotIdx >= MAX_SHOWCASE_SLOTS)
        return false;

    uint32 accId = player->GetSession()->GetAccountId();
    HomeAccountData& acc = GetOrLoadAccount(accId);
    if (slotIdx >= GetShowcaseCountForLevel(acc.level))
    {
        SendMsg(player, "该展示位尚未解锁，请先升级家园。");
        return false;
    }

    acc.showcaseEntries[slotIdx] = entry;
    SaveAccount(acc);
    RefreshHomeScene(accId, player->GetMap());
    SendMsg(player, entry == 0 ? ("已清空 " + std::to_string(slotIdx + 1) + " 号展示位。") : ("已在 " + std::to_string(slotIdx + 1) + " 号展示位展示【" + name + "】！"));
    return true;
}

void HomeMgr::ScanPlayerMounts(Player* player, std::vector<std::pair<uint32, std::string>>& outList) const
{
    outList.clear();
    if (!player)
        return;

    std::unordered_set<uint32> seen;
    for (auto const& [spellId, pSpell] : player->GetSpellMap())
    {
        if (!pSpell || pSpell->State == PLAYERSPELL_REMOVED || !pSpell->Active)
            continue;
        SpellInfo const* si = sSpellMgr->GetSpellInfo(spellId);
        if (!si)
            continue;

        for (auto const& eff : si->Effects)
        {
            if (eff.ApplyAuraName == SPELL_AURA_MOUNTED && eff.MiscValue > 0)
            {
                uint32 crEntry = static_cast<uint32>(eff.MiscValue);
                if (seen.insert(crEntry).second && sObjectMgr->GetCreatureTemplate(crEntry))
                    outList.emplace_back(crEntry, GetLocalizedSpellName(si, player));
                break;
            }
        }
        if (outList.size() >= 60)
            break;
    }
}

void HomeMgr::ScanPlayerCompanions(Player* player, std::vector<std::pair<uint32, std::string>>& outList) const
{
    outList.clear();
    if (!player)
        return;

    std::unordered_set<uint32> seen;
    for (auto const& [spellId, pSpell] : player->GetSpellMap())
    {
        if (!pSpell || pSpell->State == PLAYERSPELL_REMOVED || !pSpell->Active)
            continue;
        SpellInfo const* si = sSpellMgr->GetSpellInfo(spellId);
        if (!si)
            continue;

        for (auto const& eff : si->Effects)
        {
            if (eff.Effect == SPELL_EFFECT_SUMMON && eff.MiscValue > 0 && eff.MiscValueB > 0)
            {
                SummonPropertiesEntry const* prop = sSummonPropertiesStore.LookupEntry(static_cast<uint32>(eff.MiscValueB));
                if (prop && prop->Type == SUMMON_TYPE_MINIPET)
                {
                    uint32 crEntry = static_cast<uint32>(eff.MiscValue);
                    if (seen.insert(crEntry).second && sObjectMgr->GetCreatureTemplate(crEntry))
                        outList.emplace_back(crEntry, GetLocalizedSpellName(si, player));
                    break;
                }
            }
        }
        if (outList.size() >= 60)
            break;
    }
}

bool HomeMgr::LootBeachNode(Player* player, uint8 idx, GameObject* go)
{
    if (!player || idx >= MAX_BEACH_NODES)
        return false;

    uint32 accId = player->GetSession()->GetAccountId();
    HomeAccountData& acc = GetOrLoadAccount(accId);
    if (acc.dailyBeachMask & (1u << idx))
    {
        SendMsg(player, "这里今天已经拾取过了。");
        return false;
    }

    acc.dailyBeachMask |= static_cast<uint8>(1u << idx);
    uint32 bonusCoins = urand(15, 35);
    acc.coins += bonusCoins;
    SaveAccount(acc);

    player->AddItem(urand(0, 1) ? ITEM_CLAM_MEAT : ITEM_REFRESHING_WATER, 2);

    if (go)
    {
        if (ActiveHomeScene* scene = GetActiveScene(accId))
            scene->beachGoToIdx.erase(go->GetGUID());
        go->SetRespawnTime(0);
        go->Delete();
    }

    SendMsg(player, "赶海发现宝藏！获得 " + std::to_string(bonusCoins) + " 家园币与海产补给。");
    return true;
}

void HomeMgr::ApplyWeather(Player* player, uint32 weatherId)
{
    if (!player)
        return;

    float intensity = 0.0f;
    for (auto const& w : GetWeatherPresets())
        if (w.stateId == weatherId)
            intensity = w.intensity;

    WorldPackets::Misc::Weather pkt(static_cast<WeatherState>(weatherId), intensity);
    player->SendDirectMessage(pkt.Write());
}

void HomeMgr::ApplyMusic(Player* player, uint32 musicId)
{
    if (!player)
        return;
    if (musicId > 0)
        player->PlayDirectMusic(musicId, player);
}

bool HomeMgr::ClaimDailyTaskReward(Player* player)
{
    if (!player)
        return false;

    uint32 accId = player->GetSession()->GetAccountId();
    HomeAccountData& acc = GetOrLoadAccount(accId);
    if (acc.dailyTaskClaimed)
    {
        SendMsg(player, "今天的家园日常奖励已经领取过了。");
        return false;
    }

    if (acc.dailyFarmCount < 1 || !acc.dailyPetFed)
    {
        SendMsg(player, "尚未完成今日家园日常（进度：收获作物 " + std::to_string(acc.dailyFarmCount) + "/1，喂食宠物 " + (acc.dailyPetFed ? "1/1" : "0/1") + "）。");
        return false;
    }

    acc.dailyTaskClaimed = true;
    acc.coins += 60;
    SaveAccount(acc);
    player->ModifyMoney(15 * COPPER_PER_GOLD);
    SendMsg(player, "今日家园日常已完成！奖励 60 家园币 + 15 金币。");
    return true;
}

void HomeMgr::ClearAllRuntimeCaches()
{
    _accounts.clear();
    _activeScenes.clear();
    _playerActiveOwner.clear();
    _visitingOwner.clear();
    _companionGuids.clear();
}
