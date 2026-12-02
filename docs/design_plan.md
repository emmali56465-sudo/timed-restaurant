# 选题二《限时餐厅》设计方案与架构规划

> 对应课程要求：`2026 年《程序设计范式》期末项目` — 选题二（参考《胡闹厨房》）  
> 技术栈：C++17 + Cocos2d-x 4.0（CMake）+ Git

---

## 1. 核心玩法与功能规格（100% 覆盖基础要求）

### 1.1 角色与交互机制
- **俯视角网格厨房**：地图由固定尺寸的网格（如 `12 × 8`）组成，分为可通行地板、墙体与各类工位。
- **移动与碰撞**：支持 WASD / 方向键自由移动，采用 AABB 碰撞箱与墙体、工位进行碰撞检测与滑动贴边处理。
- **单物品持有约束**：玩家角色同一时间**最多持有 1 件物品**（食材或餐盘），底层用 `std::unique_ptr<Item>` 表达唯一所有权。
- **面朝工位高亮与操作反馈**：
  - 实时高亮玩家正前方可交互的工位。
  - 工位清晰展示当前占用状态（放置的物品、加工进度条、烧焦警告闪烁）。
  - 无法执行操作时（如空手切菜、往已满灶台放生菜、未装盘直接交餐），触发明确的**视觉抖动 + 顶部/头顶文字提示**（如“无法加热该食材”、“请先装盘”）。

### 1.2 食材与状态机
设计 **4 种基础食材**（满足“至少 3 种”要求），每种食材具备明确的状态流转：

| 食材 | Raw（生） | Chopped（切好） | Cooked（熟） | Burnt（烧焦） | 说明 |
| :--- | :---: | :---: | :---: | :---: | :--- |
| **生菜 (Lettuce)** | ✓ | ✓ | ✗ | ✗ | 仅需切配 |
| **番茄 (Tomato)** | ✓ | ✓ | ✗ | ✗ | 仅需切配 |
| **牛肉 (Beef)** | ✓ | ✓ | ✓ | ✓ | 需先切配成肉饼，再煎熟；超时烧焦 |
| **面包 (Bun)** | ✓ | ✗ | ✗ | ✗ | 可直接装盘作为汉堡胚 |

```mermaid
stateDiagram-v2
    [*] --> Raw
    Raw --> Chopped: 切菜板切配完成
    Chopped --> Cooking: 放入灶台
    Cooking --> Cooked: 加热进度 100%
    Cooked --> Burnt: 熟后宽限期超时未取出
    Burnt --> [*]: 丢入垃圾桶清理
```

### 1.3 工位类型与交互行为
共设计 **7 类工位**（覆盖切配、加热、装盘、取料、出餐及清理）：

1. **取料箱 (`IngredientCrate`)**：空手交互可无限取出对应种类的 `Raw` 食材；若台面有空位也可临时放置物品。
2. **切菜板 (`ChoppingBoard`)**：放置可切配的 `Raw` 食材后，按交互/切配键推进进度条，满 100% 后变为 `Chopped`（不会烧焦）。
3. **灶台 (`Stove`)**：放入可加热食材（如 `Chopped Beef`）后自动开始计时加热，显示**绿色进度条**；完成后变为 `Cooked` 并进入**红色警告倒计时**，若未及时取出则变为 `Burnt`（烧焦）。烧焦物必须取出丢入垃圾桶后灶台才可复用。
4. **普通台面 / 装盘台 (`Counter`)**：可放置食材或餐盘；当台面或手中一方为餐盘、另一方为合法加工态食材时，交互即可**装盘合并**。
5. **餐盘架 (`PlateDispenser`)**：提供干净的空餐盘（交付出餐后盘子会自动延迟回收到餐盘架，避免无盘可用）。
6. **出餐口 (`ServingWindow`)**：仅接受装有食物的餐盘，立即触发菜谱判定与订单结算；非餐盘或空盘给出拒绝反馈。
7. **垃圾桶 (`TrashBin`)**：手持食材直接销毁；手持餐盘则**倒掉盘中内容（含烧焦物）并保留干净餐盘**。

### 1.4 菜谱与装盘判定
设计 **3 道递进菜品**（满足“至少 3 道菜”、“至少 1 道合并两种食材”、“至少 1 道依次经过两类工位”）：

| 菜品名称 | 所需食材与状态 | 加工链路 | 基础分 |
| :--- | :--- | :--- | :---: |
| **田园沙拉 (Garden Salad)** | `Lettuce(Chopped)` + `Tomato(Chopped)` | 合并 2 种食材（均需切配后装盘） | 100 |
| **香煎牛排 (Pan-Seared Steak)** | `Beef(Cooked)` | 依次经过 **切配 → 加热** 两类工位后装盘 | 150 |
| **经典汉堡 (Classic Burger)** | `Bun(Raw)` + `Beef(Cooked)` + `Lettuce(Chopped)` | 多食材合并 + 切配与加热多工位协作 | 220 |

- **判定规则**：`RecipeBook` 忽略食材放入餐盘的先后顺序，比对餐盘内 `(IngredientType, IngredientState)` 多重集合是否与某菜谱完全一致；若盘中含有 `Burnt` 食材或无法匹配任何菜谱，则判定为**无效/烧焦菜品**。
- **界面展示**：屏幕顶部订单栏以图文卡片形式展示每张订单的**菜名、所需食材图标、加工方式图标（切/煎）以及独立剩余时间条**。

### 1.5 订单与计分规则
- **多订单并行**：同一局最多同时存在 4 张订单，按关卡设定间隔生成，每张订单拥有独立倒计时。
- **匹配顺序约定**：当同一菜品存在多张订单时，严格按**剩余时间最短（最紧急优先）**匹配并**仅结算这一张订单**。
- **计分与异常反馈**：
  - **正确交付**：获得菜品基础分 + 剩余时间小费加成，订单卡片播放完成动效并消除。
  - **错单 / 烧焦 / 不可识别菜品**：不得分（0 分），屏幕弹出明确红色提示（如“错单！”、“菜品已烧焦！”），餐盘内容清空并回收。
  - **订单超时**：该订单自动移除且不得分，提示“订单超时！”。
- **关卡结算**：关卡总倒计时归零后进入结算界面，展示总得分、完成订单数、超时/错单数以及是否达到目标分数（达标/未达标）。

### 1.6 两张原创厨房地图与完整流程
- **关卡 1：街角小馆（Corner Bistro）**
  - **布局特点**：紧凑 U 型环绕布局，取料、切配、灶台、出餐口顺时针排布，动线清晰。
  - **订单组合**：田园沙拉 + 香煎牛排，目标分数 400 分，时长 120 秒。
- **关卡 2：双岛快餐店（Twin-Island Diner）**
  - **布局特点**：中央设置双岛台面分隔左右两区（左侧生鲜与切配，右侧灶台与出餐），需要利用中央台面中转食材，避免绕远路。
  - **订单组合**：田园沙拉 + 香煎牛排 + 经典汉堡，目标分数 650 分，时长 150 秒。
- **游戏流程**：主菜单 → 关卡选择 → 游戏主界面（含暂停菜单：继续 / 重新开始 / 返回选关） → 结算界面（重玩 / 下一关 / 返回菜单）。
- **暂停与重开保证**：所有计时器统一由 `GameWorld::Update(float dt)` 推进；暂停态直接冻结 `Update` 调用，保证**关卡、订单、切配与加热/烧焦计时同步暂停**；重开时由 `LevelConfig` 完整重建 `GameWorld`，彻底恢复初始状态。

---

## 2. 面向对象架构设计（Logic / View 分离）

为满足课程对**职责划分、封装、组合、继承与多态**的考察，同时方便后续编写**单元测试**，项目严格划分为两层：
- **核心逻辑层 (`src/core/`)**：纯 C++17，**零 Cocos2d-x 依赖**，管理游戏规则、状态机、碰撞、订单、计时与事件通知。
- **视图表现层 (`src/view/`)**：基于 Cocos2d-x，负责场景切换、节点渲染、动画/进度条绘制和键盘输入采集。

### 2.1 核心类图

```mermaid
classDiagram
    class GameWorld {
        -GameState state_
        -float remaining_time_
        -int score_
        -KitchenMap map_
        -Player player_
        -OrderManager order_manager_
        -RecipeBook recipe_book_
        +Update(float dt)
        +HandleMove(Vec2 dir, float dt)
        +HandleInteract()
        +HandleAction(bool is_holding, float dt)
        +Pause()
        +Resume()
        +Reset()
    }

    class Player {
        -Vec2 position_
        -Vec2 facing_
        -unique_ptr~Item~ held_item_
        +HasItem() bool
        +TakeItem() unique_ptr~Item~
        +GiveItem(unique_ptr~Item~) bool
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
        +CanCook() bool
        +AdvanceState()
    }

    class Plate {
        -vector~Ingredient~ ingredients_
        +CanAdd(const Ingredient&) bool
        +AddIngredient(Ingredient) bool
        +Clear()
        +HasBurnt() bool
    }

    class Station {
        <<abstract>>
        #GridPos pos_
        #unique_ptr~Item~ item_
        +Interact(Player&, GameEventBus&)*
        +Update(float dt, GameEventBus&)
        +GetProgress() optional~float~
        +IsOccupied() bool
    }

    class IngredientCrate
    class ChoppingBoard
    class Stove
    class Counter
    class PlateDispenser
    class ServingWindow
    class TrashBin

    class RecipeBook {
        -vector~Recipe~ recipes_
        +Match(const Plate&) optional~RecipeId~
    }

    class OrderManager {
        -vector~Order~ active_orders_
        +Update(float dt, GameEventBus&)
        +TryServe(RecipeId, GameEventBus&) ServeResult
    }

    GameWorld *-- KitchenMap
    GameWorld *-- Player
    GameWorld *-- OrderManager
    GameWorld *-- RecipeBook
    KitchenMap o-- Station
    Player o-- Item
    Station o-- Item
    Item <|-- Ingredient
    Item <|-- Plate
    Plate *-- Ingredient
    Station <|-- IngredientCrate
    Station <|-- ChoppingBoard
    Station <|-- Stove
    Station <|-- Counter
    Station <|-- PlateDispenser
    Station <|-- ServingWindow
    Station <|-- TrashBin
```

### 2.2 关键交互时序（交付出餐流程）

```mermaid
sequenceDiagram
    participant View as GameScene (Cocos2d-x)
    participant World as GameWorld
    participant Station as ServingWindow
    participant Recipe as RecipeBook
    participant Order as OrderManager
    participant Bus as GameEventBus

    View->>World: HandleInteract()
    World->>Station: Interact(player, event_bus)
    alt 玩家手持餐盘且非空
        Station->>Recipe: Match(plate)
        alt 匹配成功且未烧焦
            Station->>Order: TryServe(recipe_id)
            alt 存在对应订单（选剩余时间最短）
                Order-->>Station: Success(score_delta)
                Station->>Bus: Emit(OrderCompleted, score_delta)
            else 无匹配订单（错单）
                Order-->>Station: WrongOrder
                Station->>Bus: Emit(Feedback, "错单！")
            end
        else 烧焦或无效组合
            Station->>Bus: Emit(Feedback, "菜品烧焦/无法识别！")
        end
        Station->>World: 清空并回收餐盘
    else 未持盘或空盘
        Station->>Bus: Emit(Feedback, "请提交装好菜品的餐盘")
    end
    Bus-->>View: 回调更新分数、订单栏与飘字提示
```

### 2.3 扩展性说明（答辩高频问题预案）
- **新增一道菜**：只需在 `RecipeBook` 注册表（或配置文件）中新增一条 `Recipe` 数据记录，**无需修改任何工位或订单匹配代码**。
- **新增一种工位**（如外带打包台 / 油炸锅）：新增一个继承自 `Station` 的子类，重写 `Interact()` 与 `Update()`，并在 `LevelConfig` 地图解析中注册字符映射即可，符合**开闭原则（OCP）**。
- **扩展为双人同屏协作**：`GameWorld` 将 `Player player_` 改为 `std::vector<Player> players_`，视图层绑定两套按键（WASD + 方向键），工位与订单逻辑无需改动。

---

## 3. C++ 特性运用规划（满足 ≥ 3 项硬性要求）

在代码中落地以下 **5 项 C++ 特性**，并在最终项目文档中逐一结合源码位置说明设计动机：

1. **继承与多态（虚函数 / 纯虚基类）**：`Station` 与 `Item` 层次结构，利用多态实现 `KitchenMap` 统一驱动不同工位的 `Interact()` 和 `Update()`，消除庞大的 `switch-case` 分支。
2. **智能指针与移动语义（`std::unique_ptr` + `std::move`）**：物品在玩家、台面、灶台、餐盘之间流转时，通过 `unique_ptr` 强制表达**单一所有权**，从编译期杜绝“一份食材同时出现在两处”或悬空指针/内存泄漏。
3. **STL 容器与算法（`std::vector`、`std::unordered_map`、`std::min_element`、`std::remove_if`）**：用于订单管理（如用 `std::min_element` 查找同菜品中剩余时间最短的订单）、菜谱食材集合匹配与事件订阅。
4. **强类型枚举与运算符重载（`enum class` + `operator==`）**：为 `IngredientSpec`、`GridPos` 重载比较与加减运算符，提升菜谱比对与网格坐标计算的表达力与类型安全性。
5. **现代 C++ 特性与异常处理（`std::optional`、`std::function`、`std::runtime_error`）**：用 `std::optional` 清晰表达“可能无匹配菜谱 / 工位无进度条”；用 `std::function` 实现 `GameEventBus` 观察者回调解耦逻辑与视图；在关卡地图解析校验不合法布局时抛出异常。

---

## 4. 工程目录结构规划

```text
期末项目/
├── CMakeLists.txt              # 顶层构建配置（同时支持游戏主程序与单元测试）
├── README.md                   # 开发环境、依赖版本、构建与操作说明
├── docs/                       # 项目文档、类图、AI 对话记录说明
├── src/
│   ├── core/                   # 【纯 C++17 逻辑层，零 Cocos 依赖】
│   │   ├── Types.h             # 枚举、GridPos、Vec2、事件定义
│   │   ├── Item.h/.cpp         # Item、Ingredient、Plate
│   │   ├── Recipe.h/.cpp       # Recipe、RecipeBook
│   │   ├── Order.h/.cpp        # Order、OrderManager
│   │   ├── Station.h/.cpp      # Station 基类及 7 类派生工位
│   │   ├── Player.h/.cpp       # 角色状态与移动碰撞
│   │   ├── KitchenMap.h/.cpp   # 网格地图与 LevelConfig（含 2 张原创关卡）
│   │   └── GameWorld.h/.cpp    # 顶层状态协调与主循环 Update
│   └── view/                   # 【Cocos2d-x 视图层】
│       ├── AppDelegate.h/.cpp
│       ├── MenuScene.h/.cpp
│       ├── LevelSelectScene.h/.cpp
│       ├── GameScene.h/.cpp    # 渲染地图、角色、进度条、订单 HUD、暂停层
│       └── ResultScene.h/.cpp
├── tests/                      # 【独立单元测试，不依赖图形界面】
│   └── CoreLogicTests.cpp      # 覆盖菜谱判定、订单匹配、烧焦、暂停/重开等
└── Resources/                  # 游戏美术/字体资源（注明来源与许可）
```

---

## 5. 分阶段开发路线图

1. **阶段一：环境搭建与工程初始化**
   - 检查本机 macOS 开发工具（Xcode Command Line Tools、CMake、Git、Python）。
   - 配置 Cocos2d-x 4.0，跑通一个最小可编译运行的窗口，并初始化 Git 仓库。
2. **阶段二：纯 C++ 核心逻辑与单元测试**
   - 实现 `src/core/` 全部类（物品、菜谱、工位、订单、地图、游戏世界）。
   - 编写并运行 `tests/CoreLogicTests.cpp`，确保所有业务规则和边界情况 100% 通过。
3. **阶段三：Cocos2d-x 视图与完整交互**
   - 实现菜单、选关、主游戏场景、暂停遮罩与结算界面。
   - 绘制清晰直观的 2D 俯视角厨房界面、物品状态图标、加热/切配进度条、订单倒计时卡片和操作反馈飘字。
4. **阶段四：联调打磨与文档交付**
   - 测试 2 张地图的完整游玩、暂停/重开、错单/烧焦边界。
   - 完善 `README.md` 与项目设计文档，确保源码与可执行程序打包齐全。
