# 英雄联盟皮肤信息查询

一款适用于 Windows 10 / 11 x64 的《英雄联盟》国服皮肤查询工具。想了解某款皮肤的发行日期、获取方式和历史售价，或整理自己已经拥有的皮肤，都可以用它。目前的图鉴收录 173 位英雄、1,973 条皮肤档案。

## 下载

下载 EXE 后双击运行，无需安装。查询图鉴和浏览已导入的收藏均可离线使用。

[下载 Windows 版 v1.1](https://github.com/DerrickLi0629/LOL-Skin-Information-Searching/releases/download/v1.1/LOL-Skin-Information-Searching_v1.1.exe) · [查看发布说明](https://github.com/DerrickLi0629/LOL-Skin-Information-Searching/releases/tag/v1.1)

## 皮肤图鉴

按英雄展开皮肤列表，或输入皮肤名、英雄名、称号、英文名和皮肤 ID。也可以用空格组合关键词，例如 `李青 神龙`。

选中皮肤即可查看国服售价、官服稀有度、发行日期、获取方式和原画。详情文字可直接选中复制，也可以用「复制表格」取得完整档案。

## 我的皮肤

登录英雄联盟国服客户端并进入大厅，在「我的皮肤」中点击「从客户端导入」。导入后可离线查看各账号的收藏、按英雄浏览已拥有皮肤，并查看收集率和品质分布。收藏里搜不到时，可以带着原关键词去图鉴继续查找。

## 操作与外观

- `Ctrl + F` 定位搜索框，`Ctrl + 1` 和 `Ctrl + 2` 切换图鉴与收藏。
- `Ctrl + Shift + C` 复制完整详情，`F1` 打开快捷键说明。
- 左侧栏可切换深浅色或跟随 Windows。宽窗口可拖动列表和详情之间的分隔线，窄窗口可在两个页面间切换。

## 数据说明

- T0–T5 是项目参考分级，国服客户端的稀有度另有字段。图鉴保留至臻皮肤，导入收藏时过滤经典模式专属条目。
- 神话商城兑换价采用有记录的国服常规标价，排除 BLG 夺冠庆典折扣。历史标价附记录日期，当前在售情况和兑换金额以国服客户端为准。

## 源码与构建

最新源码位于仓库的 [source/](./source/) 目录。也可下载发布页上的源码包。

解压源码包后，进入包含 `build.py` 的目录，安装 Python 3 和 Zig 0.14.1，运行 `python build.py`。构建出的 EXE 位于源码目录的上一级。皮肤和兑换价来源分别记录在 `data/skins.json` 和 `data/mythic-cn-prices.json` 中。

[下载 v1.1 源码包](https://github.com/DerrickLi0629/LOL-Skin-Information-Searching/releases/download/v1.1/LOL-Skin-Information-Searching_v1.1_Source.zip)

## 反馈

如果发现皮肤档案有误，可在 Issues 中附上皮肤 ID 或完整名称，以及对应的官方公告或商城记录。[提交反馈](https://github.com/DerrickLi0629/LOL-Skin-Information-Searching/issues)

本项目由玩家独立制作，与 Riot Games 或腾讯无官方隶属关系。相关名称和素材的权利归各自权利人所有。
