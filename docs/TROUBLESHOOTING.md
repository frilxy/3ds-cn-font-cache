# 3DFL 2.0 排错

库只返回 `FontLoaderReport`，不创建日志文件。`fontloader_status_name(report.status)` 为原始结果，`fontloader_source_name(report.source)` 为实际来源。应用可自行显示或写入已有日志。

| 字段或状态 | 含义及建议 |
|---|---|
| `nand` + `ok` | 目标字库已成功加载。若仍缺字，检查绘制代码是否传入自定义字体，确认主机安装的字库确实包含所需字符。 |
| `fallback` | libctru 接口在目标加载失败后借用了共享字体；查看原始 `status`。 |
| `none` | 未返回自定义数据。原始数据或 Citro2D 接口需由应用选择默认绘制路径。 |
| `unsupported` / `bad_options` | 目前只支持 `FONTLOADER_ZH_HANS`，缓冲上限为 262144 字节；错误参数不会触发系统回退。 |
| `mount_failed` | 查看 `mount_result` 的 3DS Result；确认有目标标题、允许访问且 `fontloader:` 挂载名未占用。CIA 与 3DSX 的权限可能不同。 |
| `open_failed` / `read_failed` | 查看 `file_error`；短读可能没有 errno。检查标题内的文件和长度。 |
| `bad_header` / `bad_size` / `lz11_failed` / `invalid_cfnt` | 内容不是支持的 CFNT v3、长度越界、LZ11 数据有误或内部表不合法。不要把已重定位的字库作为文件输入。 |
| `out_of_memory` / `bind_failed` | 查看 `font_size` 和 `allocation_result`。检查线性池、普通堆以及适配器；减少临时缓冲并不减少最终字库大小。 |

## 真机复测

1. 运行 libctru 示例，记录屏幕上的来源、状态、字库大小、实际缓冲和耗时。
2. 运行 Citro2D 示例，检查下屏中文与正常退出。字体标题不可用时默认文本可能缺字。
3. 对比运行前后的字体目录和旧文件。3DFL 不要求删除现有旧文件，也不依赖其内容。宿主应用或 Homebrew Launcher 自身仍可能写入其他文件。
