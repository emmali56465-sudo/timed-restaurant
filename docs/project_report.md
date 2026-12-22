# 《限时餐厅 (Timed Restaurant)》期末项目设计文档

> **课程**：2026 年《程序设计范式》期末项目  
> **选题**：参考选题二 — 限时餐厅（参考《胡闹厨房》）  
> **技术栈**：C++17 + Cocos2d-x 4.0（CMake 跨平台构建）+ Git  
> **仓库地址**：`https://github.com/emmali56465-sudo/timed-restaurant.git`

---

## 1. 项目概览与团队分工

### 1.1 项目简介
本项目是一款俯视角 2D 限时烹饪经营游戏。玩家在厨房中移动角色、拾取食材、使用不同功能的加工工位完成切配、加热与装盘，并在订单倒计时结束前准确交付以获取分数与连击奖励，在限定时间内达到关卡目标分数即可通关。

### 1.2 团队分工与协作说明
团队采用 **Logic (`src/core/`) 与 View (`src/view/`) 严格分层**的架构，三位成员通过 Git 功能分支与 Pull Request 协作（详细提交统计见 `docs/contributions.md`）：

| 成员 | GitHub 账号 | 核心负责模块 |
| :--- | :--- | :--- |
| **沈奕辰** | `emmali56465-sudo` | 公共接口 `Types.h`、物品体系 `Item.*`、多态工位体系 `Station.*`、菜谱匹配 `Recipe.*`、订单调度与连击 `Order.*`、核心单元测试 `CoreLogicTests.cpp`、技术文档与 macOS 构建/输入法适配 |
| **徐若涵** | `Sissi-Cora` | 角色物理碰撞 `Player.*`、网格地图 `KitchenMap.*`、双关卡配置与自检 `LevelConfig.*`、世界协调器 `GameWorld.*`、结算快照 `GameResult.h`、主游戏场景渲染与动画 `GameScene.*`、油炸锅工位 `Fryer` 与薯条菜品扩展 |
| **牛妤澄** | `sina-hihihi` | 主菜单 `MenuScene.*`、选关界面 `LevelSelectScene.*`、结算界面 `ResultScene.*`、顶部多订单 HUD 与暂停遮罩 `HudLayer.*`、27 张精灵素材绘制与许可登记 `Resources/CREDITS.md`、Windows 平台适配 |

---

## 2. 游戏规则与内容设计（对照选题二全部基础要求）

### 2.1 食材状态机与 9 类工位
游戏包含 **5 种食材**（生菜 `Lettuce`、番茄 `Tomato`、牛肉 `Beef`、面包 `Bun`、土豆 `Potato`），状态流转如下：

```mermaid
stateDiagram-v2
    [*] --> kRaw
    kRaw --> kChopped: 切菜板 ChoppingBoard (按住 E/K 切配 2s)
    kChopped --> kCooked: 灶台 Stove (牛肉煎制 4s) / 油炸锅 Fryer (土豆炸制 3s)
    kCooked --> kBurnt: 灶台超时 5s 或油炸锅超时 4s 未取出 (红框闪烁 -> 烧焦)
    kBurnt --> [*]: 垃圾桶 TrashBin 丢弃或清空餐盘
```

9 类工位具备完全不同的交互行为：
1. **取料箱 (`IngredientCrate`)**：空手交互无限生成对应种类的 `kRaw` 食材（共 5 种）；箱顶也可临时放物。
2. **切菜板 (`ChoppingBoard`)**：仅接受可切食材（生菜/番茄/牛肉/土豆）；按住切配键推进进度（不烧焦）；切好后可直接拿盘装走。
3. **灶台 (`Stove`)**：仅接受已切好的牛肉（`kChopped`）；自动计时加热（4s）并显示可见进度条，熟后进入 5 秒宽限期（红色警告闪烁），超时变为 `kBurnt` 并广播 `kItemBurnt` 事件。
4. **油炸锅 (`Fryer`，可选加分项·新加工方式)**：仅接受已切好的土豆（`kChopped`）；自动计时炸制（3s），熟后进入 4 秒更紧凑的宽限期（红色警告闪烁），超时变为 `kBurnt` 并广播 `kItemBurnt` 事件。
5. **打包工位 (`PackingStation`，自拟加分项·外带订单)**：接受非空且未烧焦的装盘菜品，长按操作键（`E`/`K`）约 **1.5 秒**打包为外带餐盒（不烧焦，完成后飘出青色 `PACKED!`）；已打包的餐盒不可继续加料。
6. **普通台面 (`Counter`)**：临时放物、取物及双向装盘合并（无论盘子在手里还是台面上）。
7. **餐盘架 (`PlateDispenser`)**：提供干净空餐盘，出餐后自动回收循环使用。
8. **出餐口 (`ServingWindow`)**：仅接受非空餐盘，校验菜品与堂食/外带状态是否匹配，结算并回收餐盘（若外带订单忘记打包则保留手中菜品并提示先去 `PACK` 打包）。
9. **垃圾桶 (`TrashBin`)**：手持食材直接销毁；手持餐盘/餐盒清空内容（含烧焦物）并恢复为未打包的干净空餐盘。

### 2.2 菜谱与装盘判定
`RecipeBook` 内置 **4 道递进菜品**（忽略食材放入餐盘的先后顺序，空盘或含烧焦物判无效）：

| 菜品 | 所需食材与状态 | 规则覆盖说明 | 基础分 | 订单时长 |
| :--- | :--- | :--- | :---: | :---: |
| **Garden Salad（田园沙拉）** | `Lettuce(Chopped)` + `Tomato(Chopped)` | 合并 2 种食材 | 100 | 65s |
| **French Fries（炸薯条）** | `Potato(Cooked)` | 依次经过 **切配 → 油炸锅** 两类工位（新加工方式） | 120 | 65s |
| **Pan-Seared Steak（香煎牛排）** | `Beef(Cooked)` | 依次经过 **切配 → 灶台加热** 两类工位 | 150 | 65s |
| **Classic Burger（经典汉堡）** | `Bun(Raw)` + `Beef(Cooked)` + `Lettuce(Chopped)` | 多食材合并 + 多工位协作 | 220 | 65s |

每道菜谱携带 `prep_summary` 字段，HUD 订单卡片实时展示所需食材与加工方式。

### 2.3 订单匹配、外带规则与连击计分（文档约定）
- **随机出单与多订单独立倒计时**：`OrderManager` 使用 C++ `<random>`（`std::mt19937` + `std::uniform_int_distribution`）从当前关卡订单池随机抽取出菜，并以 40% 概率随机生成**外带订单（`[TO-GO]`）**；每局/每次重开均有独立随机序列；同局最多同时存在 4 张订单，每张订单统一限时 **65 秒**且各自独立倒计时；若当前无订单则立即补单。
- **同菜品多订单与堂食/外带匹配约定**：`OrderManager::TryServe()` 严格要求**菜品匹配且堂食/外带状态一致**（外带订单必须先在 `PackingStation` 打包，堂食订单不可打包），同条件下选取**剩余时间最短（最紧急优先）的一张**进行结算，且每次**仅结算 1 张**。
- **计分与异常反馈**：
  - 正确交付得分 = `菜品基础分 + 剩余时间小费(0~30) + 外带打包奖励(+30) + 连续出餐 Combo 奖励`；
  - **错单、烧焦菜品、无法识别菜品、超时订单、堂食/外带包装不匹配**均不得分（`0` 分）并断连，同时通过 `GameEventBus` 弹出明确可见反馈（其中外带未打包会在出餐口友好保留手中成品并提示先去 `PACK` 工位打包）。
- **连续出餐奖励（可选加分项）**：连续正确交付第 2 单起触发 `COMBO x2, x3...`，每连击额外奖励 `+10` 分（单单连击加成封顶 `+50` 分）；若出现错单、烧焦或任意订单超时，当前连击归零，同时保留本局最高连击 `max_combo` 展示于结算界面。

### 2.4 两张原创厨房地图与暂停/重开机制
- **关卡 1 · Street Kitchen（街角小馆）**：U 型环绕紧凑动线（取料→切配→油炸/煎制→装盘→出餐顺时针排布），订单池为 `Garden Salad + Pan-Seared Steak + French Fries`，限时 120s，目标分 400。
- **关卡 2 · Twin Island（双岛快餐店）**：中央左右两座 `2×2` 岛台分隔备料加热区与取料装盘区，订单池新增 `Classic Burger`（共 4 道菜），限时 150s，目标分 650。
- **统一时钟保证**：`GameWorld::Tick(dt)` 是关卡倒计时、订单倒计时与所有工位加工计时的唯一驱动入口；`Pause()` 将状态切为 `kPaused` 后整帧跳过 `Tick()` 与输入，**结构上保证暂停时三类计时严格同步冻结**；`Reset()` 重建地图、工位、玩家与订单管理器，彻底恢复关卡初始状态。

---

## 3. 面向对象架构设计

### 3.1 分层解耦架构
- **`src/core/`（纯 C++17 核心逻辑层）**：零 Cocos2d-x 头文件依赖，完整封装游戏状态、规则、碰撞与事件广播，可脱离图形界面独立编译运行单元测试。
- **`src/view/`（Cocos2d-x 视图表现层）**：负责场景切换（`MenuScene` → `LevelSelectScene` → `GameScene` + `HudLayer` → `ResultScene`）、精灵渲染、键盘输入与订阅 `GameEventBus` 播放视觉反馈。

### 3.2 核心类图

```mermaid
classDiagram
    class GameWorld {
        -GameState state_
        -float remaining_time_
        -LevelConfig config_
        -RecipeBook recipe_book_
        -unique_ptr~OrderManager~ order_manager_
        -vector~unique_ptr~Station~~ stations_
        -KitchenMap map_
        -Player player_
        -unique_ptr~Item~ held_
        -GameEventBus events_
        +Update(Vec2f, float)
        +Tick(float)
        +Interact()
        +Chop(float)
        +Pause()
        +Resume()
        +Reset()
        +GetResult() GameResult
    }

    class Item {
        <<abstract>>
        +GetCategory() ItemCategory*
        +GetDisplayName() string*
        +Clone() unique_ptr~Item~*
    }
    class Ingredient {
        -IngredientType type_
        -IngredientState state_
        +CanChop() bool
        +Chop() bool
        +CanCook() bool
        +MarkCooked() bool
        +MarkBurnt() bool
        +IsPlateable() bool
    }
    class Plate {
        -vector~Ingredient~ ingredients_
        +CanAdd(Ingredient) bool
        +AddIngredient(Ingredient) bool
        +GetSpecs() vector~IngredientSpec~
        +HasBurnt() bool
        +Clear()
    }

    class Station {
        <<abstract>>
        #StationType type_
        #GridPos pos_
        #unique_ptr~Item~ item_
        +Interact(unique_ptr~Item~&, GameEventBus&) bool*
        +Action(float, GameEventBus&) bool
        +Update(float, GameEventBus&)
        +GetProgress() optional~float~
        +IsBurningWarning() bool
        #TryCombineWithPlate(unique_ptr~Item~&, GameEventBus&) bool
    }

    class Counter
    class IngredientCrate
    class ChoppingBoard
    class Stove
    class Fryer
    class PackingStation
    class PlateDispenser
    class ServingWindow
    class TrashBin

    class RecipeBook {
        -vector~Recipe~ recipes_
        +RegisterRecipe(Recipe)
        +Match(Plate) optional~RecipeId~
    }
    class OrderManager {
        -vector~Order~ active_orders_
        -int current_combo_
        -int max_combo_
        +Update(float, GameEventBus&)
        +TryServe(Plate, GameEventBus&) OrderServeOutcome
    }

    GameWorld *-- KitchenMap
    GameWorld *-- Player
    GameWorld *-- RecipeBook
    GameWorld *-- OrderManager
    GameWorld o-- Station
    GameWorld o-- Item
    Station o-- Item
    Item <|-- Ingredient
    Item <|-- Plate
    Plate *-- Ingredient
    Station <|-- Counter
    Station <|-- IngredientCrate
    Station <|-- ChoppingBoard
    Station <|-- Stove
    Station <|-- Fryer
    Station <|-- PackingStation
    Station <|-- PlateDispenser
    Station <|-- ServingWindow
    Station <|-- TrashBin
```

### 3.3 关键交互时序图（出餐交付与反馈）

```mermaid
sequenceDiagram
    participant View as GameScene / HudLayer
    participant World as GameWorld
    participant Win as ServingWindow
    participant Order as OrderManager
    participant Book as RecipeBook
    participant Bus as GameEventBus

    View->>World: Interact()
    World->>Win: Interact(held_, events_)
    alt 手持非空餐盘
        Win->>Order: TryServe(plate, events_)
        Order->>Book: Match(plate)
        alt 匹配成功且存在活跃订单
            Order-->>Order: 选取同菜品中 remaining_time 最短的 1 张
            Order-->>Order: 计算基础分 + 时间小费 + Combo 加成
            Order->>Bus: Emit(kOrderCompleted, score_delta)
            Order-->>Win: kSuccess
        else 烧焦/无匹配配方/错单
            Order-->>Order: 断连 current_combo_ = 0
            Order-->>Win: kBurntOrInvalid / kWrongOrder
            Win->>Bus: Emit(kFeedbackWarning, reason)
        end
        Win->>World: 回收空盘至 PlateDispenser
    else 空手或非餐盘
        Win->>Bus: Emit(kFeedbackWarning, "Please serve dishes on a plate")
    end
    Bus-->>View: 回调更新分数、Combo 显示与飘字提示
```

### 3.4 扩展性分析（答辩设计考量）
- **新增一道菜**：只需在 `Types.h` 增加枚举值并在 `RecipeBook` 构造函数中调用 `RegisterRecipe(...)` 注册一条数据记录，**无需改动任何工位、订单匹配或出餐逻辑**。
- **新增一种工位**（如本项目实际落地的 **油炸锅 `Fryer`** 与 **打包工位 `PackingStation`**）：新增 `Station` 派生类并重写 `Interact()` / `Action()` / `Update()`，在 `GameWorld::BuildStations()` 注册映射即可（符合开闭原则 OCP）。
- **新增一张地图**：在 `LevelConfig.cpp` 的 `LoadLevel()` 中增加新关卡配置，`Validate()` 自动校验 5 种取料箱、9 类工位和出生点合法性。

---

## 4. C++ 特性使用说明（共 6 项，满足 ≥ 3 项要求）

| C++ 特性 | 代码使用位置 | 解决的设计问题与设计动机 |
| :--- | :--- | :--- |
| **1. 继承与多态（虚函数 / 纯虚接口）** | `src/core/Item.h/.cpp`、`src/core/Station.h/.cpp`、`GameWorld::Tick()` | 用 `Item` 和 `Station` 抽象基类统一 2 类物品与 9 类工位，`GameWorld` 只需遍历 `std::vector<std::unique_ptr<Station>>` 多态调用 `Interact()` / `Action()` / `Update()`，彻底消除庞大的类型分支。 |
| **2. 智能指针与移动语义（`std::unique_ptr` + `std::move`）** | `Station::item_`、`GameWorld::held_`、`Counter::Interact()` | 用 `unique_ptr` 在编译期强制表达“物品同一时间只能被角色或某个工位唯一持有”的业务约束，物品传递通过 `std::move` 转移所有权，杜绝复制 Bug 与内存泄漏。 |
| **3. STL 容器与算法** | `Plate::HasBurnt()`（`std::any_of`）、`RecipeBook::MatchesSpecs()`（`std::sort`）、`OrderManager::Update()`（`std::remove_if`） | 简洁高效地实现餐盘烧焦检测、忽略装盘顺序的菜谱多重集合比对、以及批量清理超时订单，降低手写循环出错风险。 |
| **4. 强类型枚举与运算符重载** | `src/core/Types.h`（`enum class`、`GridPos` / `Vec2f` / `IngredientSpec` 的 `operator==`/`+`/`-`/`*`） | 防止枚举隐式转整型带来的误用；为坐标向量与食材规格重载运算符，使碰撞计算和菜谱比对表达直观。 |
| **5. `std::optional` 与 `std::function`（C++17 / 观察者与依赖注入）** | `Station::GetProgress()`、`RecipeBook::Match()`、`GameEventBus`、`ServingWindow::ServeHandler` | 用 `std::optional` 语义化表达“无进度/无匹配菜谱”，替代魔法值 `-1`；用 `std::function` 实现事件总线与出餐回调注入，使核心逻辑层零依赖 Cocos2d-x。 |
| **6. 异常处理（`std::invalid_argument`）** | `src/core/LevelConfig.cpp`（`LoadLevel()`）及 `tests/CoreLogicTests.cpp` | 当传入非法关卡枚举值时抛出标准异常而非返回未初始化结构，结合 `Validate()` 在早期暴露错误配置。 |

---

## 5. 加分项与验证方法

1. **同屏双人协作（选题二可选功能）**：
   - 在选关页点击模式横幅或按 `M / Tab` 切换 **1P 单人 / 2P 同屏双人协作**（重玩与下一关自动保持模式）。
   - P1（`WASD + Space/F + E`，黄色高亮）与 P2（`方向键 + Enter/J + K/RightShift`，青色高亮 + 暖橙厨师）各自拥有独立位置、朝向、手持物槽与工位高亮框，可真正配合完成同一道菜（如 P1 切配、P2 装盘出餐）。
   - **架构扩展性印证**：由于 `Station::Interact(std::unique_ptr<Item>&, GameEventBus&)` 预先解耦了 `Player`，扩展为双人协作时 `Item` / `Station` / `Recipe` / `Order` 全部零改动。
2. **新的加工方式：油炸锅工位与薯条菜品（选题二可选功能）**：
   - 在 `Station` 多态体系上直接扩展第 8 类工位 `Fryer`（油炸锅）与第 5 种食材 `Potato`（土豆）、第 4 道菜 `French Fries`（炸薯条）：切好的土豆放入油炸锅自动炸制 `3s`、熟后宽限期 `4s`（比灶台节奏更紧凑），超时烧焦并广播 `kItemBurnt` 事件。
   - **开闭原则实证**：新增油炸锅与薯条无需修改 `OrderManager` 或既有 7 类工位，直接融入现有订单、连击、暂停冻结与双人协作体系。
3. **外带订单与打包工位（选题二自拟扩展加分项）**：
   - 订单系统按概率随机生成**外带订单（HUD 青色 `[TO-GO]` 边框卡片 + `-> PACK +30` 提示）**，两张原创地图均配置了可选的 **打包工位 `PackingStation`（`PACK`）**。
   - 玩家做好成品菜盘后，送到打包台长按 `E`/`K`（约 1.5s，不烧焦，完成后弹出 `PACKED!`）将其封装为外带餐盒（`item_takeout_box.png` + 菜品缩略图），交付出餐口可获得额外 **`+30` 外带奖励**；若堂食/外带包装不匹配，系统拒绝计分并给出明确引导提示。
4. **连续出餐奖励（Combo，选题二可选功能）**：连续正确交付触发 `COMBO x2+` 额外加分，HUD 实时展示连击数、结算页展示最高连击与连击总加分；错单/烧焦/超时断连。
5. **独立单元测试（代码质量加分）**：`tests/CoreLogicTests.cpp` 包含 **17 组自动化测试**，覆盖坐标运算符、事件总线、食材状态机、餐盘上限与多态拷贝、9 类工位交互、灶台与油炸锅加热/炸制进度及超时烧焦、外带订单与打包工位全流程边界校验、4 道菜谱乱序匹配与统一 65s 限时、随机出单调度与多订单最短时间优先结算、Combo 增减与断连、双地图配置与异常抛出、暂停同步冻结/重开/结束结算、工位相邻探测兜底，以及**双人同屏协作合力出餐全流程**。
   - **核查命令**：
     ```bash
     cmake -S . -B build-tests -DBUILD_GAME=OFF -DBUILD_TESTS=ON
     cmake --build build-tests -j
     ctest --test-dir build-tests --output-on-failure
     ```
6. **跨平台构建与体验优化**：同一套 `CMakeLists.txt` 支持 macOS（Apple Silicon + Rosetta `x86_64`，含 `proj.mac/MacImeFix.mm` 自动切回英文输入法避免中文候选框干扰）与 Windows（Visual Studio CMake）双平台编译运行，支持窗口自由缩放与最大化。
7. **规范 Git 协作实践**：全程通过功能分支与 PR（PR #1 ~ #15）合并至 `main`，三位成员均有清晰、持续的个人提交记录。

---

## 6. 第三方资源、原创性与 AI 辅助说明

### 6.1 第三方库与美术素材声明
- 第三方引擎 **Cocos2d-x 4.0（MIT License）** 及官方预编译依赖单独存放于 `third_party/cocos2d/`，与团队编写的 `src/` 目录严格分离。
- 项目使用的全部 34 张 PNG 素材（2 张厨房地板贴图、29 张像素精灵图、3 张 UI 场景背景图）及跨平台系统字体均已逐条登记来源、用途与许可于 [Resources/CREDITS.md](../Resources/CREDITS.md)。

### 6.2 AI 辅助开发与代码对应说明

本项目在架构设计、部分核心类实现、双人协作扩展、界面表现优化、构建排错和文档框架整理过程中使用了 AI 编程助手辅助。下表按“对话记录编号—模块—涉及文件—AI 辅助范围”建立对应关系，便于期末核查：

| 对话记录编号 | 模块 | 涉及文件 | AI 辅助范围 |
| :--- | :--- | :--- | :--- |
| `AI-01` | 工程骨架与构建配置 | `CMakeLists.txt`、`proj.mac/MacImeFix.mm`、`.clang-format` | 工程配置、跨平台构建及输入法兼容排错 |
| `AI-02` | 工位多态体系 | `src/core/Station.h`、`src/core/Station.cpp` | 工位基类及加工、烧焦、装盘等交互逻辑辅助实现 |
| `AI-03` | 菜谱与订单系统 | `src/core/Recipe.h`、`src/core/Recipe.cpp`、`src/core/Order.h`、`src/core/Order.cpp` | 菜谱匹配、订单调度、计分与连击逻辑辅助实现 |
| `AI-04` | 世界协调器 | `src/core/GameWorld.h`、`src/core/GameWorld.cpp` | 双人协作槽位扩展及配套状态接口调整 |
| `AI-05` | 核心逻辑单元测试 | `tests/CoreLogicTests.cpp` | 规则边界、工位流程、订单与暂停重开等测试用例辅助编写 |
| `AI-06` | 界面场景表现 | `src/view/MenuScene.cpp`、`src/view/LevelSelectScene.cpp`、`src/view/ResultScene.cpp`、`src/view/GameScene.cpp` | 场景排版、双人渲染、盘内食材显示与交互反馈优化 |
| `AI-07` | 项目文档框架 | `docs/team_plan.md`、`docs/project_report.md` | 团队分工、项目总结与文档框架整理 |

> 说明：
> 1. 上表登记的是 **AI 辅助的代码与项目文档**。AI 生成或辅助生成的图片素材不属于代码，其逐文件来源已在 [Resources/CREDITS.md](../Resources/CREDITS.md) 单独登记。
> 2. 上表编号与精简合并后的 [docs/ai_conversations.md](ai_conversations.md) 一一对应；该文档与源码、可执行程序一并提交。若同一段对话涉及多个模块，可在相关行引用同一编号。
> 3. 团队成员已完整审阅、理解并测试上述 AI 辅助内容，可结合源码在答辩中独立解释其设计思路、模块交互与边界处理。
### 6.2 AI 辅助开发说明
本项目在架构设计、部分核心类实现、双人协作/界面美化与构建排错过程中使用了 AI 编程助手辅助，具体涉及模块如下：
- 工程骨架与构建配置：`CMakeLists.txt`、`proj.mac/MacImeFix.mm`、`.clang-format`
- 核心逻辑辅助：`src/core/Types.h`、`src/core/Item.h/.cpp`、`src/core/Station.h/.cpp`、`src/core/Recipe.h/.cpp`、`src/core/Order.h/.cpp`、`src/core/GameWorld.cpp`（双人协作槽位扩展）、`tests/CoreLogicTests.cpp`
- 界面表现与美术辅助：`src/view/MenuScene.cpp`、`src/view/LevelSelectScene.cpp`、`src/view/ResultScene.cpp`、`src/view/GameScene.cpp`（双人渲染与盘内食材显示优化）、以及 3 张 UI 背景图与像素精灵生成
- 文档框架整理：`docs/design_plan.md`、`docs/team_plan.md`、`docs/project_report.md`、`docs/user_guide.md`
