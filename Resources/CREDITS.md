# 第三方库与素材来源及许可登记表

> 按课程项目说明要求：凡使用第三方库或授权素材，均在此注明来源、用途及许可协议，且第三方源码与团队编写源码分目录存放。

## 1. 第三方库

| 名称 | 版本 | 存放目录 | 用途 | 来源 | 许可协议 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Cocos2d-x | 4.0 | `third_party/cocos2d/` | 2D 游戏渲染、场景管理与事件循环 | https://github.com/cocos2d/cocos2d-x | MIT License |
| cocos2d-x-3rd-party-libs-bin | `metal-support-22` | `third_party/cocos2d/external/` | Cocos2d-x 4.0 官方预编译第三方依赖 | https://github.com/cocos2d/cocos2d-x-3rd-party-libs-bin | 参见各子库 LICENSE |

## 2. 字体、图片与音效素材

| 文件路径 (`Resources/...`) | 用途 | 来源 / 作者 | 许可协议 |
| :--- | :--- | :--- | :--- |
| `kitchen_floor.png` | 关卡 1「街角小馆」厨房地板贴图 | 团队自绘（AI 辅助生成） | 团队原创，无第三方版权 |
| `kitchen_floor_twin.png` | 关卡 2「双岛快餐店」厨房地板贴图 | 由 `kitchen_floor.png` 调色生成（Lab 色相旋转，仅换配色，几何与纹理不变） | 团队原创，无第三方版权 |
| `sprites/*.png`（21 张，32×32 / 64×64） | 7 类工位、4 种食材各加工状态、3 道菜品与厨师的像素图标 | 团队自绘（Python 脚本绘制，未使用第三方素材） | 团队原创，无第三方版权 |
