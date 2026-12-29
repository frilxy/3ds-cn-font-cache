# 诊断日志与排错

3DS 适配层每次加载结束写一条固定字段记录到 `sdmc:/3ds/3dfc/logs/<app_id>.log`，小于 2 KiB，覆盖上次记录，不上传。请先复制日志再重试。`app_id` 建议使用稳定的小写英文标识，允许 1–32 个 ASCII 字母、数字、短横线或下划线。FAT 不区分大小写。非法或缺省时，CIA 尝试使用 16 位十六进制程序 ID，3DSX 或查询失败时使用 `default`；多个未命名应用可能覆盖彼此的日志。

## 先看 `[result]`

- `request`：参数和语言是否受支持。`source=cache` 表示读到缓存，`title` 表示成功读取本机系统字库，`system` 表示回退系统共享字体，`none` 表示无可用数据。`raw` 接口不知晓后续渲染结果。
- `requested_bytes`：最近一次申请的字库大小，不等于应用总占用。`elapsed_ms`：加载耗时，不含写日志。`api=raw` 不含调用者后续的 Citro2D 导入，`api=citro2d` 包含单缓冲绑定。绑定时纹理描述符分配失败会记录 `request=out_of_memory` 和 `source=none`。
- `[cache] read=missing` 在首次启动时正常。`backup=1` 表示尝试了上次中断留下的备份。`save=skip` 在命中、禁用缓存或保护未来格式时正常。`source=title` 且 `save=write_failed` 时，本次可用，但下次可能再次解压。
- `[title] read=skip` 表示未请求字体标题，此时 `mount_rc` 不适用。`mount_failed` 看 `mount_rc`（3DS Result）；`open_failed` 看 `errno`。不要把 `errno` 和 3DS Result 混用。
- `FontCacheReport` 提供同一调用的结构化状态。`report.log` 和 `report.log_errno` 用于日志本身写入失败的情况。关闭自动日志后仍能取报告。

| 情况 | 建议 |
|---|---|
| `bad_header` / `bad_size` / `bad_crc` / `read_failed` | 检查 SD 卡。正常模式会尝试从系统标题重建 |
| `wrong_title` | 标题身份与目标语种不符；不要重命名其他字库充当简中 |
| `newer_format` / 缓存 `unsupported` | 更新库。旧版不会覆盖新协议或未知标志 |
| `mount_failed` / `open_failed` | 确认本机有字体标题、可访问、挂载名没有冲突 |
| `lz11_failed` / `invalid_cfnt` | 输入损坏或不是支持的常规布局 |
| `out_of_memory` | 检查普通堆和线性池；避免重复加载和长期保留原始副本 |
| `write_failed` / `rename_failed` | 检查目录、写保护、可用空间，确认没有其他写入者 |
| `source=cache` 仍缺字 | 校验只证明格式和内容一致，不保证覆盖所有字形。检查应用是否实际使用了自定义字体，必要时强制刷新 |
