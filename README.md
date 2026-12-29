# 3DS Font Loader · 3DFL

在 Nintendo 3DS 自制软件中直接读取本机 NAND 系统字库。**不读写 SD 卡，不建立缓存或目录，不生成日志，不修改系统共享字体。** 不附带任天堂字体，不需要 FontSwap 插件。

[English](README.en.md) · [API 与资源所有权](docs/API.md) · [内存与性能](docs/PERFORMANCE.md) · [排错](docs/TROUBLESHOOTING.md) · [变更记录](CHANGELOG.md)

目前只启用简体中文 `zh-Hans`。不检查主机地区、汉化状态或当前共享字体的覆盖率，即使系统已能显示中文，仍统一读取标题 `0004009B00014102` 中的 `cbf_zh-Hans-CN.bcfnt.lz`。成功时使用本机安装的这套字体，失败时才考虑系统字体。库不翻译文本，不改变应用默认渲染器。

## 接入

```sh
git submodule add https://github.com/frilxy/3ds-font-loader.git vendor/3dfl
```

把 `vendor/3dfl/source` 加入 devkitPro 模板的 `SOURCES`，`vendor/3dfl/include` 加入 `INCLUDES`。也可复制这两个目录和 `LICENSE`。C++ 项目请仍把 `.c` 作为 C 编译。在 FS 和图形初始化后，由主线程加载一次，复用到退出。每次显式调用都重新读取，不要在绘制循环中调用。

### libctru：已重定位字体

```c
#include "fontloader_3ds.h"

FontLoaderReport report;
FontLoader3DS font = fontloader_open_ex(NULL, &report);
if (font.font) {
    int glyph = fontGlyphIndexFromCodePoint(font.font, 0x4E2D); // 中
    (void)glyph;
}
fontloader_close(&font);
```

无需报告时直接用 `fontloader_open()`。加载失败后可能借用系统共享字体，检查 `font.source`；始终使用配套的 `fontloader_close()`。见 [libctru 示例](examples/libctru/main.c)。

### Citro2D：公开 API，跨版本首选

```c
#include <stdlib.h>
#include <citro2d.h>
#include "fontloader_3ds.h"

FontLoaderData raw = fontloader_read_raw();
C2D_Font font = raw.data ? C2D_FontLoadFromMem(raw.data, raw.size) : NULL;
free(raw.data);
// 成功用 C2D_TextFontParse，失败用 C2D_TextParse。
// 等 GPU 和所有引用结束后：
if (font) C2D_FontFree(font);
```

### Citro2D：可选单缓冲

已核对的 Citro2D 1.6.0 / 1.7.0 可直接在线性内存解压并绑定图集，省去完整的临时字库副本。它依赖指定版本的私有布局，须按[适配说明](docs/PERFORMANCE.md)加入额外源文件和 ABI 宏。

```c
#include "fontloader_c2d.h"

FontLoaderOptions options = {FONTLOADER_ZH_HANS, 128 * 1024};
FontLoaderReport report;
C2D_Font font = fontloader_c2d_load(&options, &report);
// NULL 时由调用方决定是否用默认字体。最后一帧完成后：
fontloader_c2d_free(font); // 禁止使用 C2D_FontFree 释放此句柄
```

[Citro2D 下屏示例](examples/citro2d/main.c) 同时展示两条路径。

## 构建与验证

- `make test`：C99、Make、Python 3，合成字库和模拟服务，不需要真实字体。验证 NAND 优先、只读路径、旧文件不变、内存降级和错误回退。
- `make example`：安装 devkitPro `3ds-dev` 后生成 `build/libctru.3dsx` 与 `build/citro2d.3dsx`。
- `make example-single`：检查 Citro2D 版本并生成 `build/citro2d-single.3dsx`。示例按 START 退出。

**从 1.x 升级**：这是不兼容的 API 更新。删除项目内旧版库源码后重新接入、编译。3DFL 不读取、迁移或清理旧 NSC1 / 3DFC 文件。若本机没有可读的简中字库，旧缓存也无法作为后备。旧实现可查阅 [3DFC 1.1.0 历史提交](https://github.com/frilxy/3ds-font-loader/tree/b9a7d9442601260ed26ebc34bd6c80a1c373e24e)。

## 来源与许可

源自 [NSUI-Exp-cn](https://github.com/frilxy/NSUI-Exp-cn) 字体实验，思路参考 [multilingual-keyboard-3ds](https://github.com/hamsterb0t/multilingual-keyboard-3ds)。使用 [libctru](https://github.com/devkitPro/libctru) 和 [Citro2D](https://github.com/devkitPro/citro2d)。核心为 [MIT](LICENSE)，可选适配器须保留 [zlib 许可](adapters/citro2d/LICENSE.citro2d)。许可不覆盖任天堂字体或第三方库。
