# StarterKit

BDS + LeviLamina 原生 C++ 新手礼包模组。玩家进服自动发一套起步物资，也能手动领，按 XUID 记账，冷却可以设成一次性或每隔几天再领一次。

## 装

1. 服务端先装好 LeviLamina 26.60.x（BDS 1.26.60）
2. 解压 `StarterKit-server-windows-x64.zip`，把 `StarterKit/` 整个放进 `mods/`
3. 起服。第一次会在 `mods/StarterKit/config/config.json` 写一份默认配置

```
mods/
└── StarterKit/
    ├── StarterKit.dll
    ├── manifest.json
    ├── config/
    │   └── config.json     ← 第一次启动才有
    └── data/
        └── claims.json     ← 领取台账
```

日志里出现 `StarterKit 已加载：5 组物品，已领取 0 人` 就是加载上了。

## 玩家命令

普通玩家能用：

| 命令 | 干什么 |
| --- | --- |
| `/kit` | 领一份新手礼包 |
| `/kit info` | 礼包状态：开关、自动发放、冷却、条目数、已发放人数 |
| `/kit help` | 帮助 |

`/kit info` 里看到条目数不对，多半是配置里有非法物品 id 或超过组数上限，去日志里找警告。

## 管理命令

权限 `GameDirectors`，OP 和控制台能用。

| 命令 | 干什么 |
| --- | --- |
| `/skit give <玩家>` | 直接向在线玩家发一份，不记账，不计冷却 |
| `/skit reset <玩家>` | 清掉该玩家的领取记录（玩家要在线） |
| `/skit resetall` | 清空全部领取记录 |
| `/skit reload` | 重读配置与台账 |
| `/skit status` | 一行配置快照：`enabled=… autoClaim=… cooldownDays=… items=… claimed=…` |

## 配置

`mods/StarterKit/config/config.json`，改完 `/skit reload`。

| 键 | 默认 | 说明 |
| --- | --- | --- |
| `enabled` | `true` | 总开关。关掉后 `/kit` 直接拒绝，`/skit give` 不受影响 |
| `autoClaim` | `true` | 玩家进服时自动发一份（走和 `/kit` 同一套资格判断） |
| `cooldownDays` | `0` | 0 = 一辈子只能领一次；大于 0 时每隔 N 天可再领 |
| `minPlayMinutes` | `0` | 0 = 不限制；大于 0 时需要本次在线满 N 分钟才能领 |
| `items` | 见下表 | 礼包条目，数组，每项 `{ "type": "minecraft:bread", "count": 16 }` |

默认礼包：铁镐、铁斧、铁锹各 1，面包 16 个，火把 16 根。

配置校验：

- 物品 id 只允许小写字母、数字、`:` `_` `.` `-`，长度 3..64，必须带命名空间；不合法的条目被丢掉并写日志
- `count` 钳到 1..64，同一个 id 出现多次会合并并封顶 64
- 条目最多 27 组（玩家背包 36 格留出拾取空间），超出的截断
- 所有条目都非法或 `items` 为空时回退默认礼包
- `cooldownDays` 钳到 0..3650，`minPlayMinutes` 钳到 0..10080

## 领取判定

`/kit` 和进服自动发放走同一个 `claim`：

1. `enabled` 关着 → 拒绝
2. `minPlayMinutes` 大于 0 且本次在线时间不够 → 拒绝，提示差多少
3. 没领过 → 放行
4. `cooldownDays <= 0` 且领过 → 拒绝「你已领取过新手礼包」
5. 冷却中 → 提示还要等几天
6. 放行后先算需要多少格背包：空位不够直接拒绝，资格保留；再校验每个物品 id 服务端认不认，有一个不认就整份不发
7. 发完记账（XUID、名字、时间、次数）

## 数据

`mods/StarterKit/data/claims.json`，按 XUID 存：`name`、`claimedAt`、`times`。玩家改名不影响资格。

## 自己编

要 Windows、xmake、clang-cl：

```
xmake f -y -p windows -a x64 -m release --toolchain=clang-cl
xmake -y
```

产物在 `bin/`，modpacker 打成 `StarterKit/` 目录。

core 层不依赖 LeviLamina：

```
g++ -std=c++20 -Wall -Wextra -I src tests/core_tests.cpp src/core/*.cpp -o t && ./t
```

16 个断言，覆盖物品 id 校验、冷却与在线时间判定、组数计算、配置归一化。

## 许可

MIT