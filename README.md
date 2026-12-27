# Honggo

红果短剧去广告与原生液态玻璃界面增强插件（iOS dylib），当前 `main` 源码版本 **2.0.2**（适配红果 7.5.1）；已发布的正式版本以 Releases 为准。

📢 [Naloia 官网](https://naloia.com/) · **官方频道：** [Telegram @Naloiafeed](https://t.me/Naloiafeed) · 新版本会优先在频道发布，后续再同步推送至 GitHub。插件更新、功能公告与最新动态请以频道为准。

## 下载插件

**[下载 Honggo 正式版](https://github.com/SOLHK/Honggo/releases/latest)** · [全部版本与测试版](https://github.com/SOLHK/Honggo/releases)

在正式版发布页的 Assets 中下载与发布版本同名的 `Honggo-<版本号>.dylib`（2.0.2 构建通过后对应 `Honggo-2.0.2.dylib`）。这是注入签名工具使用的插件文件，不是独立 iOS App，也不是 Source code ZIP。升级时移除旧的 Honggo / HongguoGlass，仅注入一份新插件。

- **测试版源码和适配说明：** [test 分支](https://github.com/SOLHK/Honggo/tree/test)
- **正式版源码：** [main 分支](https://github.com/SOLHK/Honggo/tree/main)
- **构建与验证记录：** [GitHub Actions](https://github.com/SOLHK/Honggo/actions/workflows/ios.yml)
- **发布规则：** 自动编译、外观与原有 UIKit 回归、配置校验和插件检查全部成功后，Actions 才发布对应产物；`main` 发布无后缀正式版，`test` 发布 Pre-release。真实红果 App 的使用体验仍需真机验收。

可下载版本以 Releases 为准。源码已经增加某功能，不代表对应安装包已发布；请核对发布页的版本、`source-commit.txt` 和 `SHA256SUMS.txt`。

## 2.0.2 更新

- 修复清屏播放自动换集时系统状态栏重新出现的问题。
- 修复 iPad 横屏关闭视频左移后，右滑收起评论时画面跳动的问题；打开或收起评论时保持选集、合集栏宽度，避免热评「展开」闪动或重叠。
- 包含 2.0.1 的「我的 → 作品」筛选液态玻璃遮挡和「去发表」深浅色修复。
- 包含 2.0.0 的红果 7.5.1 适配：按广告类型拦截短剧广告、补充横屏及批量插播过滤，新增年度大赏和截图分享面板开关，修复评论输入、倍速提示及「我的」页面布局。
- 包含 1.9.7–1.9.9 的评论活动横幅、AI 声明留白、「我的」侧栏和页面卡死等修复。

完整版本历史见 [版本更新记录](src/ReleaseNotes.h)。正式安装包由 `main` 全量 CI 验证通过后自动发布；测试版仍保留在 [Releases](https://github.com/SOLHK/Honggo/releases)。

## 1.9.6 更新

- 「作者与频道」加入 Naloia 官网、微信赞赏码与支付宝收款链接。
- 包含 1.9.5 的状态栏显示范围、评论区入口与输入排版改进。完整记录见 [版本更新记录](src/ReleaseNotes.h)。

## 1.6.2 更新

基于 `1.6.1beta9` 发布，保留横屏左滑进入全集与频道切换协调、iPad 横屏视频居中和进出全集过渡修正、画中画与后台场景隔离，以及此前的评论排版、玻璃与广告适配。除版本标识和更新记录外，插件运行逻辑与 `1.6.1beta9` 一致。完整历史见 [版本更新记录](src/ReleaseNotes.h)。

## 新增外观定制

外观定制包含：

- 自定义悬浮底栏：材质、颜色、尺寸、图标/文字/图文、项目显隐、触感反馈，独立圆形按钮，上滑收缩和下滑/点击展开。
- 播放页：右侧、顶部及全集入口玻璃；已适配控件的隐藏、位移和缩放；竖屏画面填满；评论、分享、长按/更多和倍速面板材质。
- 图标与字体：动作图标预设、SF Symbols 和相册图片，真实点赞/收藏状态；已安装字体选择、TTF/OTF/TTC 导入和原生文字字号调整。
- 管理：玻璃/专注预设、设置搜索、外观参数备份/恢复及恢复默认。保留原有去广告开关、诊断导出和兼容状态。

### 安装后如何看到变化

进入 **我的 → 设置 → Honggo → 左上角「外观」→ 应用「玻璃外观」预设**，确认后完全退出红果再打开。也可以在各分组中单独开启和调整。

新外观默认关闭，不会擅自覆盖旧的去广告选择。只替换 dylib 而未开启新外观时，界面可能仍与以前相同。字体与竖屏填满需要分别开启；“关闭全部功能”关闭外观总开关但保留用户参数，专门的“恢复全部外观默认值”才重置这些参数。

### 兼容范围与边界

面向主程序为 **Eggplant** 的红果短剧，arm64，最低编译目标 iOS 15.0.1。宿主方法逐项通过类、选择器和签名检查后安装 Hook。系统或启动条件不满足原生玻璃时使用磨砂回退。

未匹配的宿主接口保留原行为。横屏和方形视频不强行放大；作者与剧集信息按已确认容器整体调整；字体不修改视频内字幕、网页或自绘内容。部分自绘面板背景仍需真机确认。外观参数备份不包含字体和图片文件。

具体说明见 [外观实现范围与使用边界](https://github.com/SOLHK/Honggo/blob/test/docs/REPAIR_1.1.15-R5.md) 和 [R6 搜索转场与评论适配修正](https://github.com/SOLHK/Honggo/blob/test/docs/REPAIR_1.1.15-R6.md)。参考功能按 Honggo 自身结构独立实现，没有引入 NaiwaGuo 的源码文件或素材；详见 [功能研究与独立实现说明](https://github.com/SOLHK/Honggo/blob/test/docs/REFERENCE_STUDY_NAIWAGUO.md)。

CI 和模拟器结果不等同于实际红果 App 的真机验收。

## 许可证

Copyright (c) 2026 SOLHK。项目中由 SOLHK 有权授权的原创内容适用 [SOLHK Personal Use License 1.0](LICENSE)，允许个人非商业使用；未经书面授权不得复制受保护的原创内容并发布复刻版、二次分发或商用。第三方材料及既有有效许可不受影响。本许可证不是开源许可证。
