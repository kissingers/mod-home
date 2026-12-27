# mod-myhome（南海双岛个人家园模块）

基于 AzerothCore 3.3.5a 的**账号共享、零客户端补丁、无限同时独立位面**个人家园模块，选址在卡利姆多南端的 **Area 2317（南海双岛）**。

## 核心原理

利用 AzerothCore `WorldObject::InSamePhase` 与 `OnBeforeWorldObjectSetPhaseMask` 钩子：在 `MapId == 1` 且 `newPhaseMask >= PhaseBase`（默认 `1000000000`，排除 GM 的 `PHASEMASK_ANYWHERE`）时设置 `useCombinedPhases = false`，将 32 位按位与切换为 **严格相等判定（`==`）**。
- 实际位面 ID = `PhaseBase + account_id`（彻底避免传统 `1 << id` 的 32 位溢出，也避免与 `PHASEMASK_NORMAL = 1` 冲突）。
- 离开 `Area 2317` 自动恢复 `useCombinedPhases = true` 和正常大世界位面。

## 主要功能

- **账号共享家园**：同账号所有角色共用等级、家园币、农田、外观解锁与宠物好感度。
- **一键换房屋主题套装**：8 款主宅式样、4 款院落围栏、6 个自由摆件槽位（8 款摆件），以及 5 套主题套装支持**金币+家园币**或**付费代币**一键解锁切换。
- **完整农田种地闭环**：随家园等级解锁 4 → 8 → 12 → 14 → 16 块农田，5 种作物（1小时 ~ 24小时），支持浇水加速（-25%）、好友帮浇（-10% 双方得币）、枯萎铲除、管家一键浇水/一键收获。
- **伴侣宠物 & 牧场 & 坐骑展厅**：
  - 进岛自动召唤伴侣宠物跟随，支持从已学会的小宠物中任选；每日喂食提升好感度并获得家园祝福。
  - Lv2+ 解锁牧场家畜（母鸡/绵羊/香猪），每日照料产烹饪材料与家园币。
  - Lv1~Lv4 解锁 1~4 个院落展示位，直接从角色已学会的坐骑里选出展示在自家岛上。
- **便民设施 & 副岛拓展**：
  - 主岛随等级解锁邮箱、篝火、铁砧、熔炉、普通/首领训练木桩，管家提供个人银行、邮箱、全身修理与传送石领取。
  - 达到 `SubIslandUnlockLevel`（默认 Lv3）解锁渡口往返副岛：**每日赶海拾取宝箱/漂流瓶** + **私家渔场鱼群**。
- **氛围与轻社交**：自选海岛天气与背景音乐、每日家园日常奖励、好友串门开关与 `.myhome visit` 参观（含 GM 精准进入/全局巡检）。

## 安装与首次配置

1. 将模块放到 `acore-wow/modules/mod-myhome` 目录。
2. 重新运行 CMake 并编译 `worldserver`（或动态模块 `mod_myhome`）。
3. 复制 `conf/mod-myhome.conf.dist` 为服务器配置目录下的 `mod-myhome.conf`。
4. 导入世界库 SQL：`data/sql/db-world/base/myhome_world.sql`（含自定义 NPC `202701..202708`、GameObject `405401..405443`、传送石物品 `405450`；角色库表 `模块_家园_账号信息` / `模块_家园_农田地块` / `模块_家园_已解锁外观` / `模块_家园_坐标锚点` 对应 `data/sql/db-characters/base/myhome.sql`，服务端启动时也会自动幂等建表）。
5. **进游戏校准双岛坐标（只需一次，自动写入数据库）**：
   - 飞到南海主岛合适落脚点，执行：`.myhome setpos main`
   - 飞到南海副岛合适落脚点，执行：`.myhome setpos sub`
   - 如需微调某个区域位置，站到目标点执行：`.myhome setpos <steward|house|farm|fence|ferry1|ferry2|stable|pasture|dummy|beach|fish>`

## 常用命令

- `.myhome` / `.myhome go`：传送回自家南海主岛
- `.myhome sub`：传送到副岛（解锁后）
- `.myhome leave`：离开家园并返回炉石绑定点
- `.myhome visit <角色名>`：拜访好友家园（GM 可无视权限、支持目标不在线时进入）
- `.myhome open` / `.myhome close`：开放/关闭好友串门权限
- `.myhome info`：查看家园等级、家园币、农田与相位信息
- `.myhome setpos <锚点>`（GM）：保存当前坐标为岛屿锚点并立即刷新所有激活场景
- `.myhome reload`（GM）：重载配置文件与坐标锚点

## 开启付费套装 / 代币直购

在 `mod-myhome.conf` 中设置：
- `MyHome.PaidTokenItemId = <你的代币物品ID>`
- `MyHome.RequireUnlock = 1`（可选：要求玩家付费激活家园）
- `MyHome.UnlockTokenCost = <激活所需代币数>`

配置后，家园管家会自动在【一键换主题套装】【主宅/围栏/摆件】菜单中显示“代币直购”选项。
