# MarkExport

A Windows x64 Notepad++ plugin for copying or exporting highlighted text. For example, select a log excerpt, mark errors with style 3 and copy it to a rich text editor. Syntax colors and manual backgrounds travel together. Inspired by [NPP_ExportPlugin #15](https://github.com/chcg/NPP_ExportPlugin/issues/15).

[Download the plugin](https://github.com/y9295915-pixel/MarkExport/releases/latest) · [中文说明](README.zh-CN.md)

## Install

Exit Notepad++. Extract the ZIP and copy the entire MarkExport folder under the Notepad++ plugins directory. The resulting path should be `plugins\MarkExport\MarkExport.dll`. Reopen Notepad++ and choose **Plugins → MarkExport**. Remove the folder while Notepad++ is closed to uninstall. The DLL is unsigned. Tested on 64-bit Notepad++ 8.8.8.

## Use

Select a continuous range, or leave the selection empty for the entire document. The three menu items are in Chinese.

- **复制带高亮的富文本** replaces the clipboard with HTML, RTF and Unicode text. Choose Keep Source Formatting in the receiving app if available.
- **导出 HTML…** saves UTF-8 HTML to a new file.
- **导出 RTF…** saves Unicode RTF to a new file.

Foreground, background, bold, italic and underline come from the syntax style. Overlapping backgrounds use manual styles 5 through 1 in descending priority, then search marks, then syntax background. Colors are solid. No bookmarks, temporary smart matches or ComparePlus decorations. Uses Consolas 11pt. Tabs and line spacing can vary by application.

Limit: 8 MiB of source text, one continuous selection, no embedded NULs. UTF-8 is recommended. Decoding uses the Scintilla code page, with system ANSI for code page zero. Large exports can pause the editor. Word and Outlook were not tested.

## Build and test

Use LLVM-MinGW targeting x86_64 Windows with g++ on PATH. Run `build.cmd` to build the DLL and test the clipboard in a separate window station. For integration tests, install Python with pywin32 and Playwright, have Microsoft Edge and Windows PowerShell available, and supply the official [8.8.8 portable x64 ZIP](https://github.com/notepad-plus-plus/notepad-plus-plus/releases/tag/v8.8.8).

```text
python -X utf8 integration.py "path\to\npp.8.8.8.portable.x64.zip"
```

The test verifies the archive digest, runs a temporary editor on a separate desktop, loads the actual release DLL and a test-only probe, exercises all three menu commands, checks clipboard data, renders HTML in Edge and reads RTF in Windows RichTextBox. It also checks overlapping highlights, selection boundaries, Unicode, invalid input and overwrite protection. Never install the probe in a regular editor.

Original plugin and test sources are MIT licensed. LLVM runtime terms accompany the binary. Notepad++ is not included.
