# 限时餐厅 (Timed Restaurant)

2026 年《程序设计范式》期末项目 — 选题二（参考《胡闹厨房》），基于 **C++17** 与 **Cocos2d-x 4.0** 开发。

## 文档索引
- 架构与玩法设计：[docs/design_plan.md](docs/design_plan.md)
- 三人团队分工与协作规范：[docs/team_plan.md](docs/team_plan.md)

---

## 开发环境与依赖
- **C++ 标准**：C++17
- **游戏引擎**：Cocos2d-x 4.0（MIT License，源码与第三方依赖单独存放于 `third_party/cocos2d/`，不纳入 Git 源码追踪）
- **构建工具**：CMake >= 3.16、Ninja（macOS 推荐）或 Visual Studio 2022（Windows）
- **资源同步**：Python 3.8+（Cocos2d-x 的 `sync_folder.py` 在构建时复制 `Resources/`）
- **macOS**：Xcode Command Line Tools（Apple Silicon 需通过 Rosetta 2 以 `x86_64` 架构构建以匹配 Cocos2d-x 4.0 预编译库）
- **Windows**：Visual Studio 2019/2022（勾选“使用 C++ 的桌面开发”）

---

## 获取 Cocos2d-x 4.0（首次配置）

将 Cocos2d-x 4.0 源码及其 `metal-support-22` 第三方预编译库解压至 `third_party/cocos2d/`：

```bash
# 1. 下载 Cocos2d-x 4.0 源码与第三方预编译依赖
curl -L -o /tmp/cocos2d-x-4.0.zip https://github.com/cocos2d/cocos2d-x/archive/refs/tags/cocos2d-x-4.0.zip
curl -L -o /tmp/cocos2d-deps.zip https://github.com/cocos2d/cocos2d-x-3rd-party-libs-bin/archive/metal-support-22.zip

# 2. 解压至 third_party/cocos2d
mkdir -p third_party
unzip -q /tmp/cocos2d-x-4.0.zip -d /tmp
mv /tmp/cocos2d-x-cocos2d-x-4.0 third_party/cocos2d
unzip -q /tmp/cocos2d-deps.zip -d /tmp
cp -R /tmp/cocos2d-x-3rd-party-libs-bin-metal-support-22/* third_party/cocos2d/external/
```

---

## 构建与运行

### macOS（Apple Silicon / Intel）
> **新版 macOS SDK（macOS 14+ / Apple Clang 16+）兼容补丁**（如首次编译报错）：
> 1. `third_party/cocos2d/cocos/2d/CCFontAtlas.cpp` 中两处 `iconv_close(_iconv)` / `iconv(_iconv, ...)` 改为 `static_cast<iconv_t>(_iconv)`。
> 2. `third_party/cocos2d/cocos/audio/apple/AudioCache.h` 顶部补充 `#include <functional>`。

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
  -DCMAKE_OSX_ARCHITECTURES=x86_64 \
  -DCMAKE_BUILD_TYPE=Debug

cmake --build build -j
open build/bin/TimedRestaurant/TimedRestaurant.app
```

### Windows（Visual Studio）
```powershell
cmake -S . -B build -A Win32 -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --config Debug -j
```

### 仅编译并运行纯 C++ 核心逻辑单元测试（无需 Cocos2d-x）
```bash
cmake -S . -B build-tests -DBUILD_GAME=OFF -DBUILD_TESTS=ON
cmake --build build-tests -j
ctest --test-dir build-tests --output-on-failure
```

---

## 基本操作说明（开发中）
- `W / A / S / D` 或方向键：移动角色
- `Space` / `J`：拾取 / 放置 / 装盘 / 出餐
- `K` / `E`：切配食材
- `P` / `ESC`：暂停 / 继续
- 主菜单 `SELECT LEVEL`：选择「街角小馆」或「双岛快餐店」
- 暂停遮罩：继续游戏 / 重新开始 / 返回选关
- 关卡计时结束后：进入结算界面，可重玩、进入下一关或返回主菜单
- 嘿嘿嘿走过路过不要错过！我正在厨房胡闹，你也来加入吧!
- 嘿嘿我又来喽！南腔北调啥菜都有，满汉全席样样齐全，只要给钱给的多，其他什么都好说！
