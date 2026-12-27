# MarkExport · Notepad++ 64 位富文本导出插件

## 安装

关闭 Notepad++，解压 MarkExport-x64.zip，把整个 MarkExport 文件夹放进 Notepad++ 安装目录的 plugins 文件夹。最终路径应为 plugins\MarkExport\MarkExport.dll。重开后查看「插件 → MarkExport」。移除时关闭编辑器再移走该文件夹即可。仅适用于 64 位 Windows 的 x64 版 Notepad++，已测试 8.8.8。插件未签名。

## 验收

1. 在一个 UTF-8 的 C++ 文档中输入两行带中文的代码，用 Notepad++ 的「使用样式」给不同词加上第 1 和第 3 种样式。
2. 选中跨行文本，执行「复制带高亮的富文本」，粘贴到支持 HTML 或 RTF 的编辑器并选择保留源格式。复制会替换剪贴板。纯文本应用只能看到原文。
3. 用另外两个菜单分别导出 HTML 和 RTF，在浏览器及富文本编辑器中检查。另存时使用新文件名，不覆盖已有文件。不选文字时处理全文。

## 范围

保留语法前景和背景色、粗体、斜体、下划线，以及搜索的「标记全部」和手动样式 1 至 5。重叠时按 5、4、3、2、1、搜索标记、语法背景的顺序取第一个，使用设定的实色，不模拟编辑器透明度。临时智能匹配、行书签、ComparePlus 等第三方标记不在范围内。使用 Consolas 11pt，制表位和行距受粘贴软件影响。

只接受单一连续选区或全文，最大 8 MiB。推荐 UTF-8，非 Unicode 文件按 Scintilla 提供的代码页解码，代码页 0 使用系统 ANSI。不会更改源文件。导出在编辑器主线程执行，大文件可能需要等待。

## 复测

在有 LLVM-MinGW 的 Windows 上运行 build.cmd，生成 MarkExport.dll 并在独立窗口站验证剪贴板。运行 python -X utf8 integration.py "便携版 ZIP 的路径" 可对 Notepad++ 8.8.8 x64 便携版做隔离测试。脚本校验 ZIP 的 SHA-256 并在临时目录加载测试插件。integration.cpp 是测试入口，不应安装到日常编辑器。
正式版集成测试还需 Python 的 pywin32 和 Playwright、Edge 和 Windows PowerShell。测试通过独立桌面驱动正式 DLL 的三个菜单并核验文件。安装包另附授权文件。DLL 未签名，未实测 Word 或 Outlook。
