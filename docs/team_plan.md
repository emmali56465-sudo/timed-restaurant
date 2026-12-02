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

### 3.2 四阶段里程碑
1. **阶段一（骨架与接口锁定）**：跑通 Cocos2d-x 空白窗口、完成 Git 仓库初始化（**12 月 6 日前**在课程共享文档登记分组与 Git 地址）、共同定稿 `src/core/Types.h` 与核心头文件接口。
2. **阶段二（并行开发）**：成员 A 完成 `src/core/` 并通过单元测试；成员 B 跑通地图渲染与角色移动碰撞；成员 C 完成菜单/选关/结算与 HUD 原型。
3. **阶段三（全模块联调）**：将 `GameWorld` 对接至 `GameScene` 与 HUD，完成 2 张地图试玩、暂停/重开、错单/烧焦/超时等全部基础要求验收。
4. **阶段四（打磨与交付）**：按需补充加分项（如连续出餐奖励/双人同屏），完善 `README.md`、项目文档与 AI 使用说明，打包源码与可执行程序并演练答辩。
