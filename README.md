# Honggo

红果短剧去广告与原生液态玻璃界面增强插件（iOS dylib），当前正式版本 **1.6.5**。

## 下载插件

**[下载 Honggo 正式版](https://github.com/SOLHK/Honggo/releases/latest)** · [全部版本与测试版](https://github.com/SOLHK/Honggo/releases)

在正式版发布页的 Assets 中下载 `Honggo-1.6.5.dylib`。使用注入签名工具将插件加入红果短剧。升级时移除旧的 Honggo / HongguoGlass，仅注入一份新插件。

- **测试版源码和适配说明：** [test 分支](https://github.com/SOLHK/Honggo/tree/test)
- **正式版源码：** [main 分支](https://github.com/SOLHK/Honggo/tree/main)
- **构建与验证记录：** [GitHub Actions](https://github.com/SOLHK/Honggo/actions/workflows/ios.yml)
- **发布规则：** 自动编译、外观与原有 UIKit 回归、配置校验和插件检查全部成功后，Actions 才发布对应产物；`main` 发布无后缀正式版，`test` 发布 Pre-release。真实红果 App 的使用体验仍需真机验收。

可下载版本以 Releases 为准。源码已经增加某功能，不代表对应安装包已发布；请核对发布页的版本、`source-commit.txt` 和 `SHA256SUMS.txt`。

## 1.6.5 更新

- 修复「观看完整短剧」及合集入口在默认 16pt 和自定义字号下的文字裁切。标题超出可用宽度时按整字裁切，左右留白对称。
- 修复竖屏回看上一集时的底部残影。
- 统一首页与全集页右侧点赞、评论、收藏和分享按钮的尺寸调节与右边距。
- 在「外观」中提供「液态玻璃总开关」。评论区和分享页仍可独立设置。

完整历史见 [版本更新记录](src/ReleaseNotes.h)。

## 新增外观定制

外观定制包含：

- 自定义悬浮底栏：材质、颜色、尺寸、图标/文字/图文、项目显隐、触感反馈，独立圆形按钮，上滑收缩和下滑/点击展开。
- 播放页：右侧、顶部及全集入口玻璃；已适配控件的隐藏、位移和缩放；竖屏画面填满；评论、分享、长按/更多和倍速面板材质。
- 图标与字体：动作图标预设、SF Symbols 和相册图片，真实点赞/收藏状态；已安装字体选择、TTF/OTF/TTC 导入和原生文字字号调整。
- 管理：设置搜索、外观参数备份/恢复及恢复默认。提供去广告开关、诊断导出和兼容状态。

### 安装后如何看到变化

进入 **我的 → 设置 → Honggo → 外观**，开启「启用外观定制」，按需调整「液态玻璃总开关」。底栏、播放页、字体和评论区可在各自分组中调整。

新外观默认关闭，不会擅自覆盖旧的去广告选择。只替换 dylib 而未开启新外观时，界面可能仍与以前相同。字体与竖屏填满需要分别开启；“关闭全部功能”关闭外观总开关但保留用户参数，专门的“恢复全部外观默认值”才重置这些参数。

### 兼容范围与边界

面向主程序为 **Eggplant** 的红果短剧，arm64，最低编译目标 iOS 15.0.1。宿主方法逐项通过类、选择器和签名检查后安装 Hook。系统或启动条件不满足原生玻璃时使用磨砂回退。

未匹配的宿主接口保留原行为。横屏和方形视频不强行放大；作者与剧集信息按已确认容器整体调整；字体不修改视频内字幕、网页或自绘内容。部分自绘面板背景仍需真机确认。外观参数备份不包含字体和图片文件。

具体说明见 [外观实现范围与使用边界](https://github.com/SOLHK/Honggo/blob/test/docs/REPAIR_1.1.15-R5.md) 和 [R6 搜索转场与评论适配修正](https://github.com/SOLHK/Honggo/blob/test/docs/REPAIR_1.1.15-R6.md)。参考功能按 Honggo 自身结构独立实现，没有引入 NaiwaGuo 的源码文件或素材；详见 [功能研究与独立实现说明](https://github.com/SOLHK/Honggo/blob/test/docs/REFERENCE_STUDY_NAIWAGUO.md)。

CI 和模拟器结果不等同于实际红果 App 的真机验收。
