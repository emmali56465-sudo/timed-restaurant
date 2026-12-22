# 贡献记录与提交说明

> 用途：对应课程要求「必须使用 Git 进行版本控制……请保留每位成员的提交记录，该记录将作为核查个人贡献的依据」。
> 统计时间：2026-12-22 ｜ 统计范围：`main` 分支全部历史（截至提交 `81d0b37`，含已合并分支与 PR #1 ~ #16，不含本次文档更新提交），共 **77 个提交**（不含合并提交为 **55 个**）。

## 1. 账号与提交对应关系

| 成员姓名 | GitHub 账号 | 角色分工 | 提交作者邮箱 | 含合并提交数 | 不含合并提交数 | 提交时间范围 |
| :--- | :--- | :--- | :--- | :---: | :---: | :--- |
| 沈奕辰 | [emmali56465-sudo](https://github.com/emmali56465-sudo) | 成员 A（核心规则 / 单元测试 / 2P & 外带扩展 / 文档） | `emmali56465-sudo@users.noreply.github.com`<br>`emmali56465@gmail.com` | 30 | 23 | 2026-12-01 ~ 12-21 |
| 徐若涵 | [Sissi-Cora](https://github.com/Sissi-Cora) | 成员 B（地图碰撞 / 世界引擎 / 主场景 / 油炸锅与薯条） | `312100297+Sissi-Cora@users.noreply.github.com`（2026-12-07 起）<br>`dd_7010@163.com`（网页端合并 PR 时使用）<br>`sissi-cora@example.invalid`（2026-12-02 ~ 12-04 历史提交，见 §2） | 23 | 20 | 2026-12-02 ~ 12-16 |
| 牛妤澄 | [sina-hihihi](https://github.com/sina-hihihi) | 成员 C（全流程 UI / HUD / 素材许可 / Windows 适配） | `2076623690@qq.com` | 24 | 12 | 2026-12-02 ~ 12-18 |

上表统计截至提交 `81d0b37`（含合并共 77 个：沈奕辰 30、牛妤澄 24、徐若涵 23；不含合并共 55 个：沈奕辰 23、徐若涵 20、牛妤澄 12）。

> 提交时间为各提交中记录的作者时间（emmali56465-sudo 的提交记录在东八区以外的时区，日期以其本地时间为准）。

## 2. 早期提交作者说明

2026-12-02 至 12-04 期间，本仓库有 6 个提交的作者邮箱为占位地址 `sissi-cora@example.invalid`——原因是当时本机 Git 未配置 `user.name` / `user.email`。这些提交在 GitHub 上显示为**未关联账号的匿名作者**，但**实际作者为 GitHub 账号 [Sissi-Cora](https://github.com/Sissi-Cora)**。

自 2026-12-07 起，本机已统一配置为：

```
user.name  = Sissi-Cora
user.email = 312100297+Sissi-Cora@users.noreply.github.com
```

（`312100297` 为该账号的 GitHub 数字 ID，`users.noreply.github.com` 是 GitHub 官方的隐私邮箱域名，提交会自动关联到账号。）

此后所有提交均会正确归属。上述 6 个历史提交**未做改写**——改写历史会破坏已合并分支与队友的本地记录，故保留原样并在此说明，便于助教核查。

另外，网页端点击「Merge pull request」产生的合并提交使用 `dd_7010@163.com`——该邮箱是同一账号 [Sissi-Cora](https://github.com/Sissi-Cora) 已验证的邮箱，GitHub 会正确归属，无需额外处理。

涉及的 6 个提交：

| 提交 | 提交信息 |
| :--- | :--- |
| `66a25fa` | feat(kitchen): 绘制厨房地砖并添加菜单入口 |
| `ac433c0` | move |
| `80677ad` | feat(map): 添加测试厨房布局与工位高亮 |
| `c200fc1` | Gameworld |
| `5e51721` | refactor(view): 按设计文档统一主游戏场景名称 |
| `60c406e` | feat(game): 合入主分支并接通第一阶段菜单、工位与计分（合并提交） |

## 3. 统计与复核方法

```bash
git shortlog -sn --all                # 按作者统计（含合并提交）
git shortlog -sn --no-merges --all    # 不含合并提交
git log --all --format='%h %an <%ae> %ad' --date=short
```

GitHub 端可查看仓库 `Insights → Contributors`，或直接查看提交列表中各提交的作者头像与账号链接。

## 4. 说明

- 成员姓名已与 `docs/project_report.md` 同步（沈奕辰 / 徐若涵 / 牛妤澄）；学号信息以课程共享分组登记表为准。
