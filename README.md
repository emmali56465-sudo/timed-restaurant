# 限时餐厅 (Timed Restaurant)

2026 年《程序设计范式》期末项目 — 选题二（参考《胡闹厨房》），基于 **C++17** 与 **Cocos2d-x 4.0** 开发。

## 文档索引
- 期末项目设计文档：[docs/project_report.md](docs/project_report.md)
- AI 辅助开发对话记录（精简合并版）：[docs/ai_conversations.md](docs/ai_conversations.md)
- 游戏使用与操作教程：[docs/user_guide.md](docs/user_guide.md)
- 架构与玩法设计：[docs/design_plan.md](docs/design_plan.md)
- 三人团队分工与协作规范：[docs/team_plan.md](docs/team_plan.md)
- Git 个人贡献统计：[docs/contributions.md](docs/contributions.md)
- 第三方库与素材许可登记：[Resources/CREDITS.md](Resources/CREDITS.md)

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

## 基本操作说明
- **单人模式（1P SOLO）**：
  - `W / A / S / D` 或方向键：移动角色
  - `Space` / `J`：拾取 / 放置 / 装盘 / 出餐 / 丢弃垃圾
  - 长按 `E` / `K`：在切菜板切配食材（约 2 秒）或在打包台封装外带餐盒（约 1.5 秒）
  - `P` / `ESC`：暂停 / 继续（同步冻结关卡、订单与加工计时）
- **同屏双人协作模式（2P LOCAL CO-OP）**：在选关页点击模式横幅或按 `M` / `Tab` 切换
  - **P1**：`W / A / S / D` 移动，`Space` / `F` 交互，长按 `E` 切配/打包
  - **P2**：方向键移动，`Enter` / `J` / `/` 交互，长按 `K` / `Right Shift` 切配/打包
- **完整玩法**：含 2 张原创厨房地图、5 种食材、9 类工位（含灶台、油炸锅与外带打包台）、4 道菜品（沙拉 / 牛排 / 汉堡 / 薯条）、随机堂食/外带订单（统一 65 秒独立倒计时，外带打包额外 +30 分）与连续出餐 Combo 奖励；详细步骤见 [docs/user_guide.md](docs/user_guide.md)。
