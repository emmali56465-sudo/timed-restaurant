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

## 2. 图片素材

| 文件路径 (`Resources/...`) | 用途 | 来源 / 作者 | 许可协议 |
| :--- | :--- | :--- | :--- |
| `kitchen_floor.png` | 关卡 1「街角小馆」厨房地板贴图 | 团队原创，使用 AI 图像工具辅助生成后由团队筛选、调整与接入 | 团队原创；无第三方版权素材，允许随本项目提交与展示 |
| `kitchen_floor_twin.png` | 关卡 2「双岛快餐店」厨房地板贴图 | 团队基于 `kitchen_floor.png` 做 Lab 色相旋转与配色调整，几何和纹理不变 | 团队原创衍生图；无第三方版权素材 |
| `sprites/*.png`（21 张，32×32 / 64×64） | 7 类工位、4 种食材各加工状态、3 道菜品与厨师的像素图标 | 团队自绘（Python 脚本绘制，未使用第三方素材） | 团队原创，无第三方版权 |

## 3. 字体与音频

| 名称/文件 | 用途 | 来源 | 许可/分发说明 |
| :--- | :--- | :--- | :--- |
| `Helvetica` 系统字体 | 菜单、选关、HUD、暂停与结算界面的主要文字 | macOS 系统字体 | 未随项目分发字体文件；由目标系统提供，按操作系统许可使用 |
| `Arial` 系统字体 | 主场景工位与物品标签 | Microsoft Windows 系统字体 | 未随项目分发字体文件；由目标系统提供，按操作系统许可使用 |
| 音频素材 | 当前版本未使用背景音乐或音效 | 无 | 无第三方音频素材需要登记 |

## 4. 核查说明

- `Resources/` 中共有上表列出的 23 张 PNG 图片（2 张地板、21 张精灵）和本登记文件，无外部图标包、音乐、音效或字体文件。
- 若后续替换为 CC0、CC BY、OFL 等授权素材，应在本文件补充作者、原始链接、许可证版本和必要的署名文字后再提交。
- 第三方引擎源码不进入团队源码目录；课程提交时按 README 的依赖获取步骤安装，并保留其原始许可证文件。
