# 选题二《限时餐厅》三人团队分工与协作规范

> 对应课程要求：`2026 年《程序设计范式》期末项目` — 选题二（参考《胡闹厨房》）  
> 核心原则：职责清晰、低代码冲突、Git 提交记录真实均衡、答辩模块可独立讲解。

---

## 1. 开发环境要求（是否三人都需要配置？）

- **必配工具（全员）**：`Git` + `CMake` + 本地 C++ 编译器（macOS 用 Xcode Command Line Tools，Windows 用 Visual Studio C++ 工具链）。
- **Cocos2d-x 4.0 环境**：
  - **推荐做法**：3 个人全部配置好 Cocos2d-x 4.0（基于 CMake）。第一位同学跑通并将步骤写入 `README.md` 后，其余成员按步骤复现即可，联调效率最高。
  - **错峰/折中做法**：由于项目采用 **Logic (`src/core/`) 与 View (`src/view/`) 分离架构**，负责纯 C++ 核心逻辑的成员在前期开发与单元测试阶段**不依赖 Cocos2d-x**，仅需 CMake 与 C++ 编译器即可独立编译测试；负责场景与 UI 的两位成员则必须配置 Cocos2d-x。
- **跨平台说明（macOS 与 Windows 混用）**：
  - macOS **不需要**安装 Visual Studio，使用 Xcode Command Line Tools + CMake + VS Code / CLion 即可完成全部开发与编译。
  - 若团队中同时有 macOS 和 Windows 成员，统一通过 `CMakeLists.txt` 管理构建，不要提交本地 IDE 生成的工程缓存文件；期末可同时产出一份 macOS `.app` 和一份 Windows `.exe`（还能对应“跨平台运行”加分项）。

---

## 2. 三人分工方案

| 角色 | 核心负责模块 | 对应目录/文件 | 答辩重点展示内容 |
| :--- | :--- | :--- | :--- |
| **成员 A**<br>核心规则与数据层 | • 食材状态机与餐盘组合（`Item` / `Ingredient` / `Plate`）<br>• 7 类工位多态交互（`Station` 基类及切配、加热烧焦、装盘、取料、出餐、清理子类）<br>• 菜谱判定（`RecipeBook`）与订单队列/计分（`OrderManager`）<br>• 核心逻辑单元测试（加分项） | `src/core/Item.*`<br>`src/core/Station.*`<br>`src/core/Recipe.*`<br>`src/core/Order.*`<br>`tests/` | 继承与多态、`std::unique_ptr` 所有权转移、STL 算法、规则边界单元测试 |
| **成员 B**<br>地图、物理与主游戏场景 | • 玩家移动、朝向与 AABB 碰撞（`Player`）<br>• 2 张原创厨房地图布局与加载（`KitchenMap` / `LevelConfig`）<br>• 顶层协调器与统一时钟（`GameWorld`）<br>• 主游戏界面渲染（`GameScene`：地图、角色、物品、工位高亮、进度条、键盘输入） | `src/core/Player.*`<br>`src/core/KitchenMap.*`<br>`src/core/GameWorld.*`<br>`src/view/GameScene.*` | 组合设计、Logic/View 解耦、统一计时（暂停同步冻结）、碰撞与交互反馈 |
| **成员 C**<br>UI 流程、HUD 反馈与工程文档 | • 流程场景：`MenuScene`、`LevelSelectScene`、`ResultScene`<br>• 局内 HUD：多订单卡片（食材/加工方式图标与独立倒计时）、暂停遮罩层<br>• 交互反馈：错单/烧焦/超时/非法操作飘字提示与动效<br>• 素材整理（注明来源与许可）、`README.md`、项目设计文档与答辩材料 | `src/view/MenuScene.*`<br>`src/view/LevelSelectScene.*`<br>`src/view/ResultScene.*`<br>`src/view/HudLayer.*`<br>`Resources/`、`docs/` | 场景状态流转、事件驱动 UI（`GameEventBus`）、工程规范与文档完整性 |

> **微调选项**：如希望三人均编写核心逻辑代码，可将 `OrderManager` 与 `RecipeBook` 划归成员 C 负责。

---

## 3. Git 协作与开发里程碑

### 3.1 分支与提交规范（课程将核查个人提交记录）
1. **`main` 分支保护**：始终保持可编译运行状态。
2. **功能分支开发**：每人从 `main` 创建独立分支（如 `feat/core-stations`、`feat/game-scene`、`feat/ui-hud`），完成小模块后合并回 `main`。
3. **小步频繁提交**：每完成一个明确的小功能或修复一个 Bug 即提交一次，写清提交信息（如 `feat(core): implement Stove cooking and burning state machine`），避免临近截止一次性大提交。
4. **严格配置 `.gitignore`**：忽略 `build/`、`cmake-build-*`、`.vscode/`、`.DS_Store` 等本地产物与缓存，不将庞大构建产物提交进仓库。

### 3.2 渐进式分阶段开发计划（由简到繁，先跑通闭环）

> 前置准备（已完成）：跑通 Cocos2d-x 4.0 窗口、完成 Git 仓库初始化与公共基础文件（`src/core/Types.h`、`.clang-format`、`Resources/CREDITS.md`、`tests/CoreLogicTests.cpp`），并于 **12 月 6 日前**在课程共享文档登记分组与 Git 地址。

#### 第一阶段：最小可玩闭环（MVP — “能走、能拿、能切、能装盘交 1 道菜”）
- **阶段目标**：暂不引入烧焦、多订单、多关卡和复杂菜谱，用最简纯色色块画面把完整游戏链路跑通。
- **范围限定**：
  1. **角色与地图基础**：1 张极简矩形测试厨房（地板 + 围墙），角色可 WASD 移动、撞墙/工位会停住、面朝工位高亮。
  2. **物品与单持规则**：实现 `Ingredient`（先只放**生菜** 1 种）与 `Plate`（餐盘），角色同一时间最多持有 1 件物品。
  3. **4 个最基础工位**：`IngredientCrate`（拿生菜）→ `ChoppingBoard`（切配进度条）→ `Counter` / `PlateDispenser`（拿盘装盘）→ `ServingWindow`（交菜加分）。
  4. **最简界面流转**：`MenuScene` 点击“开始游戏”进入 `GameScene`，顶部显示当前分数与 1 张固定测试订单。
- **本阶段三人分工**：
  - **成员 A**：实现 `Item`（`Ingredient` / `Plate`）及上述 4 类基础工位，补充对应单元测试。
  - **成员 B**：实现 `Player`（移动与 AABB 碰撞）、最简测试地图、`GameWorld` 主循环及 `GameScene` 纯色块渲染与键盘输入。
  - **成员 C**：完善 `MenuScene`（开始游戏/退出按钮）跳转至 `GameScene`，并在顶部实现最简分数与操作提示栏。
- **阶段验收标准**：打开窗口 → 点开始 → 拿生菜 → 切菜板切好 → 装盘 → 送出餐口 → 提示成功且分数增加。

#### 第二阶段：补齐选题二全部硬性基础功能（往闭环里“插模块”）
- **阶段目标**：100% 覆盖选题二全部硬性基础要求（4 种食材、7 类工位含加热进度与超时烧焦、3 道递进菜谱、多订单并行与独立倒计时、2 张原创厨房地图、选关/暂停同步冻结/重开/结算完整流程）。
- **本阶段三人分工**：
  - **成员 A（菜谱与订单引擎）**：
    1. 新建 `src/core/Recipe.h/.cpp`：实现 `Recipe` 与 `RecipeBook`（田园沙拉、香煎牛排、经典汉堡 3 道菜，忽略装盘顺序匹配、烧焦物判无效）。
    2. 新建 `src/core/Order.h/.cpp`：实现 `Order` 与 `OrderManager`（多订单并行独立倒计时、同菜品按**剩余时间最短**优先匹配且仅结算 1 张、错单/烧焦/超时不加分并广播事件）。
    3. 在 `tests/CoreLogicTests.cpp` 补充菜谱组合、多订单优先匹配、错单/烧焦/超时边界单元测试。
  - **成员 B（双地图、状态协调与场景反馈）**：
    1. 扩展 `src/core/KitchenMap.*`：实现 **2 张原创地图**（关卡 1 街角小馆 / 关卡 2 双岛快餐店），布全 7 类工位（4 种取料箱、切菜板、灶台、普通台面、餐盘架、出餐口、垃圾桶）。
    2. 升级 `src/core/GameWorld.*`：接入 `RecipeBook` 与 `OrderManager`、关卡总倒计时、`Pause()` / `Resume()`（同步冻结关卡/订单/灶台计时）与 `Reset()`（恢复初始态）。
    3. 升级 `src/view/GameScene.*`：补齐工位占用物品渲染、切配/加热进度条、灶台即将烧焦警告闪烁及工位文字标签。
  - **成员 C（全流程界面与 HUD 反馈）**：
    1. 新建 `src/view/LevelSelectScene.h/.cpp`（选择关卡 1 / 关卡 2），与 `MenuScene` 接通。
    2. 升级 `src/view/HudLayer.*`：顶部多订单卡片栏（显示菜名、所需食材/加工方式图标与独立倒计时条）、关卡总倒计时、订阅 `GameEventBus` 显示错单/烧焦/超时/非法操作可见提示、**暂停遮罩层**（继续 / 重新开始 / 返回选关）。
    3. 新建 `src/view/ResultScene.h/.cpp`（展示得分、目标分、达标结果、重玩/返回菜单）；同步完善 `CMakeLists.txt` 与 `Resources/CREDITS.md`。
- **阶段验收标准**：
  - 2 张地图均可正常选关进入，并能演示明显的布局或订单组合差异；
  - 3 道菜均可完整做出并正确计分（合并两种食材的沙拉、经切配+加热两类工位的牛排、三食材汉堡）；
  - 灶台加热有可见进度条，超时未取会烧焦并可通过垃圾桶清理；
  - 错单、烧焦菜品、超时订单均不得分且有明确可见反馈；
  - 暂停时关卡、订单与加工计时同步暂停，重开后恢复关卡初始状态；计时结束后进入结算界面显示达标结果。

#### 第三阶段：体验打磨、单元测试与加分项交付
1. 完善 `tests/CoreLogicTests.cpp`，覆盖菜谱组合、加热烧焦、多订单匹配、暂停/重开等核心规则与边界条件。
2. 替换色块为清晰的 2D 图标/素材（并在 `Resources/CREDITS.md` 注明来源与许可），优化进度条、高亮和飘字反馈。
3. 按时间余量叠加加分项（如**连续出餐 Combo 奖励**或**同屏双人协作**）。
4. 完善 `README.md`、项目设计文档（含 C++ 特性说明与 AI 使用记录），打包源码与可执行程序并演练答辩。
