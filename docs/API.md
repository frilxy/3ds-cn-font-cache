# 3DFL 2.0 接入约定

## 配置和来源

`FontLoaderOptions` 只有两个字段，零初始化即简体中文和 128 KiB。`language` 仅启用 `FONTLOADER_ZH_HANS`。`FONTLOADER_ZH_HANT`、`FONTLOADER_KO`、`FONTLOADER_STD` 仅预留，`fontloader_spec()` 对未注册值返回 NULL。未来应在这里注册匹配的标题、文件名及语言标签，并验证字体布局，不依赖主机地区。

`buffer_size` 的单位为字节；0 表示默认值，1 到 262144 为显式值。缓冲只用于压缩输入。`options` 和 `report` 均可传 NULL。无参入口与传入两个 NULL 等价。

3DS 入口固定从 `MEDIATYPE_NAND` 标题 `0004009B00014102` 只读打开 `cbf_zh-Hans-CN.bcfnt.lz`，不在加载前查询或探测共享字体。`fontloader:` 是临时挂载名，调用必须串行；不要在逐帧绘制中打开字体。库不会自动去重，应用应持有并复用一个句柄。

## 生命周期

| 接口 | 成功 | 失败与释放 |
|---|---|---|
| `fontloader_open()` / `fontloader_open_ex()` | `FontLoader3DS.font` 为已完成指针重定位的 `CFNT_s *` | 有效请求失败才尝试借用系统字体，检查指针及 `source`。始终调用 `fontloader_close(&handle)`，不要复制拥有所有权的句柄 |
| `fontloader_read_raw()` / `fontloader_read_raw_ex()` | `FontLoaderData` 为未重定位的 CFNT 数据和长度 | 失败返回空数据，不能把系统内存当文件。成功用 `free(data.data)` 释放 |
| `fontloader_c2d_load()` | [可选适配器](PERFORMANCE.md) 直接引用线性内存 | 失败返回 NULL，由应用选择默认绘制路径。用 `fontloader_c2d_free(font)` 释放，不要混用 `C2D_FontFree` |
| `fontloader_load()` | 可移植 C99 解码器，返回未重定位数据 | 失败返回空数据；成功时使用传入的配套释放器 |

`FONT_SOURCE_NAND` 表示目标数据加载成功，`FONT_SOURCE_FALLBACK` 仅在库实际借用共享字体时返回，`FONT_SOURCE_NONE` 表示库没有返回可用字体。`status` 与 `source` 分开记录，回退成功不会抹掉原始错误。见[错误说明](TROUBLESHOOTING.md)。

## 非 libctru 项目

只需要 `include/fontloader.h` 与 `source/fontloader.c`。传入从 0 开始的只读二进制流、分配与释放函数：

```c
FontLoaderReport report;
FontLoaderData raw = fontloader_load(stream, malloc, free, NULL, &report);
fclose(stream); // 由调用方负责关闭
if (raw.data) {
    // 在这里使用原始 CFNT；不要重复重定位。
    free(raw.data);
}
```

核心不打开路径、不操作平台服务。它假定调用方已选择正确字体来源，不鉴别文件身份。挂载结果、压缩文件大小和耗时由 3DS 层补充。`compressed_size` 在未压缩或长度不可得时为 0。`elapsed_ms` 为加载耗时，不含调用者的后续处理；单缓冲接口包含绑定，libctru 失败后获取共享字体的时间不计入。
