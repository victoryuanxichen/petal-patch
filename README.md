# 藏花园 Petal Patch

一款原创的 Windows 扫雷类益智游戏：绿叶下面藏着花，拨开所有没有花的格子，别踩到花。
赢了就会满园花开。名称、画面、音效和背景音乐均为原创，全部由代码生成。

![网页版截图](docs/web.png)

## 网页版（Mac / 手机 / 任何电脑）

在线玩：<https://victoryuanxichen.github.io/petal-patch/>

也可以下载 `web/` 文件夹，用浏览器打开 `index.html`，不用安装，也不需要服务器。
玩法、画面和音乐与 Windows 版一致，存档和统计保存在当前浏览器里。
Mac 触控板双指点按或 Control+点按插风车，手机上长按插风车。
键盘还可以用 N（新游戏）、R（重玩本局）、M（音乐）。

## Windows 版下载和运行

在本仓库的 **Releases** 页面下载 `PetalPatch.exe`，双击即可运行。
支持 64 位 Windows 10 / 11，不用安装，也不需要其他运行库。

程序没有代码签名证书，第一次运行时 Windows 可能提示"已保护你的电脑"，
点"更多信息" → "仍要运行"即可。

## 操作

| 操作 | 效果 |
| --- | --- |
| 左键 | 拨开格子（第一次一定翻开一片空白） |
| 右键 | 插上或拔掉风车，标出花的位置 |
| 双击数字、中键、左右键同时按 | 风车数量与数字相符时，翻开其余相邻格子 |
| 方向键 / 空格 / F | 移动 / 翻开 / 插风车 |
| F1 / F2 / F4 / Ctrl+R | 玩法说明 / 新游戏 / 统计 / 重玩本局 |

## 功能

- 获胜后满园花开，屏幕中央出现 "You Won!" 祝贺
- 三档难度：花坛 9×9（10 朵）、花园 16×16（40 朵）、花海 30×16（99 朵）
- 自定义难度：宽 8–40、高 8–24，花朵数量自选
- 每档难度的胜率、连胜连败和前五名最快用时
- 没玩完就关闭会自动存档，下次打开接着玩
- 木琴风格的音效和轻松的背景音乐，可分别开关；最小化时音乐自动暂停
- 问号标记、动画、夜间外观、中文 / English
- 窗口可自由缩放，支持高分屏

设置、统计和存档保存在 `%APPDATA%\PetalPatch\petal-patch.ini`，删除该文件夹即可清除。

## 从源码构建

C++17、Win32、GDI+，没有第三方依赖。在 Linux 上交叉编译：

```sh
sudo apt install cmake g++-mingw-w64-x86-64
cmake -B build -DCMAKE_TOOLCHAIN_FILE=tools/mingw-w64.cmake
cmake --build build          # 得到 build/PetalPatch.exe
```

规则测试：

```sh
cmake -B build-test && cmake --build build-test && ctest --test-dir build-test
node tests/web_test.js
```

| 文件 | 内容 |
| --- | --- |
| `src/board.*` | 游戏规则，与平台无关 |
| `src/main.cpp` | 窗口、输入、绘制、菜单和对话框 |
| `src/art.*` | 代码绘制的画面 |
| `src/synth.*` / `src/sound.*` | 代码合成的音效与音乐 / 播放和混音 |
| `web/` | 网页版：规则、音频、画面、界面各一个脚本，没有依赖和构建步骤 |
| `src/store.*` / `src/text.h` | 设置、统计与存档 / 中英文文本 |
