-- ==============================================================================
-- mod-myhome 世界库模板 SQL（幂等 DELETE + INSERT，使用显式列名）
-- 含：家园管家、4种特色伴侣宠物、3种牧场家畜、农田地块与4阶段作物、
--     8款房屋式样、4款围栏式样、8款院落摆件、渡口、赶海拾取物、家园传送石
-- ==============================================================================

-- 1. 清理旧记录
DELETE FROM `creature_template_model` WHERE `CreatureID` IN (
  202701, 202702, 202703, 202704, 202705, 202706, 202707, 202708
);
DELETE FROM `creature_template` WHERE `entry` IN (
  202701, 202702, 202703, 202704, 202705, 202706, 202707, 202708
);
DELETE FROM `gameobject_template` WHERE `entry` IN (
  405401, 405402, 405403, 405404, 405405,
  405411, 405412, 405413, 405414, 405415, 405416, 405417, 405418,
  405421, 405422, 405423, 405424,
  405431, 405432, 405433, 405434, 405435, 405436, 405437, 405438,
  405441, 405442, 405443
);
DELETE FROM `item_template` WHERE `entry` = 405450;

-- 2. 生物模板（npcflag=1 表示开启 Gossip 对话，faction=35 双方阵营友善）
INSERT INTO `creature_template`
(`entry`, `name`, `subname`, `minlevel`, `maxlevel`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `unit_class`, `unit_flags`, `type`, `RegenHealth`, `flags_extra`, `ScriptName`)
VALUES
(202701, '南海家园管家',   '家园总管',   80, 80, 35, 1, 1.0, 1.14286, 1.0, 1, 768, 7, 1, 2, 'npc_myhome_steward'),
(202702, '元气小黄鸡',     '伴侣宠物',   1,  1,  35, 1, 1.0, 1.2,     1.0, 1, 768, 8, 1, 2, 'npc_myhome_pet'),
(202703, '沙滩寄居蟹',     '伴侣宠物',   1,  1,  35, 1, 1.0, 1.2,     1.0, 1, 768, 8, 1, 2, 'npc_myhome_pet'),
(202704, '南海小鹦鹉',     '伴侣宠物',   1,  1,  35, 1, 1.0, 1.2,     1.0, 1, 768, 8, 1, 2, 'npc_myhome_pet'),
(202705, '橘色招财猫',     '伴侣宠物',   1,  1,  35, 1, 1.0, 1.2,     1.0, 1, 768, 8, 1, 2, 'npc_myhome_pet'),
(202706, '散养母鸡',       '牧场家畜',   1,  1,  35, 1, 1.0, 1.0,     1.1, 1, 768, 1, 1, 2, 'npc_myhome_pasture'),
(202707, '海岛绵羊',       '牧场家畜',   1,  1,  35, 1, 1.0, 1.0,     1.0, 1, 768, 1, 1, 2, 'npc_myhome_pasture'),
(202708, '南海香猪',       '牧场家畜',   1,  1,  35, 1, 1.0, 1.0,     1.0, 1, 768, 1, 1, 2, 'npc_myhome_pasture');

-- 生物模型（优先复用库内原生 DisplayID，带安全兜底值）
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`) VALUES
(202701, 0, COALESCE((SELECT m.CreatureDisplayID FROM (SELECT CreatureID, CreatureDisplayID FROM creature_template_model) m WHERE m.CreatureID = 197  LIMIT 1), 1245), 1.0, 1.0),
(202702, 0, COALESCE((SELECT m.CreatureDisplayID FROM (SELECT CreatureID, CreatureDisplayID FROM creature_template_model) m WHERE m.CreatureID = 620  LIMIT 1), 304),  1.0, 1.0),
(202703, 0, COALESCE((SELECT m.CreatureDisplayID FROM (SELECT CreatureID, CreatureDisplayID FROM creature_template_model) m WHERE m.CreatureID = 832  LIMIT 1), 1937), 0.8, 1.0),
(202704, 0, COALESCE((SELECT m.CreatureDisplayID FROM (SELECT CreatureID, CreatureDisplayID FROM creature_template_model) m WHERE m.CreatureID = 7383 LIMIT 1), 6447), 1.0, 1.0),
(202705, 0, COALESCE((SELECT m.CreatureDisplayID FROM (SELECT CreatureID, CreatureDisplayID FROM creature_template_model) m WHERE m.CreatureID = 6368 LIMIT 1), 5556), 1.0, 1.0),
(202706, 0, COALESCE((SELECT m.CreatureDisplayID FROM (SELECT CreatureID, CreatureDisplayID FROM creature_template_model) m WHERE m.CreatureID = 620  LIMIT 1), 304),  1.1, 1.0),
(202707, 0, COALESCE((SELECT m.CreatureDisplayID FROM (SELECT CreatureID, CreatureDisplayID FROM creature_template_model) m WHERE m.CreatureID = 1933 LIMIT 1), 856),  1.0, 1.0),
(202708, 0, COALESCE((SELECT m.CreatureDisplayID FROM (SELECT CreatureID, CreatureDisplayID FROM creature_template_model) m WHERE m.CreatureID = 1475 LIMIT 1), 1070), 1.0, 1.0);

-- 3. 农田地块与 4 阶段作物 (type=10 GOOBER 可右键触发 OnGossipHello, type=5 GENERIC 仅展示)
INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `castBarCaption`, `size`, `ScriptName`)
VALUES
(405401, 10, 20,  '肥沃的南海农田', '操作农田', 1.2, 'go_myhome_plot'),
(405402, 5,  COALESCE((SELECT g.displayId FROM (SELECT entry, displayId FROM gameobject_template) g WHERE g.entry = 1618   LIMIT 1), 269), '作物（刚种下）', '', 0.6, ''),
(405403, 5,  COALESCE((SELECT g.displayId FROM (SELECT entry, displayId FROM gameobject_template) g WHERE g.entry = 1617   LIMIT 1), 270), '作物（生长中）', '', 0.9, ''),
(405404, 5,  COALESCE((SELECT g.displayId FROM (SELECT entry, displayId FROM gameobject_template) g WHERE g.entry = 142142 LIMIT 1), 271), '作物（已成熟）', '', 1.3, ''),
(405405, 5,  20,  '作物（已枯萎）', '', 0.8, '');

-- 4. 8款房屋主宅式样 (DisplayID 均来自 3.3.5a 原版建筑，可在游戏内按需替换 size/displayId)
INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `castBarCaption`, `size`, `ScriptName`)
VALUES
(405411, 5, 7194, '海岛探险帐篷', '', 1.0, ''),
(405412, 5, 7195, '海盗大型营帐', '', 1.0, ''),
(405413, 5, 7465, '经典人类木屋', '', 1.0, ''),
(405414, 5, 7432, '农家庄园小屋', '', 1.0, ''),
(405415, 5, 7463, '双层海景豪宅', '', 1.0, ''),
(405416, 5, 8335, '北地风情木屋', '', 1.0, ''),
(405417, 5, 7280, '翡翠精灵树屋', '', 1.0, ''),
(405418, 5, 7668, '铁匠大师工坊', '', 1.0, '');

-- 5. 4款院落围栏式样
INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `castBarCaption`, `size`, `ScriptName`)
VALUES
(405421, 5, 2351, '海盗木栅栏',   '', 1.0, ''),
(405422, 5, 9,    '港口酒桶路障', '', 1.3, ''),
(405423, 5, 6,    '狮像石柱围栏', '', 0.8, ''),
(405424, 5, COALESCE((SELECT g.displayId FROM (SELECT entry, displayId FROM gameobject_template) g WHERE g.entry = 144159 LIMIT 1), 192), '烈焰火盆围栏', '', 1.0, '');

-- 6. 8款自由装饰摆件
INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `castBarCaption`, `size`, `ScriptName`)
VALUES
(405431, 5, 10,   '沉船藏宝箱',   '', 1.2, ''),
(405432, 5, 8,    '船长储物箱',   '', 1.2, ''),
(405433, 5, 9,    '港口木桶堆',   '', 1.1, ''),
(405434, 5, 6,    '古老狮像',     '', 1.0, ''),
(405435, 5, COALESCE((SELECT g.displayId FROM (SELECT entry, displayId FROM gameobject_template) g WHERE g.entry = 144159 LIMIT 1), 192), '烈焰火盆', '', 1.0, ''),
(405436, 5, COALESCE((SELECT g.displayId FROM (SELECT entry, displayId FROM gameobject_template) g WHERE g.entry = 144180 LIMIT 1), 192), '营地篝火', '', 1.0, ''),
(405437, 5, 2351, '农家木栅装饰', '', 0.9, ''),
(405438, 5, 7194, '探险小帐篷',   '', 0.7, '');

-- 7. 副岛渡口与赶海交互物
INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `castBarCaption`, `size`, `ScriptName`)
VALUES
(405441, 10, 7439, '南海双岛渡口石', '传送往返双岛', 0.5, 'go_myhome_ferry'),
(405442, 10, 10,   '闪光的沙滩宝箱', '赶海拾取',     0.9, 'go_myhome_beach_loot'),
(405443, 10, 7,    '南海神秘漂流瓶', '拾取漂流瓶',   1.2, 'go_myhome_beach_loot');

-- 8. 南海家园传送石物品 (右键直接传回自家南海主岛)
INSERT INTO `item_template`
(`entry`, `class`, `subclass`, `name`, `displayid`, `Quality`, `Flags`, `BuyCount`, `BuyPrice`, `SellPrice`, `InventoryType`, `AllowableClass`, `AllowableRace`, `ItemLevel`, `RequiredLevel`, `maxcount`, `stackable`, `bonding`, `description`, `ScriptName`)
VALUES
(405450, 15, 0, '南海家园传送石', 13275, 3, 64, 1, 0, 0, 0, -1, -1, 1, 1, 1, 1, 1, '使用：将你传送至账号专属的南海双岛个人家园。', 'item_myhome_hearthstone');
