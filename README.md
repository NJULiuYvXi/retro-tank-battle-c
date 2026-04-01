# C 语言复古坦克大战

这是一个用 `C + SDL2` 写的独立复古坦克大战小游戏，灵感参考了 1985 年的 `Battle City` 玩法：顶部刷敌军、底部保卫基地、砖墙可破坏、钢墙更坚固、草丛遮挡、水域不可通行。

当前版本一共提供 `8` 张可选关卡，进入标题画面后可以先选关再开局。
另外还额外提供了一个 `CUSTOM MAP` 自定义关卡槽，可以进入编辑器后用鼠标拖动绘制地图。标题画面现在也支持鼠标点击选择关卡，并能进入设置页切换不同背景风格。

源码现在已经按职责拆分，不再是单文件：

- `src/main.c`：程序入口与主循环
- `src/game.c`：游戏逻辑、碰撞、AI、状态切换
- `src/render.c`：绘制与标题菜单
- `src/stages/stage_01.c` 到 `src/stages/stage_08.c`：每一关的独立关卡数据
- `src/stages/stages.c`：关卡注册表
- `src/game.h`：公共结构体、常量与函数声明

## 本地构建

当前机器已经装有 `clang` 和 `SDL2`，直接执行：

```bash
cd /Users/a/ArkCheckerGen-master/tank_battle_c
make
```

生成的可执行文件在：

```bash
./build/tank_battle
```

## 运行

```bash
cd /Users/a/ArkCheckerGen-master/tank_battle_c
./build/tank_battle
```

## 打包为 Mac 程序

如果你想把它打成可以在 `Mac M3` 电脑上双击运行的 `.app`：

```bash
cd /Users/a/ArkCheckerGen-master/tank_battle_c
make app
```

打包完成后会产出：

- `dist/Retro Tank Battle.app`：可直接拷贝到另一台 Apple Silicon Mac 上运行的应用包
- `dist/Retro Tank Battle-mac-arm64.zip`：便于分发的压缩包

这个打包过程会把 `SDL2` 一起塞进应用包里，不要求目标机器额外安装 SDL。当前产物面向 `Apple Silicon / arm64`，适合 `M1 / M2 / M3` 芯片机器。

注意：这里生成的是本地签名的应用包，不是 Apple Developer 正式签名和公证版本。如果是从网络下载到另一台 Mac，系统第一次打开时可能会提示安全警告；这种情况下可以右键应用后选择“打开”一次。

如果你还想继续打成更方便分发的 `dmg` 安装镜像：

```bash
cd /Users/a/ArkCheckerGen-master/tank_battle_c
make dmg
```

它会生成：

- `dist/Retro Tank Battle-mac-arm64.dmg`

打开 `dmg` 后可以把 `Retro Tank Battle.app` 拖到 `Applications` 里完成安装。

## 控制

- `标题画面 左/右方向键`：选择关卡
- `标题画面 鼠标点击下方关卡按钮`：直接选择关卡
- `标题画面 鼠标点击 PLAY / STYLE / EDITOR`：开始游戏 / 打开设置 / 进入自定义地图编辑器
- `标题画面选中 CUSTOM MAP 后按 E`：进入自定义关卡编辑器
- `方向键`：移动/转向
- `空格` 或 `J`：开火
- `P`：暂停
- `Enter`：开始所选关卡；结算界面返回菜单
- `设置页或编辑器按 Esc`：返回标题菜单
- `标题画面按 Esc`：退出

## 设置页

- `STYLE`：打开设置页
- `鼠标点击 CLASSIC / BLUE / WHITE`：切换不同背景和界面风格
- `BLUE`：蓝色背景风格
- `WHITE`：白色背景风格
- `BACK` 或 `Esc`：返回标题画面

## 自定义关卡编辑器

- `鼠标左键拖动`：连续铺设当前选中的地形
- `右侧工具栏`：点击选择 `清空 / 砖块 / 白色钢墙 / 草地 / 湖泊`
- `敌军配置区`：点击 `BASIC / FAST / ARMOR` 右侧的 `- / +`，自定义三种敌方坦克的数量
- `PLAY`：直接试玩当前自定义地图
- `CLEAR` 或键盘 `C`：重置自定义地图
- `BACK` 或键盘 `Esc`：返回标题菜单

其中白色钢墙就是经典坦克大战里那种打不穿的组件；编辑器里会锁定基地、玩家出生点和敌人出生点，避免把关键位置画死导致地图无法正常开始。自定义关卡中的敌军总数会跟随你设置的三种坦克数量实时变化，实际出怪也会按这份配置生成。

## 冒烟测试

无图形环境下可以跑一个自动测试：

```bash
cd /Users/a/ArkCheckerGen-master/tank_battle_c
make smoke
```

它会使用 SDL 的 dummy video driver 启动游戏逻辑并自动退出，便于快速验证成品可运行。
