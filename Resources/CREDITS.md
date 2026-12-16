# 第三方库与素材来源及许可登记表

> 登记范围：仓库内全部游戏素材、界面实际使用的字体，以及构建/运行依赖的第三方库。第三方源码安装于 `third_party/cocos2d/`，与团队源码 `src/`、`tests/` 分目录存放；该目录被 `.gitignore` 排除，不随课程源码仓库提交。

## 1. 第三方库与运行依赖

| 名称 | 版本 | 存放/获取位置 | 项目中的用途 | 来源 | 许可协议 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Cocos2d-x | 4.0 | `third_party/cocos2d/` | 2D 渲染、场景管理、键盘事件与游戏循环 | https://github.com/cocos2d/cocos2d-x | MIT，原文见引擎目录 `licenses/LICENSE_cocos2d-x.txt` |
| cocos2d-x-3rd-party-libs-bin | `metal-support-22` | `third_party/cocos2d/external/` | Cocos2d-x 4.0 官方预编译第三方依赖包 | https://github.com/cocos2d/cocos2d-x-3rd-party-libs-bin | 按子库分别授权，完整文本见引擎 `licenses/` 与各子库源码头文件 |
| Box2D | 随 Cocos2d-x 4.0 依赖包 | `external/Box2D/` | 引擎构建依赖；本项目未直接调用物理世界 | https://github.com/erincatto/box2d | MIT，`licenses/LICENSE_box2d.txt` |
| Chipmunk2D | 随 Cocos2d-x 4.0 依赖包 | `external/chipmunk/` | 引擎构建依赖；本项目未直接调用物理世界 | https://github.com/slembcke/Chipmunk2D | MIT，`licenses/LICENSE_chipmunk.txt` |
| libcurl | 随 Cocos2d-x 4.0 依赖包 | `external/curl/` | 引擎网络模块依赖；本项目无联网功能 | https://curl.se/libcurl/ | curl License，`licenses/LICENSE_curl.txt` |
| FreeType | 随 Cocos2d-x 4.0 依赖包 | `external/freetype2/` | 系统字体/字形光栅化 | https://freetype.org/ | FreeType License 或 GPLv2，`external/freetype2/docs/FTL.TXT` |
| libjpeg | 随 Cocos2d-x 4.0 依赖包 | `external/jpeg/` | 引擎图片解码依赖；本项目资源为 PNG | https://www.ijg.org/ | IJG License，`licenses/LICENSE_libjpeg.txt` |
| libpng | 随 Cocos2d-x 4.0 依赖包 | `external/png/` | 读取 `Resources/*.png` 地板贴图 | https://www.libpng.org/pub/png/libpng.html | libpng License，`licenses/LICENSE_libpng.txt` |
| zlib | 随 Cocos2d-x 4.0 依赖包 | `external/zlib/` | PNG 解压与引擎基础压缩依赖 | https://zlib.net/ | zlib License，`licenses/LICENSE_zlib.txt` |
| OpenSSL | 随 Cocos2d-x 4.0 依赖包 | `external/openssl/` | 引擎网络/加密模块依赖；本项目无联网功能 | https://www.openssl.org/ | Apache License 2.0，见依赖包 `openssl/LICENSE.txt` |
| libuv | 随 Cocos2d-x 4.0 依赖包 | `external/uv/` | 引擎事件循环依赖 | https://libuv.org/ | MIT，见依赖包 `uv/LICENSE` |
| libwebsockets | 随 Cocos2d-x 4.0 依赖包 | `external/websockets/` | 引擎网络模块依赖；本项目无联网功能 | https://libwebsockets.org/ | LGPL-2.1 及上游例外条款，`licenses/LICENSE_libwebsockets.txt` |
| GLFW 3 | 随 Cocos2d-x 4.0 依赖包 | `external/glfw3/` | 桌面窗口与输入后端 | https://www.glfw.org/ | zlib/libpng License，见依赖包 `glfw3/LICENSE.md` |
| flatbuffers | 随 Cocos2d-x 4.0 依赖包 | `external/flatbuffers/` | 引擎序列化依赖 | https://google.github.io/flatbuffers/ | Apache License 2.0，见依赖包 `flatbuffers/LICENSE.txt` |
| libwebp | 随 Cocos2d-x 4.0 依赖包 | `external/webp/` | 引擎图片解码依赖；本项目未使用 WebP 素材 | https://chromium.googlesource.com/webm/libwebp | BSD-3-Clause，见依赖包 `webp/COPYING` |
| Lua | 随 Cocos2d-x 4.0 依赖包 | `external/lua/` | 引擎可选脚本模块依赖；本项目未使用 Lua 脚本 | https://www.lua.org/ | MIT，`licenses/LICENSE_lua.txt` |
| tinyxml2 | 随 Cocos2d-x 4.0 依赖包 | `external/tinyxml2/` | 引擎 XML 解析依赖 | https://github.com/leethomason/tinyxml2 | zlib License，见依赖包源码头文件 |
| RapidXML | 随 Cocos2d-x 4.0 依赖包 | `external/rapidxml/` | 引擎 XML 解析依赖 | https://rapidxml.sourceforge.net/ | Boost Software License 1.0，见依赖包头文件 |
| Clipper | 随 Cocos2d-x 4.0 依赖包 | `external/clipper/` | 引擎几何裁剪依赖 | http://www.angusj.com/delphi/clipper.php | Boost Software License 1.0，见依赖包源码头文件 |
| Poly2Tri | 随 Cocos2d-x 4.0 依赖包 | `external/poly2tri/` | 引擎三角剖分依赖 | https://github.com/jhasse/poly2tri | BSD-3-Clause，`licenses/LICENSE_Poly2Tri.txt` |
| Bullet Physics | 随 Cocos2d-x 4.0 依赖包 | `external/bullet/` | 引擎 3D 物理模块依赖；本项目未直接调用 | https://github.com/bulletphysics/bullet3 | zlib License；随附 Vectormath 组件为 BSD-3-Clause，见源码头文件 |
| ConvertUTF | 随 Cocos2d-x 4.0 依赖包 | `external/ConvertUTF/` | 引擎 Unicode UTF-8/UTF-16/UTF-32 转换 | Cocos2d-x 4.0 官方依赖包 / Unicode, Inc. | Unicode License，`licenses/LICENSE_unicode.txt` |
| edtaa3func | 随 Cocos2d-x 4.0 依赖包 | `external/edtaa3func/` | 引擎位图字体距离场生成依赖 | Cocos2d-x 4.0 官方依赖包 / Stefan Gustavson | MIT License，见 `edtaa3func.h` 文件头 |
| glsl-optimizer | 随 Cocos2d-x 4.0 依赖包 | `external/glsl-optimizer/` | 引擎 GLSL 着色器优化依赖 | https://github.com/aras-p/glsl-optimizer | MIT License |
| RapidJSON | 随 Cocos2d-x 4.0 依赖包 | `external/json/` | 引擎 JSON 解析依赖 | https://github.com/Tencent/rapidjson | MIT License，见依赖包源码头文件 |
| MD5 | 随 Cocos2d-x 4.0 依赖包 | `external/md5/` | 引擎哈希与资源校验依赖 | Cocos2d-x 4.0 官方依赖包 / Aladdin Enterprises | Aladdin License，`licenses/LICENSE_libmd5-rfc.txt` |
| Recast & Detour | 随 Cocos2d-x 4.0 依赖包 | `external/recast/` | 引擎导航网格生成与寻路依赖；本项目未直接调用 | https://github.com/recastnavigation/recastnavigation | zlib License，见源码头文件 |
| FastLZ | 随 Cocos2d-x 4.0 依赖包 | `external/recast/fastlz/` | Recast 依赖包内的快速压缩组件 | Cocos2d-x 4.0 官方依赖包 / Ariya Hidayat | MIT License，见 `fastlz.h` 文件头 |
| tinydir | 随 Cocos2d-x 4.0 依赖包 | `external/tinydir/` | 引擎跨平台目录遍历依赖 | https://github.com/cxong/tinydir | BSD-2-Clause，`external/tinydir/COPYING` |
| unzip | 1.2.0（随 Cocos2d-x 4.0 依赖包） | `external/unzip/` | 引擎 ZIP 解压依赖 | https://github.com/nmoinvaz/minizip | zlib License，见依赖包源码头文件 |
| xxHash | 随 Cocos2d-x 4.0 依赖包 | `external/xxhash/` | 引擎快速哈希依赖 | https://github.com/Cyan4973/xxHash | BSD-2-Clause，见 `xxhash.h` 文件头 |
| XXTEA | 随 Cocos2d-x 4.0 依赖包 | `external/xxtea/` | 引擎资源加密/解密依赖 | Cocos2d-x 4.0 官方依赖包 / Ma Bingyao 等 | 自定义宽松许可，要求保留原始版权声明，见 `xxtea.h` 文件头 |

## 2. 图片素材

| 文件路径 (`Resources/...`) | 用途 | 来源 / 作者 | 许可协议 |
| :--- | :--- | :--- | :--- |
| `kitchen_floor.png` | 关卡 1「街角小馆」厨房地板贴图 | 团队原创，使用 AI 图像工具辅助生成后由团队筛选、调整与接入 | 团队原创；无第三方版权素材，允许随本项目提交与展示 |
| `kitchen_floor_twin.png` | 关卡 2「双岛快餐店」厨房地板贴图 | 团队基于 `kitchen_floor.png` 做 Lab 色相旋转与配色调整，几何和纹理不变 | 团队原创衍生图；无第三方版权素材 |
| `sprites/chef.png` | 玩家厨师角色图标，32×32 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/dish_burger.png` | 经典汉堡成品餐盘图标，64×64 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/dish_fries.png` | 薯条成品餐盘图标，64×64 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/dish_salad.png` | 田园沙拉成品餐盘图标，64×64 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/dish_steak.png` | 香煎牛排成品餐盘图标，64×64 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/item_beef_burnt.png` | 牛肉烧焦状态图标，64×64 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/item_beef_chopped.png` | 牛肉切好状态图标，64×64 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/item_beef_cooked.png` | 牛肉煎熟状态图标，64×64 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/item_beef_raw.png` | 牛肉生食材图标，64×64 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/item_bun.png` | 面包生食材图标，64×64 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/item_lettuce_chopped.png` | 生菜切好状态图标，64×64 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/item_lettuce_raw.png` | 生菜生食材图标，64×64 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/item_plate.png` | 空餐盘图标，64×64 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/item_takeout_box.png` | 外带打包餐盒图标，64×64 | 团队原创程序绘制像素图（纯标准库脚本生成） | 团队原创；无第三方版权素材，允许随本项目提交与展示 |
| `sprites/item_potato_raw.png` | 土豆生食材图标，64×64 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/item_potato_chopped.png` | 土豆切条状态图标，64×64 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/item_potato_cooked.png` | 薯条炸熟状态图标，64×64 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/item_potato_burnt.png` | 薯条烧焦状态图标，64×64 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/item_tomato_chopped.png` | 番茄切好状态图标，64×64 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/item_tomato_raw.png` | 番茄生食材图标，64×64 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/station_board.png` | 切菜板工位图标，32×32 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/station_counter.png` | 普通台面工位图标，32×32 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/station_crate.png` | 取料箱工位图标，32×32 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/station_fryer.png` | 油炸锅工位图标，32×32 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/station_pack.png` | 外带打包工位图标，32×32 | 团队原创程序绘制像素图（纯标准库脚本生成） | 团队原创；无第三方版权素材，允许随本项目提交与展示 |
| `sprites/station_plate.png` | 餐盘架工位图标，32×32 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/station_serve.png` | 出餐口工位图标，32×32 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/station_stove.png` | 灶台工位图标，32×32 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `sprites/station_trash.png` | 垃圾桶工位图标，32×32 | DeepSeek 生成，团队筛选、像素化整理并接入 | AI 生成素材；使用条件遵循 DeepSeek 服务条款，团队对最终文件负责 |
| `backgrounds/menu_bg.png` | 主菜单（开始界面）背景图，1280×720 | AI 生成（与游戏厨房地砖风格统一），团队裁剪转为 16:9 PNG | AI 生成素材；团队对最终文件负责，仅用于课程项目展示 |
| `backgrounds/level_select_bg.png` | 选关界面背景图，1280×720 | AI 生成（含奶油杏桃格纹与手绘小馆元素），团队裁剪转为 16:9 PNG | AI 生成素材；团队对最终文件负责，仅用于课程项目展示 |
| `backgrounds/result_bg.png` | 结算界面背景图，1280×720 | AI 生成（含沙拉、牛排、汉堡出餐台边景），团队裁剪转为 16:9 PNG | AI 生成素材；团队对最终文件负责，仅用于课程项目展示 |

## 3. 字体与音频

| 名称/文件 | 用途 | 来源 | 许可/分发说明 |
| :--- | :--- | :--- | :--- |
| `Georgia` 系统字体 | 主菜单、选关与结算界面的大标题及关卡名称 | macOS / Windows 系统内置字体 | 未随项目分发字体文件；由目标系统提供，按操作系统许可使用 |
| `Trebuchet MS` 系统字体 | 主菜单、选关与结算界面的副标题、按钮与说明文字 | macOS / Windows 系统内置字体 | 未随项目分发字体文件；由目标系统提供，按操作系统许可使用 |
| `Helvetica` 系统字体 | 局内 HUD 与暂停界面的主要文字 | macOS 系统字体（Windows 自动回退系统无衬线字体） | 未随项目分发字体文件；由目标系统提供，按操作系统许可使用 |
| `Arial` 系统字体 | 主场景工位与物品标签 | macOS / Windows 系统字体 | 未随项目分发字体文件；由目标系统提供，按操作系统许可使用 |
| 音频素材 | 当前版本未使用背景音乐或音效 | 无 | 无第三方音频素材需要登记 |

## 4. 核查说明

- `Resources/` 中共有上表列出的 34 张 PNG 图片（2 张地板、29 张精灵、3 张 UI 场景背景图）和本登记文件，无外部版权风险图库素材。
- 其中 27 张精灵由 DeepSeek 生成，2 张外带打包精灵由团队原创脚本绘制，均未使用第三方现成图库素材。
- 若后续替换为 CC0、CC BY、OFL 等授权素材，应在本文件补充作者、原始链接、许可证版本和必要的署名文字后再提交。
- 第三方引擎源码不进入团队源码目录；课程提交时按 README 的依赖获取步骤安装，并保留其原始许可证文件。
