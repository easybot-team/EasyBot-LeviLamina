<p align="center">
  <img src="docs/logo.png" alt="EasyBot" width="150" height="150">
</p>

<h1 align="center">EasyBot-LeviLamina</h1>

<p align="center">EasyBot 的 LeviLamina 桥接模组：把 Minecraft 基岩版服务器接入 EasyBot 主程序，实现 QQ 群与游戏内的双向消息互通、账号绑定、群聊登录等联动能力。</p>

## 简介

> 功能描述参考 [easybot-bukkit dev 分支](https://github.com/easybot-team/easybot-bukkit/tree/dev)，并按基岩版能力做了对应适配。

- **账号绑定**：游戏内 `/easybot bind` 生成验证码，群内发送「绑定 #code」完成绑定；已绑定时会先列出社交平台账号，避免重复绑定
- **消息同步**：群与服务器双向同步，支持 @ 提醒（Title、提示音）、图片、`/esay` 主动发消息
- **玩家事件**：加入 / 退出 / 死亡（含死因与凶手）同步到群
- **登录联动**：基岩版没有 AuthMe / LibreLogin，改为使用主程序下发的 `PLAYER_JOIN` 登录校验；`service.ignore_error` 控制断连时是否放行
- **聊天事件**：直接对接 LeviLamina 原生 `PlayerChatEvent`，无需聊天插件
- **皮肤**：基岩版玩家自带皮肤信息，当前上报空 `skin_url`，由 EasyBot 侧回退处理
- **基岩版**：本项目即原生基岩版实现，无需 Geyser / Floodgate，玩家名前缀保持原样
- **命令执行**：通过服务端原生命令系统执行主程序下发的命令，返回命令输出
- **聊天过滤**：可限制转发长度、屏蔽关键词、按玩家名 / UUID 屏蔽转发
- **播报冷却**：进服 / 退服 / 死亡播报支持按秒冷却，避免刷屏
- **i18n / PlaceholderAPI / ItemsAdder / Folia**：基岩版不适用，相关请求返回兼容结果

## 功能

| 功能 | 状态 | 说明 |
| --- | --- | --- |
| 游戏消息同步到 QQ | 支持 | `SYNC_MESSAGE` |
| QQ 消息同步到游戏 | 支持 | 文本 / @ / 图片 / 文件 / 表情 / 回复 分段渲染 |
| 玩家加入 / 离开同步 | 支持 | `SYNC_ENTER_EXIT_MESSAGE` |
| 玩家死亡同步 | 支持 | `SYNC_DEATH_MESSAGE`，含伤害来源死亡文本 |
| 加入前登录校验 | 支持 | `PLAYER_JOIN` 回调，可踢出并显示原因 |
| 连接失败拦截登录 | 支持 | 对应 bukkit 的 `service.ignore_error` |
| QQ 绑定 / 跨平台确认 | 支持 | `/easybot bind`、`/easybot confirm <code>` |
| 绑定成功 / 解绑通知 | 支持 | 支持绑定成功后执行控制台命令 |
| 群内 @ 提醒 | 支持 | 标题 + 音效（基岩版音效表映射） |
| 远程执行命令 | 支持 | `RUN_COMMAND`，返回命令输出 |
| 服务器信息 / 玩家列表 | 支持 | `GET_SERVER_INFO`、`PLAYER_LIST` |
| 绑定状态查询 | 支持 | `QUERY_BIND_STATUS`、`/easybot status` |
| 命令开关 / 帮助 | 支持 | `command.enabled.*`、`/easybot help` |
| 聊天过滤 | 支持 | 长度 / 关键词 / 玩家名 / UUID |
| 播报冷却 | 支持 | `/easybot config`、`sync.*_cooldown_seconds` |
| 假人过滤 | 支持 | 跳过 `Player::isSimulated()` 玩家 |
| 消息同步扣费 | 提示 | 基岩版无经济系统，配置了金额时仅提示 |
| PlaceholderAPI / RPC / NBT | 不适用 | 返回兼容的失败结果 |
| 更新检测 | 支持 | GitHub Release 比对版本，可在配置里关闭 |
| bStats 统计 | 支持 | 匿名上报环境信息，可在 `config/bstats.json` 关闭 |

> 统计信息仅包含：服务器 UUID（本地随机生成）、插件版本、BDS 版本、系统版本、CPU 核心数、在线玩家数，不含玩家名/IP。

## 构建

需要 Windows + Visual Studio C++ 工作负载 + LLVM（`clang-cl`）+ [xmake](https://xmake.io/)。

默认按 LeviLamina `26.20.3` 编译（对应 BDS 1.26.20.5 / LeviLamina 26.20.x）；如果你的服务端是 26.60.x，请重新指定版本：

```powershell
xmake f -y -p windows -a x64 -m release --target_type=server --levilamina_version=26.60.*
xmake
```

```powershell
xmake f -y -p windows -a x64 -m release
xmake
```

产物：`bin/EasyBot-LeviLamina/EasyBot-LeviLamina.dll` 与 `bin/EasyBot-LeviLamina/manifest.json`。

### 发版

- `main` 分支推送后，若 `lip.toml` 里的 `version` 对应的 `v<version>` 还没有 Release，CI 会自动创建 Release 并上传 zip。
- 也可以在本地打 tag（`git tag v1.1.0 && git push origin v1.1.0`）触发发布。
- 发新版本前记得同步修改 `lip.toml` 与 `src/easybot/Version.h` 的版本号。

> 未在 git 仓库中构建时无需打 tag：`xmake.lua` 已通过 modpacker 规则把版本固定为 `1.1.0`（发版时需与 `lip.toml` 同步修改）。
> `lip.toml` 中的仓库地址（`id` / `urls`）请替换为你自己的发布仓库。

## 安装

1. 服务器安装并启动 [LeviLamina](https://levimc.org/zh-Hans/LeviLamina/install/)（本项目默认按 `26.20.3` 编译，其它版本需用 `--levilamina_version` 重新构建）。
2. 将整个 `bin/EasyBot-LeviLamina/` 目录放入服务器的 `plugins/`（或 `mods/`）下，例如 `plugins/EasyBot-LeviLamina/EasyBot-LeviLamina.dll`。
3. 启动服务器，编辑 `plugins/EasyBot-LeviLamina/config/config.json`，填写 `service.token`。
4. 重启服务器。

## 配置

```json
{
    "version": 2,
    "service": {
        "url": "ws://127.0.0.1:26990/bridge",
        "token": "在 EasyBot 主程序生成的身份标识",
        "ignore_error": false,
        "update_notify": true
    },
    "command": {
        "allow_bind": true,
        "enabled": {
            "help": true,
            "bind": true,
            "confirm": true,
            "status": true,
            "reload": true,
            "config": true,
            "esay": true
        }
    },
    "chat_filter": {
        "game_to_group": {
            "max_length": 0,
            "blocked_keywords": [],
            "blocked_player_names": [],
            "blocked_player_uuids": []
        },
        "group_to_game": {
            "max_length": 0,
            "blocked_keywords": []
        }
    },
    "message": {
        "bind_start": "§f[§a!§f] 开始绑定,请在群 §e123456 §f输入 '绑定 #code' 进行绑定!\n§f[§c!§f] 请在§a #time §f前完成验证,到时将自动取消绑定!",
        "bind_success": "§f[§a!§f] 绑定§f §a#account §f(§a#name§f) 成功!",
        "bind_fail": "§f[§c!§f] §c绑定失败 #why",
        "sync_success": "§f[§a!§f] §f发送成功!",
        "cross_bind": "§f[§a!§f] §a#origin §f玩家请求绑定 §a#platform§f,请在群发送 确认绑定 #code",
        "not_ready": "§f[§c!§f] §cEasyBot 尚未连接,请稍后再试",
        "offline_kick": "§c服务器与 EasyBot 通信异常,请稍后重试"
    },
    "event": {
        "enable_success_event": false,
        "bind_success": ["say $player 绑定成功! QQ: $account 昵称: $name"],
        "on_at": {
            "enable": true,
            "title": "§a有人@你",
            "sub_title": "§a请及时处理",
            "find": true,
            "play_sound": true,
            "sound": 0
        }
    },
    "debug": false,
    "skip_options": {
        "skip_join": false,
        "skip_quit": false,
        "skip_chat": false,
        "skip_death": false
    },
    "sync": {
        "chat_image_support": true,
        "join_cooldown_seconds": 0,
        "quit_cooldown_seconds": 0,
        "death_cooldown_seconds": 0
    }
}
```

- `event.on_at.sound`：`0` 铁砧、`1` 叮咚、`2` 紫水晶。
- `service.ignore_error`：EasyBot 未连接时是否允许玩家进入。
- `command.enabled.*`：单独关闭 help / bind / confirm / status / reload / config / esay。
- `chat_filter.game_to_group`：转发到群前的长度与关键词限制，可按玩家名 / UUID 屏蔽。
- `chat_filter.group_to_game`：群消息转发到游戏前的长度与关键词限制。
- `sync.*_cooldown_seconds`：进服 / 退服 / 死亡播报冷却秒数，`0` 或负数关闭。

## 命令

| 命令 | 权限 | 说明 |
| --- | --- | --- |
| `/easybot bind` | 玩家 | 开始绑定 QQ |
| `/easybot bind confirm` | 玩家 | 已绑定时确认并生成新验证码 |
| `/easybot confirm <code>` | 玩家 | 确认跨平台绑定 |
| `/easybot status` | 玩家 | 查询已绑定的社交平台 |
| `/easybot info` | 所有人 | 查看连接状态 |
| `/easybot reload` | 管理员 | 重载配置并重连 |
| `/easybot config [配置项] [秒数]` | 管理员 | 查看 / 修改播报冷却 |
| `/easybot help` | 所有人 | 显示命令列表 |
| `/esay <消息>` | 所有人 | 手动同步一条消息到 QQ 群 |

## 说明与限制

- **变量（兼容 Java 版 PlaceholderAPI 写法）**：主程序查询 `PLACEHOLDER_API_QUERY` 时支持 `%xxx%` 变量，未识别的变量原样保留。

  | 变量 | 含义 |
  | --- | --- |
  | `%player_name%` `%player_uuid%` `%player_xuid%` `%player_ip%` | 玩家基础信息 |
  | `%player_x%` `%player_y%` `%player_z%` `%player_world%` | 玩家坐标与维度 |
  | `%server_online%` | 在线人数 |
  | `%server_tps%` `%server_msp%` | TPS 与每 tick 耗时 |
  | `%server_memory%` | 进程内存占用（MB） |
  | `%server_uptime%` | 已运行秒数 |
  | `%easybot_version%` `%easybot_connected%` | 模组版本 / 连接状态 |

- 仅支持 `ws://`。`wss://` 需要内置 TLS，尚未实现（Bukkit 版由 Java-WebSocket 库提供）。
- 登录校验在玩家进入后异步完成（最长等待 5 秒），与 bukkit 的 `AsyncPlayerPreLoginEvent` 语义等价。
- 基岩版命令参数按空格分词，`/esay` 使用 RawText，可携带空格（无需引号）。
- 死亡消息会尝试用 BDS 自带的 `resource_packs/*/texts/zh_CN.lang`（回退 `en_US.lang`）翻译 `death.*` 键；找不到语言文件时回退为「玩家 死了」。
  
  > 说明：Bukkit 版有 `i18n` + `VanillaLanguageFileFetcher` 会自行下载官方语言文件；本模组直接复用 BDS 自带语言文件，不联网下载（见 [issue #1](https://github.com/easybot-team/EasyBot-LeviLamina/issues/1)）。

- `RUN_COMMAND` 的原版命令输出已改用 BDS 的 `getUserMessage()` 翻译，并去掉了 `§` 样式码，与 Bukkit 版的纯文本输出一致。
- 与 Bukkit 版配置的差异：
  - `adapter.native_rcon`：基岩版没有 Bukkit RCON 接口，不需要（命令直接走 `CommandRegistrar`）。
  - `geyser.ignore_prefix`：BDS 玩家本身就是基岩版，不存在 Floodgate 前缀，不需要。
  - `service.update_notify`：启动时通过 GitHub API 检测新版本（默认开启），有新版本会在控制台提示下载地址；关闭后不再请求网络。
- 项目实现 EasyBot Bridge 协议：`op` = 0 Hello / 1 Identify / 2 HeartBeat / 3 IdentifySuccess / 4 Packet / 5 CallBack。
- 连接保活：应用层心跳 + WebSocket ping，60 秒无任何数据会自动断开重连。
- 与 EasyBot 主程序交互的接口参考：<https://github.com/easybot-team/easybot-bridge>

## 目录结构

```
src/easybot/
├── Bridge.cpp        桥接协议与重连、心跳
├── Config.h          配置结构
├── EasyBotMod.cpp    生命周期、命令、工具
├── Events.cpp        游戏事件与下行数据包处理
├── Utils.cpp         Base64 / SHA1 / 文本工具
├── WsClient.cpp      最小 WebSocket 客户端（WinSock）
└── Version.h         版本与作者
```

## 许可

MIT © 2026 阿清
