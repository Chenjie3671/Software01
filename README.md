# QT软件开发-日程表

使用 C++17、Qt 6 Widgets 编写的本地桌面月历，不需登录或联网。

## Windows 使用

运行 `QingXu.exe`。首次启动为空白日历，预览图中的示例不会写入你的数据。

- 单击日期查看当日安排，双击日期或按 Ctrl+N 新建；可以切换「全天」，或单击小时、分钟输入时间。定时日程的结束时间须在同一天且晚于开始时间。
- 单击右侧日程可编辑、改期或删除。点击圆圈切换完成状态，进度条随之更新。
- 月历底部可按工作、学习、生活、健康分类筛选。Ctrl+F 搜索所有日期的标题和备注，分类筛选仍然有效。按 Esc 清空搜索或关闭编辑框。
- 单击月份旁的下拉箭头跳转到某一天；Page Up / Page Down 切换月份，Ctrl+T 回到今天。月历获得焦点时也可用方向键选日期，按 Enter 新建。

## 保存与备份

日程在每次确认操作后保存至 `%LOCALAPPDATA%\QingXu\events.json`，为明文 JSON，不上传云端。退出后复制此文件即可备份；恢复时先退出应用，再用备份替换该文件。程序使用原子写入和单实例锁，读取失败时不会覆盖原文件。

## 构建与测试

在 Qt Creator 中打开 `QingXu.pro` 或 `CMakeLists.txt`，选择 Qt 6.4 或以上的桌面套件，构建并运行。Windows 发布版使用 Qt 6.11.2 和 MSYS2 UCRT64 MinGW 编译。

本工作区的 PowerShell 构建方式（需要 mingw32-make 和匹配的 MinGW 编译器）：

```powershell
./build.ps1
./build.ps1 -Tests
```

脚本优先使用工作区内的 `.deps/ucrt64/bin/qmake.exe`，否则使用 PATH 中的 qmake。也可以通过 CMake 配置 `-DPLANNER_TESTS=ON` 后运行 CTest。测试在独立临时目录内验证增改删、完成状态、搜索、筛选、日期导航、无效输入和保存后重读，示例截图只在测试目录生成。

## 组件

- `main.cpp`：启动、翻译与数据文件锁。
- `planner.cpp`：主窗口、月历绘制、当日列表和编辑对话框。
- `artwork.cpp`：QPainter 绘制的图标和山景。
- `store.cpp`：日程校验、检索、排序与 JSON 读写。
- `tests.cpp`：本地存储测试、Qt Widgets 交互测试和截图。

运行包动态链接 Qt 6（Qt 项目贡献者提供）和其他开源运行库。相关许可文本见运行目录 `licenses`，Qt 库可替换为兼容版本。

## 其它说明

-该软件作用为QT开发首次实践兼首次Github提交  
-部分界面由GPT 6.3 Astra设计（包括该README部分操作也由其完成）  
-初次提交甚至还要AI来帮我检查是否漏提交了一些源码或说明文件（男人叹气声）  
