# SteerDesk 界面本地化

SteerDesk 桌面端和 Android、iOS、HarmonyOS 移动端仅保留简体中文（`zh-Hans`）一套界面语言资源。

## 语言选择

- 桌面端设置中仅提供“简体中文”和“跟随系统”两个选项；选择“跟随系统”时也使用简体中文。
- 移动端直接使用简体中文资源。
- Windows 安装程序、卸载程序及服务修复工具使用简体中文（NSIS `SimpChinese`）。
- 只翻译应用界面。远端设备名称、文件名、用户输入、服务器公告和协议内容不作翻译。第三方许可证保留原文。

## 维护资源

`catalog.json` 是唯一编辑入口，生成结果提交到各平台目录，应用运行时不依赖翻译服务。

```sh
python3 localization/generate.py
python3 localization/generate.py --check
```

生成器使用 Python 标准库，输出桌面 C++ 文案表、Windows 安装和服务修复文案、Android `values/strings.xml` 及语言声明、iOS `zh-Hans.lproj` 资源，以及 HarmonyOS 文案表。`--check` 检查格式占位符和生成文件是否同步，并报告多余的语言资源目录。

Windows 安装和卸载文案在 `installer` 中登记，独立服务修复脚本的文案在 `repair` 中登记，两者都引用 `strings`。生成的 `installer_languages.nsh` 和 `repair_languages.cmd.in` 随源码提交，打包时无需运行 Python。

新增文案时，在 `strings` 中提供简体中文译文，并加入 `platforms` 中对应的平台列表。桌面命名键同时加入 `desktop`；Slint 使用的键追加到 `slint` 列表末尾，已有索引不能重排。桌面配置值 10 保留给“跟随系统”的系统语言标记。

占位符须完整保留：Android/HarmonyOS 使用 `{0}` 等位置占位符；iOS 使用 `%1$@` 等位置格式；已有桌面文案使用其原有格式。不能更改占位符的数量或类型。
