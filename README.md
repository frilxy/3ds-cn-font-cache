# 3DS Font Cache · 3DFC

在 Nintendo 3DS 自制程序中加载本机系统字库。第一个应用负责解压，其他应用复用同一张 SD 卡上的缓存。每个应用有自己的诊断日志，不改动系统共享字体，不需要 FontSwap，不包含字体文件。

**当前只支持简体中文 `zh-Hans`。** 繁体中文、韩文和标准字体仅预留枚举值，未注册的语种不会误用简中字库。

[English](README.en.md) · [API 与内存](docs/API.md) · [3DFC v1 规范](docs/format.md) · [日志与排错](docs/LOGGING.md) · [变更记录](CHANGELOG.md) · [MIT](LICENSE)

## 接入

```sh
git submodule add https://github.com/frilxy/3ds-font-cache.git vendor/3dfc
```

将 `vendor/3dfc/source` 加入 devkitPro 模板的 `SOURCES`，`vendor/3dfc/include` 加入 `INCLUDES`。也可以直接复制这两个目录和 `LICENSE`。C++ 项目仍请将 `.c` 作为 C 编译。FS、APT 及图形初始化后，在主线程加载一次，复用到退出。**不在逐帧绘制中加载。**

### 使用 Citro2D 绘制中文

```c
#include <stdlib.h>
#include <citro2d.h>
#include "fontcache_3ds.h"

FontCacheOptions opts = {"myapp", 0, FONTCACHE_ZH_HANS};
FontCacheReport report;
FontCacheData raw = fontcache_read_raw_ex(&opts, &report);
C2D_Font font = raw.data ? C2D_FontLoadFromMem(raw.data, raw.size) : NULL;
free(raw.data);  // Citro2D 已复制字体
// 用 C2D_TextFontParse 绘制；font 为空时改用 C2D_TextParse。
// 最后一帧完成且不再引用字体后，再执行：
if (font) C2D_FontFree(font);
```

[完整下屏示例](examples/citro2d/main.c)。只需默认设置时用 `fontcache_read_raw()`。库返回的原始数据尚未重定位，不能直接作为 `CFNT_s` 查询。

### 使用 libctru 查询字形

```c
#include "fontcache_3ds.h"

FontCache3DS cn = fontcache_open();
if (cn.font) {
    int glyph = fontGlyphIndexFromCodePoint(cn.font, 0x4E2D); // 中
    (void)glyph;
}
fontcache_close(&cn);
```

[完整查询示例](examples/libctru/main.c)。该接口已完成指针重定位，加载失败时可借用系统共享字体。不改变其他代码的默认字体，也不会自动翻译文本。

## SD 卡布局

```text
sdmc:/3ds/3dfc/
├── cache/
│   └── zh-Hans.3dfc
└── logs/
    ├── citro2d-demo.log
    └── libctru-demo.log
```

- 目录自动创建。**应用名只影响日志，不影响缓存路径**。默认每个应用覆盖上一次加载记录，推荐 3DSX 主动传入稳定的 `app_id`。
- 首次提取要求应用能读取本机 NAND 字体标题 `0004009B00014102`。有效缓存命中时不挂载标题；保存失败仍可在内存中使用成功读取的字体。
- **不兼容 NSC1**：不读取、复制、迁移或删除旧版根目录文件。旧应用需要更新并重新构建才能共享 3DFC。没有适配的旧应用仍可能需要自己的文件。
- 若更换了本机字库，使用 `FONTCACHE_FORCE_REFRESH`。缓存不是可再分发的资源，不要上传到仓库或打进安装包。

## 构建与测试

- `make test`：本机 C99 编译器、Make 和 Python 3；用合成字库及模拟的 3DS 接口验证 CRC、恢复、日志、回退和选项。无需主机字体。
- `make example`：安装 devkitPro `3ds-dev`，生成 `build/citro2d.3dsx` 和 `build/libctru.3dsx`。按 START 退出。先运行一个再运行另一个，可分别检查 `source=title`、`source=cache`。
- 无 libctru 的项目可单独编译 C99 核心，详见 [API](docs/API.md)。模拟器结果不能替代各机型的真机验证。

## 来源与授权

源自 [NSUI-Exp-cn 字体加载实验](https://github.com/frilxy/NSUI-Exp-cn/tree/409fc625cb4f4eb09e0e9cefd59864f78d1ac62c/crates/nsui-core/src/vc/cn_font)，思路参考 [multilingual-keyboard-3ds](https://github.com/hamsterb0t/multilingual-keyboard-3ds)。使用 [libctru](https://github.com/devkitPro/libctru)，绘制示例使用 [Citro2D](https://github.com/devkitPro/citro2d)。MIT 仅覆盖本仓库代码，不覆盖任天堂字体、游戏资源或第三方库。
