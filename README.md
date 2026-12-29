# 3ds-cn-font-cache

在 Nintendo 3DS 自制程序中读取本机简体中文系统字库。第一个程序解压并写入 SD 卡，其他程序直接读同一份缓存。**不修改全局共享字体，不需要 FontSwap 插件，不附带任何字库。**

Portable C99 font loader with a libctru adapter, a Citro2D example and an NSUI-compatible SD cache. [English guide](docs/english.md) · [缓存协议与移植说明](docs/format.md) · [MIT](LICENSE)

适合有源码的 3DS 项目。库只提供字体数据，不自动翻译文本，也不会让已有的 `printf`、默认字体或其他游戏自动变成中文。无需运行 NSUI；有兼容缓存时甚至不会挂载字体标题。

## 接入现有项目

将 `include/` 和 `source/` 下的两个头文件、两个 C 文件加入项目。也可作为子模块使用：

```sh
git submodule add https://github.com/frilxy/3ds-cn-font-cache.git vendor/cnfont
```

在 devkitPro 的 3DS 模板 Makefile 里，把 `vendor/cnfont/source` 追加到 `SOURCES`，`vendor/cnfont/include` 追加到 `INCLUDES`。在 FS 和图形初始化后、主线程中加载一次，复用到退出。请保留 MIT 声明。

### Citro2D：从原始 CFNT 加载

```c
#include <stdlib.h>
#include <citro2d.h>
#include "cnfont_3ds.h"

CnFont raw = cnfont_read_raw();
C2D_Font font = raw.data ? C2D_FontLoadFromMem(raw.data, raw.size) : NULL;
free(raw.data);  // Citro2D 已复制并重定位；不能传入已修复指针的字体
// 有 font 时用 C2D_TextFontParse；否则用 C2D_TextParse 回退系统字体。
// 在最后一帧完成、所有引用此字体的文本不再使用后：
if (font) C2D_FontFree(font);
```

[完整下屏示例](examples/main.c) 显示缓存状态，按 START 退出。安装 devkitPro `3ds-dev` 后，在仓库根目录执行 `make example`，产物为 `build/cnfont.3dsx`。Citro2D 导入期间需要同时容纳普通堆和线性内存中的两份字体，内存紧张时请考虑下方接口。

### libctru：直接使用 CFNT_s

```c
#include "cnfont_3ds.h"

CnFont3DS cn = cnfont_open();
if (cn.font) {
    int glyph = fontGlyphIndexFromCodePoint(cn.font, 0x4E2D); // 中
    // 将 cn.font 和 glyph 交给现有渲染器使用
    (void)glyph;
}
cnfont_close(&cn);
```

此接口在线性内存上调用一次 `fontFixPointers`，返回可直接查询的字体。不要再次修复指针、写回缓存或自行释放；不要复制拥有所有权的句柄。返回系统字体时只借用，不释放系统内存。

| `source` | 含义 |
|---|---|
| `CNFONT_HIT` | 校验通过，直接使用 SD 缓存 |
| `CNFONT_CREATED` | 首次提取或重建成功 |
| `CNFONT_VOLATILE` | 字体可用，但缓存写入失败或已禁用 |
| `CNFONT_SYSTEM` | 仅 `cnfont_open()`：改用系统共享字体，简体字可能缺失 |
| `CNFONT_NONE` | 无可用字体，数据指针为空 |

## 条件与验证

- 首次提取需要本机存在标题 `0004009B00014102` 且应用可读取其 RomFS。CIA 的文件系统权限、3DSX 的运行环境可能不同。SD 不可写时仍可尝试当次加载。使用 `cnfont:` 作为临时挂载名，不要并发调用。
- 缓存位置：`sdmc:/nsui-vc-zh-Hans-v1.bin`，与 [NSUI-Exp-cn 预发布版](https://github.com/frilxy/NSUI-Exp-cn/releases/tag/v0.1.0-cn-rc.1) 互通。替换系统字体后如需强制刷新，请退出应用再删除缓存。不要分发缓存。
- 电脑执行 `make test`，仅使用合成数据。真机验证建议先备份已有缓存，首次运行观察“已建立缓存”，再换一个项目看是否“缓存命中”。最后测试损坏缓存和缺少字体时的回退。模拟器样本和单元测试不能替代真机验证。

## 来源

从 [NSUI-Exp-cn 的共享缓存实现](https://github.com/frilxy/NSUI-Exp-cn/tree/409fc625cb4f4eb09e0e9cefd59864f78d1ac62c/crates/nsui-core/src/vc/cn_font) 提取并重构。技术思路参考 [multilingual-keyboard-3ds](https://github.com/hamsterb0t/multilingual-keyboard-3ds)。采用 [libctru](https://github.com/devkitPro/libctru) 的标题挂载与字体接口，示例使用 [Citro2D](https://github.com/devkitPro/citro2d)。MIT 仅覆盖本仓库代码，不包含任天堂字体、游戏资源或第三方库。
