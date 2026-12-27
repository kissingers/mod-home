#ifndef MOD_MYHOME_MGR_H
#define MOD_MYHOME_MGR_H

#include "MyHomeDef.h"
#include "Object.h"
#include <utility>

class Creature;
class GameObject;
class Map;
class Player;

class MyHomeMgr
{
public:
    static MyHomeMgr* instance();

    // 初始化与配置
    void LoadConfig();
    void EnsureTables();
    void LoadPositionsFromDB();
    void SavePosition(std::string const& key, MyHome::HomePos const& pos);
    MyHome::HomePos GetAnchorPos(std::string const& key) const;
    MyHome::MyHomeConfig const& GetConfig() const { return _config; }
    static bool IsValidPosKey(std::string const& key);

    // 位面判定
    uint32 GetHomePhaseMask(uint32 ownerAccountId) const { return _config.phaseBase + ownerAccountId; }
    bool IsHomePhaseMask(uint32 phaseMask) const { return phaseMask >= _config.phaseBase && phaseMask != PHASEMASK_ANYWHERE; }
    bool IsHomeArea(uint32 mapId, uint32 areaId) const { return mapId == _config.mapId && areaId == _config.areaId; }

    // 账号数据与持久化
    MyHome::HomeAccountData& GetOrLoadAccount(uint32 accountId);
    void CheckDailyReset(MyHome::HomeAccountData& acc);
    void SaveAccount(MyHome::HomeAccountData const& acc);
    void SavePlot(MyHome::HomePlotData const& plot);
    void DeletePlot(uint32 accountId, uint8 slotId);
    bool HasUnlock(MyHome::HomeAccountData const& acc, MyHome::UnlockCategory cat, uint8 styleId) const;
    void AddUnlock(MyHome::HomeAccountData& acc, MyHome::UnlockCategory cat, uint8 styleId);

    // 场景与玩家生命周期
    void HandlePlayerEnterHome(Player* player);
    void HandlePlayerLeaveHome(Player* player, bool isLogout);
    void RefreshHomeScene(uint32 ownerAccountId, Map* map);
    void RefreshAllActiveScenes();
    uint32 GetPlayerActiveOwner(ObjectGuid playerGuid) const;
    MyHome::ActiveHomeScene* GetActiveScene(uint32 ownerAccountId);
    bool FindPlotByGameObject(ObjectGuid goGuid, uint32& outOwnerAccountId, uint8& outSlotId) const;
    bool FindBeachNodeByGameObject(ObjectGuid goGuid, uint32& outOwnerAccountId, uint8& outIdx) const;
    bool FindPastureByCreature(ObjectGuid crGuid, uint32& outOwnerAccountId, uint8& outIdx) const;
    void SetVisitingOwner(ObjectGuid playerGuid, uint32 ownerAccountId);
    void ClearVisitingOwner(ObjectGuid playerGuid);

    // 传送
    bool TeleportToHome(Player* player, uint32 targetOwnerAccountId, bool toSubIsland = false);
    bool LeaveToHomebind(Player* player);

    // 激活与升级
    bool TryUnlockHome(Player* player, bool usePaidToken);
    bool TryUpgradeHomeLevel(Player* player);

    // 农田系统
    bool EvaluatePlotGrowth(MyHome::HomePlotData& plot, time_t now) const;
    std::string FormatRemainingTime(uint32 seconds) const;
    uint32 GetPlotRemainingSeconds(MyHome::HomePlotData const& plot, time_t now) const;
    void RefreshPlotCropVisual(uint32 ownerAccountId, uint8 slotId, Map* map);
    bool PlantCrop(Player* player, uint8 slotId, uint8 cropId);
    bool WaterPlot(Player* player, uint32 ownerAccountId, uint8 slotId);
    bool HarvestPlot(Player* player, uint8 slotId);
    bool ClearWitheredPlot(Player* player, uint8 slotId);
    uint32 WaterAllPlots(Player* player);
    uint32 HarvestAllPlots(Player* player);

    // 房屋 / 围栏 / 摆件 / 一键套装
    bool UnlockAndApplyStyle(Player* player, MyHome::UnlockCategory cat, uint8 styleId, uint8 slotIdx, bool usePaidToken);
    bool ClearDecorSlot(Player* player, uint8 slotIdx);
    bool ApplyThemeBundle(Player* player, uint8 bundleId, bool usePaidToken);

    // 伴侣宠物、牧场与坐骑展示
    void SpawnCompanionPet(Player* player, MyHome::HomeAccountData const& acc);
    void DespawnCompanionPet(Player* player);
    bool SetCompanionEntry(Player* player, uint32 entry, std::string const& name);
    bool FeedCompanionPet(Player* player);
    bool FeedPastureAnimal(Player* player, uint8 idx);
    bool SetShowcaseEntry(Player* player, uint8 slotIdx, uint32 entry, std::string const& name);
    void ScanPlayerMounts(Player* player, std::vector<std::pair<uint32, std::string>>& outList) const;
    void ScanPlayerCompanions(Player* player, std::vector<std::pair<uint32, std::string>>& outList) const;

    // 赶海、天气、音乐、日常与支付
    bool LootBeachNode(Player* player, uint8 idx, GameObject* go);
    void ApplyWeather(Player* player, uint32 weatherId);
    void ApplyMusic(Player* player, uint32 musicId);
    bool ClaimDailyTaskReward(Player* player);
    std::string FormatCost(uint32 goldCost, uint32 coinCost, uint32 tokenCost) const;
    bool TryPay(Player* player, MyHome::HomeAccountData& acc, uint32 goldCost, uint32 coinCost, uint32 tokenCost, bool usePaidToken, std::string const& reason);
    std::string GetTokenItemName() const;

    // 辅助
    void SendMsg(Player* player, std::string const& msg) const;
    void ClearAllRuntimeCaches();

private:
    MyHomeMgr() = default;

    void SpawnHomeScene(uint32 ownerAccountId, Map* map);
    void DespawnHomeScene(uint32 ownerAccountId, Map* map);
    GameObject* SpawnHomeGameObject(Map* map, uint32 phaseMask, uint32 entry, float x, float y, float z, float o);
    Creature* SpawnHomeCreature(Map* map, uint32 phaseMask, uint32 entry, float x, float y, float z, float o, bool isDummy = false);
    float SnapToGround(Map* map, uint32 phaseMask, float x, float y, float fallbackZ) const;
    uint32 GetCropGoEntry(uint8 stage) const;
    uint32 GetCurrentDayIndex() const;
    uint32 CalcEffectiveGrowSeconds(MyHome::HomePlotData const& plot, MyHome::CropDef const* crop) const;

    MyHome::MyHomeConfig _config;
    std::unordered_map<std::string, MyHome::HomePos> _positions;
    std::unordered_map<uint32, MyHome::HomeAccountData> _accounts;
    std::unordered_map<uint32, MyHome::ActiveHomeScene> _activeScenes;
    std::unordered_map<ObjectGuid, uint32> _playerActiveOwner;
    std::unordered_map<ObjectGuid, uint32> _visitingOwner;
    std::unordered_map<ObjectGuid, ObjectGuid> _companionGuids;
};

#define sMyHome MyHomeMgr::instance()

#endif // MOD_MYHOME_MGR_H
