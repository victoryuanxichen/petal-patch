# 海胆滩 Urchin Shoal

一款原创的 Windows 扫雷类益智游戏：潮水退去，翻开沙滩，避开藏着的海胆。
名称、画面和音效均为原创，全部由代码生成。

## 下载和运行

在本仓库的 **Releases** 页面下载 `UrchinShoal.exe`，双击即可运行。
支持 64 位 Windows 10 / 11，不用安装，也不需要其他运行库。

程序没有购买代码签名证书，第一次运行时 Windows 可能提示"已保护你的电脑"，
点"更多信息" → "仍要运行"即可。

## 操作

| 操作 | 效果 |
| --- | --- |
| 左键 | 翻开格子（第一次永远安全） |
| 右键 | 放置或取下浮标 |
| 双击数字、中键、左右键同时按 | 浮标数量与数字相符时，翻开其余相邻格子 |
| 方向键 / 空格 / F | 移动 / 翻开 / 放浮标 |
| F1 / F2 / F4 / Ctrl+R | 玩法说明 / 新游戏 / 统计 / 重玩本局 |

## 功能

- 三档难度：浅滩 10×10（12 只）、礁湾 18×14（40 只）、深海 28×16（88 只）
- 自定义难度：宽 8–40、高 8–24。例如 9×9/10、16×16/40、30×16/99 都可以设置
- 每档难度的胜率、连胜连败和前五名最快用时
- 没玩完就关闭会自动存档，下次打开接着玩
- 问号标记、动画、声音、夜间外观、中文 / English
- 窗口可自由缩放，支持高分屏

设置、统计和存档保存在 `%APPDATA%\UrchinShoal\urchin-shoal.ini`，删除该文件夹即可清除。

## 从源码构建

C++17、Win32、GDI+，没有第三方依赖。在 Linux 上交叉编译：

```sh
sudo apt install cmake g++-mingw-w64-x86-64
cmake -B build -DCMAKE_TOOLCHAIN_FILE=tools/mingw-w64.cmake
cmake --build build          # 得到 build/UrchinShoal.exe
```

规则测试：

```sh
cmake -B build-test && cmake --build build-test && ctest --test-dir build-test
```

| 文件 | 内容 |
| --- | --- |
| `src/board.*` | 游戏规则，与平台无关 |
| `src/main.cpp` | 窗口、输入、绘制、菜单和对话框 |
| `src/art.*` / `src/sound.*` | 代码绘制的画面 / 代码合成的音效 |
| `src/store.*` / `src/text.h` | 设置、统计与存档 / 中英文文本 |
