# 内存与性能

## 字体主体与临时缓冲

先为完整字库申请一次空间，LZ11 使用输出本身作回溯窗口，不再保留完整压缩输入。普通堆临时缓冲默认 `128 KiB → 64 KiB → 32 KiB → 16 KiB → 512 B`；最后一档为栈内备用空间。自定义首选值最大 256 KiB，失败后只尝试更小的标准档。显式值不超过 512 字节时直接按指定大小使用栈缓冲。解压完成即释放临时堆缓冲，无论成功失败。未压缩 CFNT 不申请解压缓冲。

只支持常规结构的 CFNT v3，字库大小 128 字节至 4 MiB。检查 FINF、TGLP、CWDH 和 CMAP 的引用、块范围和字符映射边界。临时缓冲降级不能解决字库主体空间不足。报告中的 `font_size` 为头部声明大小，不等于内存峰值；`buffer_size` 是实际使用的输入缓冲。

## Citro2D

默认兼容路径用 `fontloader_read_raw_ex` 和 `C2D_FontLoadFromMem`。后者内部复制并重定位，所以会短暂同时持有普通堆和线性池中的两份字体。导入后立即释放原始副本。

单缓冲适配器通过 `linearMemAlign` 在现有线性池内取得 128 字节对齐的字库，直接解压、重定位、绑定纹理描述符，仅保留一份字体主体。按 3,287,688 字节样本估算，导入时少约 3.14 MiB 的完整副本，不代表总内存减半。

1. `dkp-pacman -Q citro2d` 核对版本。将 `adapters/citro2d` 加入源目录，保持目录关系和 `LICENSE.citro2d`。1.6.0 使用 `-DFONTLOADER_C2D_ABI=10600`，1.7.0 使用 `-DFONTLOADER_C2D_ABI=10700`。
2. 包含 `fontloader_c2d.h`，调用 `fontloader_c2d_load`。它依赖 [Citro2D 私有布局](https://github.com/devkitPro/citro2d/blob/147b02aae021da61b1f620446ad2892ecc45411e/source/internal.h#L75-L80)，宏是构建者确认而非运行时检测。未知版本不要强行定义，改用公开 API。
3. 最后一帧和引用都结束后调用 `fontloader_c2d_free`，此函数不能用于其他字体。单缓冲句柄也不能交给 `C2D_FontFree`。

## 复测建议

用相同主机和系统字体比较 `report.elapsed_ms`、`report.buffer_size`，分别记录首次启动和后续启动，避免把模拟器的存储延迟等同于真机。原 [3DFC 对照实验](https://github.com/frilxy/3ds-font-loader/tree/test/cache-benchmark/benchmark) 保留在独立历史分支，包含 SD 测试操作，不属于 3DFL 运行时或构建依赖。
