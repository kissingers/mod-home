#include "HomeMgr.h"
#include "CharacterCache.h"
#include "Chat.h"
#include "CommandScript.h"
#include "Creature.h"
#include "GameObject.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "WorldSession.h"
#include <algorithm>
#include <ctime>
#include <sstream>
#include <string>
#include <vector>

using namespace Home;
using namespace Acore::ChatCommands;

namespace
{
    enum GossipSender : uint32
    {
        S_ROOT                  = 1,
        S_OVERVIEW              = 2,
        S_FARM                  = 3,
        S_HOUSE_MENU            = 4,
        S_BUNDLE_BUY            = 5,
        S_HOUSE_BUY             = 6,
        S_FENCE_BUY             = 7,
        S_DECOR_SLOTS           = 8,
        S_PET_MENU              = 10,
        S_PET_PRESET            = 11,
        S_PET_LEARNED           = 12,
        S_SHOWCASE_SLOTS        = 13,
        S_FACILITY              = 14,
        S_ATMOSPHERE            = 15,
        S_WEATHER               = 16,
        S_MUSIC                 = 17,

        S_TOKEN_BUY_BUNDLE      = 30,
        S_TOKEN_BUY_HOUSE       = 31,
        S_TOKEN_BUY_FENCE       = 32,
        S_UNLOCK_HOME           = 40,

        S_PLOT_PLANT            = 50,
        S_PLOT_ACTION           = 51,

        S_PASTURE_FEED          = 60,
        S_COMPANION_FEED        = 61,

        // 带槽位编号的动态区间
        S_DECOR_BUY_BASE        = 100, // 100..105 (slot 0..5)
        S_SHOWCASE_SET_BASE     = 200, // 200..203 (slot 0..3)
        S_TOKEN_BUY_DECOR_BASE  = 300  // 300..305 (slot 0..5)
    };

    void ShowStewardRoot(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);
        uint32 activeOwner = sHomeMgr->GetPlayerActiveOwner(player->GetGUID());
        uint32 ownAccId = player->GetSession()->GetAccountId();
        bool isOwner = (activeOwner == 0 || activeOwner == ownAccId);

        if (!isOwner)
        {
            HomeAccountData& ownerAcc = sHomeMgr->GetOrLoadAccount(activeOwner);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "正在拜访账号 #" + std::to_string(activeOwner) + " 的家园（Lv." + std::to_string(ownerAcc.level) + "）", S_ROOT, 999);
            AddGossipItemFor(player, GOSSIP_ICON_TAXI, "返回我的南海家园", S_ROOT, 90);
            AddGossipItemFor(player, GOSSIP_ICON_TAXI, "离开家园并返回炉石绑定点", S_ROOT, 91);
            SendGossipMenuFor(player, 1, creature->GetGUID());
            return;
        }

        HomeAccountData& acc = sHomeMgr->GetOrLoadAccount(ownAccId);
        if (!acc.unlocked)
        {
            auto const& cfg = sHomeMgr->GetConfig();
            AddGossipItemFor(player, GOSSIP_ICON_MONEY_BAG,
                "激活南海双岛家园（" + std::to_string(cfg.unlockCostGold) + " 金币）",
                S_UNLOCK_HOME, 0, "确定花费 " + std::to_string(cfg.unlockCostGold) + " 金币激活账号共享的南海双岛家园？", 0, false);
            if (cfg.paidTokenItemId > 0 && cfg.unlockTokenCost > 0)
            {
                AddGossipItemFor(player, GOSSIP_ICON_MONEY_BAG,
                    "激活南海双岛家园（" + std::to_string(cfg.unlockTokenCost) + "×" + sHomeMgr->GetTokenItemName() + "）",
                    S_UNLOCK_HOME, 1, "确定使用代币直接激活南海双岛家园？", 0, false);
            }
            AddGossipItemFor(player, GOSSIP_ICON_TAXI, "暂不激活，返回主城", S_ROOT, 91);
            SendGossipMenuFor(player, 1, creature->GetGUID());
            return;
        }

        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "【家园总览与升级】Lv." + std::to_string(acc.level) + " · 家园币 " + std::to_string(acc.coins), S_ROOT, 1);
        AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, "【农田快捷管理】一键浇水 / 一键收获", S_ROOT, 2);
        AddGossipItemFor(player, GOSSIP_ICON_VENDOR, "【房屋与一键套装】主宅 / 围栏 / 摆件", S_ROOT, 3);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "【伙伴宠物与坐骑展厅】切换宠物 / 展示坐骑", S_ROOT, 4);
        AddGossipItemFor(player, GOSSIP_ICON_MONEY_BAG, "【便民服务】银行 / 邮箱 / 修理 / 副岛 / 传送石", S_ROOT, 5);
        AddGossipItemFor(player, GOSSIP_ICON_TALK, "【氛围与社交】天气 / 音乐 / 串门权限 / 每日日常", S_ROOT, 6);
        AddGossipItemFor(player, GOSSIP_ICON_TAXI, "离开家园（返回炉石绑定点）", S_ROOT, 91);
        SendGossipMenuFor(player, 1, creature->GetGUID());
    }

    void ShowOverviewMenu(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);
        HomeAccountData& acc = sHomeMgr->GetOrLoadAccount(player->GetSession()->GetAccountId());
        uint8 plots = GetPlotCountForLevel(acc.level);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT,
            "当前等级 Lv." + std::to_string(acc.level) + " | 农田 " + std::to_string(plots) + " 块 | 家园币 " + std::to_string(acc.coins),
            S_OVERVIEW, 0);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT,
            "好友串门：" + std::string(acc.allowVisit ? "已开放" : "已关闭") + " | 宠物好感度：" + std::to_string(acc.companionIntimacy),
            S_OVERVIEW, 0);

        if (acc.level < MAX_HOME_LEVEL)
        {
            uint8 nextLv = acc.level + 1;
            for (auto const& u : GetLevelUpgrades())
            {
                if (u.targetLevel == nextLv)
                {
                    std::string label = "升级到 Lv." + std::to_string(nextLv) + "（" + std::to_string(u.goldCost) + "金+" + std::to_string(u.coinCost) + "币）";
                    AddGossipItemFor(player, GOSSIP_ICON_MONEY_BAG, label, S_OVERVIEW, 1,
                        std::string("升级奖励：") + u.unlockDesc + "\n确定升级吗？", 0, false);
                    break;
                }
            }
        }
        else
        {
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "你的家园已满级（Lv.5 海岛之主）", S_OVERVIEW, 0);
        }

        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "← 返回主菜单", S_ROOT, 0);
        SendGossipMenuFor(player, 1, creature->GetGUID());
    }

    void ShowFarmMenu(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, "一键浇水所有未浇水农田", S_FARM, 1);
        AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, "一键收获所有已成熟农田", S_FARM, 2);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "提示：直接点击空田地即可选择作物播种", S_FARM, 0);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "← 返回主菜单", S_ROOT, 0);
        SendGossipMenuFor(player, 1, creature->GetGUID());
    }

    void ShowHouseMenu(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GOSSIP_ICON_MONEY_BAG, "★ 一键换房屋主题套装（含主宅+围栏+全套摆件）", S_HOUSE_MENU, 1);
        AddGossipItemFor(player, GOSSIP_ICON_VENDOR, "更换主宅建筑式样（8款可选）", S_HOUSE_MENU, 2);
        AddGossipItemFor(player, GOSSIP_ICON_VENDOR, "更换院落围栏式样（4款可选）", S_HOUSE_MENU, 3);
        AddGossipItemFor(player, GOSSIP_ICON_VENDOR, "装扮院落摆件槽位（6个位置）", S_HOUSE_MENU, 4);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "← 返回主菜单", S_ROOT, 0);
        SendGossipMenuFor(player, 1, creature->GetGUID());
    }

    void ShowBundleMenu(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);
        HomeAccountData& acc = sHomeMgr->GetOrLoadAccount(player->GetSession()->GetAccountId());
        bool hasToken = sHomeMgr->GetConfig().paidTokenItemId > 0;

        for (auto const& b : GetThemeBundles())
        {
            bool owned = sHomeMgr->HasUnlock(acc, UNLOCK_CAT_BUNDLE, b.id);
            if (owned)
            {
                AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1,
                    std::string("[已拥有] 一键切换：") + b.name, S_BUNDLE_BUY, b.id);
            }
            else
            {
                AddGossipItemFor(player, GOSSIP_ICON_MONEY_BAG,
                    std::string("购买并切换：") + b.name + "（" + std::to_string(b.goldCost) + "金+" + std::to_string(b.coinCost) + "币）",
                    S_BUNDLE_BUY, b.id, std::string(b.desc) + "\n确定购买并一键应用吗？", 0, false);
                if (hasToken && b.tokenCost > 0)
                {
                    AddGossipItemFor(player, GOSSIP_ICON_MONEY_BAG,
                        std::string("  └ 代币直购：") + b.name + "（" + std::to_string(b.tokenCost) + "×" + sHomeMgr->GetTokenItemName() + "）",
                        S_TOKEN_BUY_BUNDLE, b.id, std::string(b.desc) + "\n确定使用代币一键解锁并应用？", 0, false);
                }
            }
        }
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "← 返回房屋菜单", S_ROOT, 3);
        SendGossipMenuFor(player, 1, creature->GetGUID());
    }

    void ShowStyleList(Player* player, Creature* creature, UnlockCategory cat, uint8 slotIdx = 0)
    {
        ClearGossipMenuFor(player);
        HomeAccountData& acc = sHomeMgr->GetOrLoadAccount(player->GetSession()->GetAccountId());
        bool hasToken = sHomeMgr->GetConfig().paidTokenItemId > 0;

        std::vector<StyleDef> const* list = nullptr;
        uint32 senderNormal = S_HOUSE_BUY;
        uint32 senderToken = S_TOKEN_BUY_HOUSE;

        if (cat == UNLOCK_CAT_HOUSE)
        {
            list = &GetHouseStyles();
            senderNormal = S_HOUSE_BUY;
            senderToken = S_TOKEN_BUY_HOUSE;
        }
        else if (cat == UNLOCK_CAT_FENCE)
        {
            list = &GetFenceStyles();
            senderNormal = S_FENCE_BUY;
            senderToken = S_TOKEN_BUY_FENCE;
        }
        else
        {
            list = &GetDecorStyles();
            senderNormal = S_DECOR_BUY_BASE + slotIdx;
            senderToken = S_TOKEN_BUY_DECOR_BASE + slotIdx;
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "清空此摆件槽位", senderNormal, 0);
        }

        for (auto const& s : *list)
        {
            bool owned = sHomeMgr->HasUnlock(acc, cat, s.id);
            if (owned)
            {
                AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, std::string("[已拥有] ") + s.name, senderNormal, s.id);
            }
            else
            {
                AddGossipItemFor(player, GOSSIP_ICON_MONEY_BAG,
                    std::string("解锁并应用：") + s.name + "（" + std::to_string(s.goldCost) + "金+" + std::to_string(s.coinCost) + "币）",
                    senderNormal, s.id, std::string("确定解锁【") + s.name + "】并立即应用吗？", 0, false);
                if (hasToken && s.tokenCost > 0)
                {
                    AddGossipItemFor(player, GOSSIP_ICON_MONEY_BAG,
                        std::string("  └ 代币直购：") + s.name + "（" + std::to_string(s.tokenCost) + "×" + sHomeMgr->GetTokenItemName() + "）",
                        senderToken, s.id, std::string("确定使用代币解锁【") + s.name + "】？", 0, false);
                }
            }
        }

        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "← 返回房屋菜单", S_ROOT, 3);
        SendGossipMenuFor(player, 1, creature->GetGUID());
    }

    void ShowDecorSlotsMenu(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);
        HomeAccountData& acc = sHomeMgr->GetOrLoadAccount(player->GetSession()->GetAccountId());
        for (uint8 i = 0; i < MAX_DECOR_SLOTS; ++i)
        {
            std::string cur = "空";
            if (acc.decorSlots[i] > 0)
                if (StyleDef const* s = FindStyle(UNLOCK_CAT_DECOR, acc.decorSlots[i]))
                    cur = s->name;
            AddGossipItemFor(player, GOSSIP_ICON_VENDOR, "槽位 " + std::to_string(i + 1) + "：" + cur, S_DECOR_SLOTS, i);
        }
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "← 返回房屋菜单", S_ROOT, 3);
        SendGossipMenuFor(player, 1, creature->GetGUID());
    }

    void ShowPetMenu(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "喂食当前伴侣宠物（每日好感度+10 & 家园祝福）", S_PET_MENU, 1);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "切换特色伴侣宠物（小鸡/寄居蟹/鹦鹉/橘猫）", S_PET_MENU, 2);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "从已学会的小宠物中选择跟随", S_PET_MENU, 3);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "设置院落坐骑展厅（展示你已拥有的坐骑）", S_PET_MENU, 4);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "← 返回主菜单", S_ROOT, 0);
        SendGossipMenuFor(player, 1, creature->GetGUID());
    }

    void ShowShowcaseSlotsMenu(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);
        HomeAccountData& acc = sHomeMgr->GetOrLoadAccount(player->GetSession()->GetAccountId());
        uint8 maxSlots = GetShowcaseCountForLevel(acc.level);
        for (uint8 i = 0; i < MAX_SHOWCASE_SLOTS; ++i)
        {
            if (i < maxSlots)
            {
                std::string status = acc.showcaseEntries[i] ? ("生物ID#" + std::to_string(acc.showcaseEntries[i])) : "空位";
                AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, "展示位 " + std::to_string(i + 1) + "：" + status, S_SHOWCASE_SLOTS, i);
            }
            else
            {
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "展示位 " + std::to_string(i + 1) + "（需家园 Lv." + std::to_string(i + 1) + " 解锁）", S_SHOWCASE_SLOTS, 99);
            }
        }
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "← 返回宠物菜单", S_ROOT, 4);
        SendGossipMenuFor(player, 1, creature->GetGUID());
    }

    void ShowFacilityMenu(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GOSSIP_ICON_MONEY_BAG, "打开个人银行", S_FACILITY, 1);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "打开随身邮箱", S_FACILITY, 2);
        AddGossipItemFor(player, GOSSIP_ICON_VENDOR, "一键全身修理装备", S_FACILITY, 3);
        AddGossipItemFor(player, GOSSIP_ICON_TAXI, "前往副岛（赶海 & 私家渔场）", S_FACILITY, 4);
        AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, "免费领取【南海家园传送石】", S_FACILITY, 5);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "← 返回主菜单", S_ROOT, 0);
        SendGossipMenuFor(player, 1, creature->GetGUID());
    }

    void ShowAtmosphereMenu(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);
        HomeAccountData& acc = sHomeMgr->GetOrLoadAccount(player->GetSession()->GetAccountId());
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "切换海岛天气", S_ATMOSPHERE, 1);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "切换背景音乐", S_ATMOSPHERE, 2);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT,
            std::string("切换好友串门权限（当前：") + (acc.allowVisit ? "允许" : "禁止") + "）",
            S_ATMOSPHERE, 3);
        AddGossipItemFor(player, GOSSIP_ICON_MONEY_BAG,
            std::string("领取今日家园日常奖励（收获≥1 & 喂宠1次）") + (acc.dailyTaskClaimed ? " [已领]" : ""),
            S_ATMOSPHERE, 4);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "← 返回主菜单", S_ROOT, 0);
        SendGossipMenuFor(player, 1, creature->GetGUID());
    }
}

class HomeWorldScript : public WorldScript
{
public:
    HomeWorldScript() : WorldScript("HomeWorldScript") {}

    void OnAfterConfigLoad(bool reload) override
    {
        sHomeMgr->LoadConfig();
        if (reload)
        {
            sHomeMgr->LoadPositionsFromDB();
            sHomeMgr->RefreshAllActiveScenes();
        }
    }

    void OnStartup() override
    {
        sHomeMgr->EnsureTables();
        sHomeMgr->LoadPositionsFromDB();
    }
};

class HomeGlobalScript : public GlobalScript
{
public:
    HomeGlobalScript() : GlobalScript("HomeGlobalScript") {}

    void OnBeforeWorldObjectSetPhaseMask(WorldObject const* worldObject, uint32& /*oldPhaseMask*/, uint32& newPhaseMask, bool& useCombinedPhases, bool& /*update*/) override
    {
        auto const& cfg = sHomeMgr->GetConfig();
        // 注意：GameObject::Create 与 Creature::Create 调用 SetPhaseMask 时 AreaId 为 0，
        // 故此处以 MapId + 家园专用位面号段判定，排除 GM 的 PHASEMASK_ANYWHERE。
        if (worldObject && worldObject->GetMapId() == cfg.mapId && sHomeMgr->IsHomePhaseMask(newPhaseMask))
            useCombinedPhases = false;
        else
            useCombinedPhases = true;
    }
};

class HomePlayerScript : public PlayerScript
{
public:
    HomePlayerScript() : PlayerScript("HomePlayerScript") {}

    void OnPlayerLogin(Player* player) override
    {
        if (!player || !sHomeMgr->GetConfig().enable)
            return;

        if (sHomeMgr->IsHomeArea(player->GetMapId(), player->GetAreaId()))
            sHomeMgr->HandlePlayerEnterHome(player);
    }

    void OnPlayerUpdateArea(Player* player, uint32 oldArea, uint32 newArea) override
    {
        if (!player || !sHomeMgr->GetConfig().enable)
            return;

        uint32 homeArea = sHomeMgr->GetConfig().areaId;
        bool inHomeMap = (player->GetMapId() == sHomeMgr->GetConfig().mapId);

        if (inHomeMap && newArea == homeArea)
            sHomeMgr->HandlePlayerEnterHome(player);
        else if (oldArea == homeArea || sHomeMgr->GetPlayerActiveOwner(player->GetGUID()) != 0)
            sHomeMgr->HandlePlayerLeaveHome(player, false);
    }

    void OnPlayerMapChanged(Player* player) override
    {
        if (!player || !sHomeMgr->GetConfig().enable)
            return;

        if (sHomeMgr->IsHomeArea(player->GetMapId(), player->GetAreaId()))
            sHomeMgr->HandlePlayerEnterHome(player);
        else if (sHomeMgr->GetPlayerActiveOwner(player->GetGUID()) != 0)
            sHomeMgr->HandlePlayerLeaveHome(player, false);
    }

    bool OnPlayerBeforeTeleport(Player* player, uint32 mapid, float x, float y, float z, float /*orientation*/, uint32 /*options*/, Unit* /*target*/) override
    {
        if (player && sHomeMgr->GetPlayerActiveOwner(player->GetGUID()) != 0 && !sHomeMgr->IsHomePosition(mapid, x, y, z))
            sHomeMgr->HandlePlayerLeaveHome(player, false);
        return true;
    }

    void OnPlayerLogout(Player* player) override
    {
        if (player)
            sHomeMgr->HandlePlayerLeaveHome(player, true);
    }
};

class HomeStewardScript : public CreatureScript
{
public:
    HomeStewardScript() : CreatureScript("npc_home_steward") {}

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!player || !creature)
            return false;
        ShowStewardRoot(player, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (!player || !creature)
            return false;

        ClearGossipMenuFor(player);
        uint32 ownAccId = player->GetSession()->GetAccountId();

        if (sender == S_ROOT)
        {
            switch (action)
            {
                case 0:  ShowStewardRoot(player, creature); return true;
                case 1:  ShowOverviewMenu(player, creature); return true;
                case 2:  ShowFarmMenu(player, creature); return true;
                case 3:  ShowHouseMenu(player, creature); return true;
                case 4:  ShowPetMenu(player, creature); return true;
                case 5:  ShowFacilityMenu(player, creature); return true;
                case 6:  ShowAtmosphereMenu(player, creature); return true;
                case 90: CloseGossipMenuFor(player); sHomeMgr->TeleportToHome(player, ownAccId, false); return true;
                case 91: CloseGossipMenuFor(player); sHomeMgr->LeaveToHomebind(player); return true;
                default: ShowStewardRoot(player, creature); return true;
            }
        }

        if (sender == S_UNLOCK_HOME)
        {
            sHomeMgr->TryUnlockHome(player, action == 1);
            CloseGossipMenuFor(player);
            return true;
        }

        if (sender == S_OVERVIEW)
        {
            if (action == 1)
                sHomeMgr->TryUpgradeHomeLevel(player);
            ShowOverviewMenu(player, creature);
            return true;
        }

        if (sender == S_FARM)
        {
            if (action == 1) sHomeMgr->WaterAllPlots(player);
            else if (action == 2) sHomeMgr->HarvestAllPlots(player);
            ShowFarmMenu(player, creature);
            return true;
        }

        if (sender == S_HOUSE_MENU)
        {
            switch (action)
            {
                case 1: ShowBundleMenu(player, creature); return true;
                case 2: ShowStyleList(player, creature, UNLOCK_CAT_HOUSE); return true;
                case 3: ShowStyleList(player, creature, UNLOCK_CAT_FENCE); return true;
                case 4: ShowDecorSlotsMenu(player, creature); return true;
                default: ShowHouseMenu(player, creature); return true;
            }
        }

        if (sender == S_BUNDLE_BUY || sender == S_TOKEN_BUY_BUNDLE)
        {
            sHomeMgr->ApplyThemeBundle(player, static_cast<uint8>(action), sender == S_TOKEN_BUY_BUNDLE);
            CloseGossipMenuFor(player);
            return true;
        }

        if (sender == S_HOUSE_BUY || sender == S_TOKEN_BUY_HOUSE)
        {
            sHomeMgr->UnlockAndApplyStyle(player, UNLOCK_CAT_HOUSE, static_cast<uint8>(action), 0, sender == S_TOKEN_BUY_HOUSE);
            CloseGossipMenuFor(player);
            return true;
        }

        if (sender == S_FENCE_BUY || sender == S_TOKEN_BUY_FENCE)
        {
            sHomeMgr->UnlockAndApplyStyle(player, UNLOCK_CAT_FENCE, static_cast<uint8>(action), 0, sender == S_TOKEN_BUY_FENCE);
            CloseGossipMenuFor(player);
            return true;
        }

        if (sender == S_DECOR_SLOTS)
        {
            ShowStyleList(player, creature, UNLOCK_CAT_DECOR, static_cast<uint8>(action));
            return true;
        }

        if (sender >= S_DECOR_BUY_BASE && sender < S_DECOR_BUY_BASE + MAX_DECOR_SLOTS)
        {
            uint8 slotIdx = static_cast<uint8>(sender - S_DECOR_BUY_BASE);
            if (action == 0)
                sHomeMgr->ClearDecorSlot(player, slotIdx);
            else
                sHomeMgr->UnlockAndApplyStyle(player, UNLOCK_CAT_DECOR, static_cast<uint8>(action), slotIdx, false);
            CloseGossipMenuFor(player);
            return true;
        }

        if (sender >= S_TOKEN_BUY_DECOR_BASE && sender < S_TOKEN_BUY_DECOR_BASE + MAX_DECOR_SLOTS)
        {
            uint8 slotIdx = static_cast<uint8>(sender - S_TOKEN_BUY_DECOR_BASE);
            sHomeMgr->UnlockAndApplyStyle(player, UNLOCK_CAT_DECOR, static_cast<uint8>(action), slotIdx, true);
            CloseGossipMenuFor(player);
            return true;
        }

        if (sender == S_PET_MENU)
        {
            if (action == 1)
            {
                sHomeMgr->FeedCompanionPet(player);
                CloseGossipMenuFor(player);
                return true;
            }
            if (action == 2)
            {
                HomeAccountData& acc = sHomeMgr->GetOrLoadAccount(ownAccId);
                for (auto const& p : GetCompanionPresets())
                {
                    std::string label = p.name;
                    if (acc.companionIntimacy < p.minIntimacy)
                        label += "（需好感度 " + std::to_string(p.minIntimacy) + "）";
                    AddGossipItemFor(player, GOSSIP_ICON_CHAT, label, S_PET_PRESET, p.entry);
                }
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "← 返回宠物菜单", S_ROOT, 4);
                SendGossipMenuFor(player, 1, creature->GetGUID());
                return true;
            }
            if (action == 3)
            {
                std::vector<std::pair<uint32, std::string>> pets;
                sHomeMgr->ScanPlayerCompanions(player, pets);
                if (pets.empty())
                    AddGossipItemFor(player, GOSSIP_ICON_CHAT, "暂未检测到已学小宠物", S_ROOT, 4);
                else
                {
                    size_t limit = std::min<size_t>(pets.size(), 25);
                    for (size_t i = 0; i < limit; ++i)
                        AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, pets[i].second.empty() ? ("小宠物#" + std::to_string(pets[i].first)) : pets[i].second, S_PET_LEARNED, pets[i].first);
                }
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "← 返回宠物菜单", S_ROOT, 4);
                SendGossipMenuFor(player, 1, creature->GetGUID());
                return true;
            }
            if (action == 4)
            {
                ShowShowcaseSlotsMenu(player, creature);
                return true;
            }
        }

        if (sender == S_PET_PRESET)
        {
            HomeAccountData& acc = sHomeMgr->GetOrLoadAccount(ownAccId);
            for (auto const& p : GetCompanionPresets())
            {
                if (p.entry == action)
                {
                    if (acc.companionIntimacy < p.minIntimacy)
                        sHomeMgr->SendMsg(player, "好感度不足，每日喂食宠物可提升好感度！");
                    else
                        sHomeMgr->SetCompanionEntry(player, p.entry, p.name);
                    break;
                }
            }
            CloseGossipMenuFor(player);
            return true;
        }

        if (sender == S_PET_LEARNED)
        {
            sHomeMgr->SetCompanionEntry(player, action, "小宠物#" + std::to_string(action));
            CloseGossipMenuFor(player);
            return true;
        }

        if (sender == S_SHOWCASE_SLOTS)
        {
            if (action >= MAX_SHOWCASE_SLOTS)
            {
                ShowShowcaseSlotsMenu(player, creature);
                return true;
            }
            uint32 subSender = S_SHOWCASE_SET_BASE + action;
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "清空此展示位", subSender, 0);
            std::vector<std::pair<uint32, std::string>> mounts;
            sHomeMgr->ScanPlayerMounts(player, mounts);
            size_t limit = std::min<size_t>(mounts.size(), 25);
            for (size_t i = 0; i < limit; ++i)
                AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, mounts[i].second.empty() ? ("坐骑#" + std::to_string(mounts[i].first)) : mounts[i].second, subSender, mounts[i].first);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "← 返回展示位", S_PET_MENU, 4);
            SendGossipMenuFor(player, 1, creature->GetGUID());
            return true;
        }

        if (sender >= S_SHOWCASE_SET_BASE && sender < S_SHOWCASE_SET_BASE + MAX_SHOWCASE_SLOTS)
        {
            uint8 slotIdx = static_cast<uint8>(sender - S_SHOWCASE_SET_BASE);
            sHomeMgr->SetShowcaseEntry(player, slotIdx, action, action == 0 ? "" : ("坐骑#" + std::to_string(action)));
            CloseGossipMenuFor(player);
            return true;
        }

        if (sender == S_FACILITY)
        {
            switch (action)
            {
                case 1: CloseGossipMenuFor(player); player->GetSession()->SendShowBank(creature->GetGUID()); return true;
                case 2: CloseGossipMenuFor(player); player->GetSession()->SendShowMailBox(creature->GetGUID()); return true;
                case 3:
                    player->DurabilityRepairAll(true, 1.0f, false);
                    sHomeMgr->SendMsg(player, "已为你全身修理装备。");
                    CloseGossipMenuFor(player);
                    return true;
                case 4:
                    CloseGossipMenuFor(player);
                    sHomeMgr->TeleportToHome(player, ownAccId, true);
                    return true;
                case 5:
                {
                    uint32 itemId = sHomeMgr->GetConfig().hearthstoneItemId;
                    if (player->HasItemCount(itemId, 1, true))
                        sHomeMgr->SendMsg(player, "你已经拥有【南海家园传送石】了。");
                    else if (player->AddItem(itemId, 1))
                        sHomeMgr->SendMsg(player, "已发放【南海家园传送石】，右键即可随时回家！");
                    CloseGossipMenuFor(player);
                    return true;
                }
                default: break;
            }
        }

        if (sender == S_ATMOSPHERE)
        {
            if (action == 1)
            {
                for (auto const& w : GetWeatherPresets())
                    AddGossipItemFor(player, GOSSIP_ICON_CHAT, w.name, S_WEATHER, w.stateId);
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "← 返回氛围菜单", S_ROOT, 6);
                SendGossipMenuFor(player, 1, creature->GetGUID());
                return true;
            }
            if (action == 2)
            {
                for (auto const& m : GetMusicPresets())
                    AddGossipItemFor(player, GOSSIP_ICON_CHAT, m.name, S_MUSIC, m.musicId);
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "← 返回氛围菜单", S_ROOT, 6);
                SendGossipMenuFor(player, 1, creature->GetGUID());
                return true;
            }
            if (action == 3)
            {
                HomeAccountData& acc = sHomeMgr->GetOrLoadAccount(ownAccId);
                acc.allowVisit = !acc.allowVisit;
                sHomeMgr->SaveAccount(acc);
                sHomeMgr->SendMsg(player, std::string("已将好友串门权限设为：") + (acc.allowVisit ? "开放" : "关闭"));
                ShowAtmosphereMenu(player, creature);
                return true;
            }
            if (action == 4)
            {
                sHomeMgr->ClaimDailyTaskReward(player);
                ShowAtmosphereMenu(player, creature);
                return true;
            }
        }

        if (sender == S_WEATHER)
        {
            HomeAccountData& acc = sHomeMgr->GetOrLoadAccount(ownAccId);
            acc.weatherId = action;
            sHomeMgr->SaveAccount(acc);
            sHomeMgr->ApplyWeather(player, action);
            CloseGossipMenuFor(player);
            return true;
        }

        if (sender == S_MUSIC)
        {
            HomeAccountData& acc = sHomeMgr->GetOrLoadAccount(ownAccId);
            acc.musicId = action;
            sHomeMgr->SaveAccount(acc);
            sHomeMgr->ApplyMusic(player, action);
            CloseGossipMenuFor(player);
            return true;
        }

        CloseGossipMenuFor(player);
        return true;
    }

    struct HomeStewardAI : public ScriptedAI
    {
        HomeStewardAI(Creature* c) : ScriptedAI(c) {}

        uint32 _checkTimer = 3000;

        void Reset() override
        {
            me->SetReactState(REACT_PASSIVE);
        }

        void UpdateAI(uint32 diff) override
        {
            if (_checkTimer <= diff)
            {
                _checkTimer = 3000;
                if (!sHomeMgr->IsActiveSceneCreature(me->GetGUID()))
                    me->DespawnOrUnsummon();
            }
            else
                _checkTimer -= diff;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new HomeStewardAI(creature);
    }
};

class HomePlotScript : public GameObjectScript
{
public:
    HomePlotScript() : GameObjectScript("go_home_plot") {}

    bool OnGossipHello(Player* player, GameObject* go) override
    {
        if (!player || !go)
            return false;

        uint32 ownerAccId = 0;
        uint8 slotId = 0;
        if (!sHomeMgr->FindPlotByGameObject(go->GetGUID(), ownerAccId, slotId))
            return false;

        ClearGossipMenuFor(player);
        uint32 callerAccId = player->GetSession()->GetAccountId();
        bool isOwner = (callerAccId == ownerAccId);
        HomeAccountData& ownerAcc = sHomeMgr->GetOrLoadAccount(ownerAccId);

        auto pit = ownerAcc.plots.find(slotId);
        if (pit != ownerAcc.plots.end())
        {
            time_t now = std::time(nullptr);
            if (sHomeMgr->EvaluatePlotGrowth(pit->second, now))
            {
                sHomeMgr->SavePlot(pit->second);
                sHomeMgr->RefreshPlotCropVisual(ownerAccId, slotId, player->GetMap());
            }

            HomePlotData const& plot = pit->second;
            CropDef const* crop = FindCrop(plot.cropId);
            std::string cropName = crop ? crop->name : "作物";

            if (!isOwner)
            {
                if (plot.growthStage == CROP_STAGE_PLANTED || plot.growthStage == CROP_STAGE_GROWING)
                    AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, "帮房主浇水（双方各得10家园币）", S_PLOT_ACTION, 2);
                else
                    AddGossipItemFor(player, GOSSIP_ICON_CHAT, cropName + " - 无需浇水", S_PLOT_ACTION, 0);
                SendGossipMenuFor(player, 1, go->GetGUID());
                return true;
            }

            if (plot.growthStage == CROP_STAGE_MATURE)
                AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, "收获成熟的【" + cropName + "】", S_PLOT_ACTION, 3);
            else if (plot.growthStage == CROP_STAGE_WITHERED)
                AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, "铲除枯萎的【" + cropName + "】", S_PLOT_ACTION, 4);
            else
            {
                std::string remain = sHomeMgr->FormatRemainingTime(sHomeMgr->GetPlotRemainingSeconds(plot, now));
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, cropName + " · 剩余 " + remain, S_PLOT_ACTION, 0);
                if (!plot.watered)
                    AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, "浇水加速（缩短 25% 时间）", S_PLOT_ACTION, 1);
            }
        }
        else if (isOwner)
        {
            for (auto const& c : GetCropCatalog())
            {
                std::string label = c.name;
                if (c.seedCostGold > 0)
                    label += " [" + std::to_string(c.seedCostGold) + "金]";
                if (ownerAcc.level < c.minHomeLevel)
                    label += " (需Lv." + std::to_string(c.minHomeLevel) + ")";
                AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, label, S_PLOT_PLANT, c.id);
            }
        }
        else
        {
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "这是一块空田地。", S_PLOT_ACTION, 0);
        }

        SendGossipMenuFor(player, 1, go->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, GameObject* go, uint32 sender, uint32 action) override
    {
        if (!player || !go)
            return false;

        CloseGossipMenuFor(player);
        uint32 ownerAccId = 0;
        uint8 slotId = 0;
        if (!sHomeMgr->FindPlotByGameObject(go->GetGUID(), ownerAccId, slotId))
            return false;

        if (sender == S_PLOT_PLANT)
            sHomeMgr->PlantCrop(player, slotId, static_cast<uint8>(action));
        else if (sender == S_PLOT_ACTION)
        {
            switch (action)
            {
                case 1: sHomeMgr->WaterPlot(player, ownerAccId, slotId); break;
                case 2: sHomeMgr->WaterPlot(player, ownerAccId, slotId); break;
                case 3: sHomeMgr->HarvestPlot(player, slotId); break;
                case 4: sHomeMgr->ClearWitheredPlot(player, slotId); break;
                default: break;
            }
        }
        return true;
    }
};

class HomeFerryScript : public GameObjectScript
{
public:
    HomeFerryScript() : GameObjectScript("go_home_ferry") {}

    bool OnGossipHello(Player* player, GameObject* go) override
    {
        if (!player || !go)
            return false;

        uint32 ownerAccId = sHomeMgr->GetPlayerActiveOwner(player->GetGUID());
        if (ownerAccId == 0)
            return false;

        HomePos mainPos = sHomeMgr->GetAnchorPos("main");
        HomePos subPos = sHomeMgr->GetAnchorPos("sub");
        bool goToSub = go->GetDistance(mainPos.x, mainPos.y, mainPos.z) < go->GetDistance(subPos.x, subPos.y, subPos.z);

        sHomeMgr->TeleportToHome(player, ownerAccId, goToSub);
        return true;
    }
};

class HomeBeachLootScript : public GameObjectScript
{
public:
    HomeBeachLootScript() : GameObjectScript("go_home_beach_loot") {}

    bool OnGossipHello(Player* player, GameObject* go) override
    {
        if (!player || !go)
            return false;

        uint32 ownerAccId = 0;
        uint8 idx = 0;
        if (!sHomeMgr->FindBeachNodeByGameObject(go->GetGUID(), ownerAccId, idx))
            return false;

        if (player->GetSession()->GetAccountId() != ownerAccId)
        {
            sHomeMgr->SendMsg(player, "只有房主可以拾取海滩赶海宝藏。");
            return true;
        }

        sHomeMgr->LootBeachNode(player, idx, go);
        return true;
    }
};

class HomePetScript : public CreatureScript
{
public:
    HomePetScript() : CreatureScript("npc_home_pet") {}

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!player || !creature)
            return false;
        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "摸摸头并喂食（每日好感度+10 & 家园祝福）", S_COMPANION_FEED, 1);
        SendGossipMenuFor(player, 1, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 sender, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (sender == S_COMPANION_FEED && action == 1)
            sHomeMgr->FeedCompanionPet(player);
        return true;
    }

    struct HomePetAI : public ScriptedAI
    {
        HomePetAI(Creature* c) : ScriptedAI(c) {}

        uint32 _checkTimer = 2000;

        void Reset() override
        {
            me->SetReactState(REACT_PASSIVE);
        }

        void UpdateAI(uint32 diff) override
        {
            if (_checkTimer <= diff)
            {
                _checkTimer = 2000;
                if (!sHomeMgr->IsActiveCompanion(me->GetGUID()))
                    me->DespawnOrUnsummon();
            }
            else
                _checkTimer -= diff;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new HomePetAI(creature);
    }
};

class HomePastureScript : public CreatureScript
{
public:
    HomePastureScript() : CreatureScript("npc_home_pasture") {}

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!player || !creature)
            return false;

        uint32 ownerAccId = 0;
        uint8 idx = 0;
        if (!sHomeMgr->FindPastureByCreature(creature->GetGUID(), ownerAccId, idx))
            return false;

        if (player->GetSession()->GetAccountId() != ownerAccId)
        {
            sHomeMgr->SendMsg(player, "这是房主饲养的牧场动物。");
            return true;
        }

        sHomeMgr->FeedPastureAnimal(player, idx);
        return true;
    }

    struct HomePastureAI : public ScriptedAI
    {
        HomePastureAI(Creature* c) : ScriptedAI(c) {}

        uint32 _checkTimer = 3000;

        void Reset() override
        {
            me->SetReactState(REACT_PASSIVE);
        }

        void UpdateAI(uint32 diff) override
        {
            if (_checkTimer <= diff)
            {
                _checkTimer = 3000;
                if (!sHomeMgr->IsActiveSceneCreature(me->GetGUID()))
                    me->DespawnOrUnsummon();
            }
            else
                _checkTimer -= diff;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new HomePastureAI(creature);
    }
};

class HomeHearthItemScript : public ItemScript
{
public:
    HomeHearthItemScript() : ItemScript("item_home_hearthstone") {}

    bool OnUse(Player* player, Item* /*item*/, SpellCastTargets const& /*targets*/) override
    {
        if (!player)
            return true;
        sHomeMgr->TeleportToHome(player, player->GetSession()->GetAccountId(), false);
        return true;
    }
};

class HomeCommandScript : public CommandScript
{
public:
    HomeCommandScript() : CommandScript("home_commandscript") {}

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable homeSubTable =
        {
            { "go",     HandleGoCommand,     SEC_PLAYER,     Console::No },
            { "sub",    HandleSubCommand,    SEC_PLAYER,     Console::No },
            { "leave",  HandleLeaveCommand,  SEC_PLAYER,     Console::No },
            { "visit",  HandleVisitCommand,  SEC_PLAYER,     Console::No },
            { "open",   HandleOpenCommand,   SEC_PLAYER,     Console::No },
            { "close",  HandleCloseCommand,  SEC_PLAYER,     Console::No },
            { "info",   HandleInfoCommand,   SEC_PLAYER,     Console::No },
            { "setpos", HandleSetPosCommand, SEC_GAMEMASTER, Console::No },
            { "reload", HandleReloadCommand, SEC_GAMEMASTER, Console::No },
            { "",       HandleGoCommand,     SEC_PLAYER,     Console::No }
        };

        static ChatCommandTable commandTable =
        {
            { "home", homeSubTable }
        };
        return commandTable;
    }

    static bool HandleGoCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        return sHomeMgr->TeleportToHome(player, player->GetSession()->GetAccountId(), false);
    }

    static bool HandleSubCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        return sHomeMgr->TeleportToHome(player, player->GetSession()->GetAccountId(), true);
    }

    static bool HandleLeaveCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        return sHomeMgr->LeaveToHomebind(player);
    }

    static bool HandleVisitCommand(ChatHandler* handler, std::string const& targetName)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!sHomeMgr->GetConfig().enableVisit && !player->IsGameMaster())
        {
            sHomeMgr->SendMsg(player, "当前服务器已关闭好友串门功能。");
            return true;
        }

        uint32 targetAccId = 0;
        if (Player* online = ObjectAccessor::FindPlayerByName(targetName, false))
            targetAccId = online->GetSession()->GetAccountId();
        else
            targetAccId = sCharacterCache->GetCharacterAccountIdByName(targetName);

        if (targetAccId == 0)
        {
            sHomeMgr->SendMsg(player, "未找到名为 [" + targetName + "] 的角色。");
            return true;
        }

        HomeAccountData& targetAcc = sHomeMgr->GetOrLoadAccount(targetAccId);
        if (!targetAcc.allowVisit && !player->IsGameMaster() && targetAccId != player->GetSession()->GetAccountId())
        {
            sHomeMgr->SendMsg(player, "对方已关闭好友串门权限。");
            return true;
        }

        sHomeMgr->TeleportToHome(player, targetAccId, false);
        return true;
    }

    static bool HandleOpenCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        HomeAccountData& acc = sHomeMgr->GetOrLoadAccount(player->GetSession()->GetAccountId());
        acc.allowVisit = true;
        sHomeMgr->SaveAccount(acc);
        sHomeMgr->SendMsg(player, "已开放好友串门（好友可输入 .home visit " + player->GetName() + " 参观）。");
        return true;
    }

    static bool HandleCloseCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        HomeAccountData& acc = sHomeMgr->GetOrLoadAccount(player->GetSession()->GetAccountId());
        acc.allowVisit = false;
        sHomeMgr->SaveAccount(acc);
        sHomeMgr->SendMsg(player, "已关闭好友串门权限。");
        return true;
    }

    static bool HandleInfoCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        HomeAccountData& acc = sHomeMgr->GetOrLoadAccount(player->GetSession()->GetAccountId());
        std::ostringstream oss;
        oss << "等级 Lv." << static_cast<uint32>(acc.level)
            << " | 家园币 " << acc.coins
            << " | 农田 " << acc.plots.size() << "/" << static_cast<uint32>(GetPlotCountForLevel(acc.level))
            << " | 宠物好感 " << acc.companionIntimacy
            << " | 串门:" << (acc.allowVisit ? "开" : "关")
            << " | 当前相位:" << player->GetPhaseMask();
        sHomeMgr->SendMsg(player, oss.str());
        return true;
    }

    static bool HandleSetPosCommand(ChatHandler* handler, std::string const& key)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!HomeMgr::IsValidPosKey(key))
        {
            sHomeMgr->SendMsg(player, "无效锚点名称！可用：main, sub, steward, house, farm, fence, ferry1, ferry2, stable, pasture, dummy, beach, fish");
            return true;
        }

        HomePos pos = { player->GetMapId(), player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(), player->GetOrientation() };
        sHomeMgr->SavePosition(key, pos);
        sHomeMgr->RefreshAllActiveScenes();
        sHomeMgr->SendMsg(player, "已保存锚点 [" + key + "] 并刷新所有激活家园场景！");
        return true;
    }

    static bool HandleReloadCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        sHomeMgr->LoadConfig();
        sHomeMgr->LoadPositionsFromDB();
        sHomeMgr->RefreshAllActiveScenes();
        sHomeMgr->SendMsg(player, "已重新加载 mod-home 配置与锚点并刷新在线家园。");
        return true;
    }
};

void AddModHomeScripts()
{
    new HomeWorldScript();
    new HomeGlobalScript();
    new HomePlayerScript();
    new HomeStewardScript();
    new HomePlotScript();
    new HomeFerryScript();
    new HomeBeachLootScript();
    new HomePetScript();
    new HomePastureScript();
    new HomeHearthItemScript();
    new HomeCommandScript();
}
