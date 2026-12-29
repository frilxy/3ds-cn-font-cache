# 3DFC 接入约定

## 选择加载入口

| 入口 | 数据及所有权 | 失败处理 |
|---|---|---|
| `fontcache_open()` / `fontcache_open_ex()` | 线性池分配、128 字节对齐，返回已重定位的 `CFNT_s *`。用 `fontcache_close(&handle)` 释放 | 正常模式可借用系统字体，仍失败则为空 |
| `fontcache_read_raw()` / `fontcache_read_raw_ex()` | 普通堆中的 CFNT 文件内容，用 `free(raw.data)` 释放 | 空指针，调用者决定回退 |
| `fontcache_c2d_load()` | [可选适配层](PERFORMANCE.md)，直接引用线性内存。仅用 `fontcache_c2d_free(font)` 释放 | 空指针，调用者决定回退 |
| `fontcache_load()` | C99 核心；使用 `FontCacheIO` 的分配器及文件回调 | 空指针，不挂载 3DS 服务，不自动写日志 |

`_ex` 的两个参数均可为 `NULL`，分别表示默认配置和不取报告。无参入口与传入两个 `NULL` 等价。每次调用都是独立加载，不做全局对象缓存。调用者应在初始化时加载一次并持有，避免每帧读卡或重复分配。程序间共享的是 SD 文件，不是内存。`fontcache:` 为临时挂载名，调用必须串行。

```c
FontCacheOptions options = {"myapp", FONTCACHE_NO_LOG, FONTCACHE_ZH_HANS};
FontCacheReport report;
FontCache3DS handle = fontcache_open_ex(&options, &report);
// 检查 handle.font；可将 report 交给应用本身的日志系统。
fontcache_close(&handle);
```

## 选项

`app_id` 只用于日志。`flags=0` 为自动读写缓存和日志。`FONTCACHE_NO_LOG` 可与以下任一项按位或；其他策略互斥，未知位或冲突时返回 `bad_options`。

| 选项 | 行为 |
|---|---|
| `FONTCACHE_CACHE_ONLY` | 只读有效缓存或中断备份，不挂载标题、不回退共享字体、不改动缓存。若不能有任何文件写入，另加 `FONTCACHE_NO_LOG` |
| `FONTCACHE_NO_CACHE` | 不读写缓存，直接尝试本机标题 |
| `FONTCACHE_FORCE_REFRESH` | 仅检查旧头以保护未来版本，不复用内容；重新读取主机标题，校验成功后尝试替换。失败不清空旧缓存 |

`FONTCACHE_ZH_HANS` 为默认语言。`FONTCACHE_ZH_HANT`、`FONTCACHE_KO`、`FONTCACHE_STD` 是预留值，对应 `fontcache_spec()` 返回 NULL、`report.request=FONTCACHE_UNSUPPORTED`，不会读写其他语言的缓存，也不自动返回默认字体。将来新增语种时在 `fontcache_spec()` 注册唯一标签、标题和文件名，并验证相应字体布局和覆盖范围。不要把标签直接取自外部输入。

## 内存与平台

libctru 接口使用已有的线性内存池；系统共享字体不可写，不释放。原始接口返回相对偏移，Citro2D 会自行复制并调用 `fontFixPointers`，不能传入已经重定位的字体。导入期间需要两块各约字体大小的空间，导入后及时释放原始副本。缓存命中仍需要内存。缓存分配失败时不会反复尝试分配同一份字库。

C99 接口 `fontcache_load(&io, dir, &options, &report)` 接收已有目录，`NULL` 表示无缓存。目录和文件名拼接后须短于 256 字节。`open_source(context, spec)` 返回位于文件开头的二进制 `FILE *`，由库关闭；回调可为 NULL。若需挂载，待函数返回后卸载。成功时调用 `io.release(raw.data)`。核心仅支持常规结构的 CFNT v3 和 LZ11（含扩展长度），不处理通用字体转换。

无 libc 的 VC 模板应独立实现[文件协议](format.md)，提前规划内存预算。此库不提供 VC 代码注入或修改应用内存配额的功能。
