# Flash Write Access Code in RAM

The bootloader contains no flash erase/program code. The erase/write implementation is built as a
separate RAM-code image and is downloaded by the update tool at run time.

## English

### 1. Overview

For safety, the bootloader must not be able to modify the flash on its own: if it runs away, it must not
erase or program the flash by accident. The erase/write implementation is therefore compiled into a
separate RAM-code image (the "flash write access code", AC, in the sense of the AUTOSAR Fls access code
or a flashing-tool flash kernel). The update tool downloads the image into RAM, and the bootloader calls
it through a fixed table. The read path and the public flash API are unchanged.

### 2. How It Works

The image starts with a 40-byte table at `FLASH_WRITE_AC_ADDR`, and the entry point is the first word.
The image ends with a tail marker.

| Offset | Field | Description |
| --- | --- | --- |
| `0x00` | `erase_write` | Entry point of the image (`flash_write_ac`). |
| `0x04`–`0x1C` | Seven imports | Timeout helpers and the shared erase/erase-suspend state; refreshed before every call. |
| `0x20` | `image_size` | Image length in bytes, computed at link time. |
| `0x24` | `magic` | `0x21434146` ("FAC!"). |

Before every write, the two wrappers `flash_mspi_write_ram()` and `flash_mspi_write_encrypt_ram()`:

1. check the table magic (`0x21434146`);
2. locate the tail marker at `FLASH_WRITE_AC_ADDR + image_size - 4` and compare it with `0x2E434146`;
3. refresh the seven imports;
4. call `erase_write()`.

If the magic is absent or the tail marker does not match, the wrappers return `-2` without jumping into
RAM, so an image that was never downloaded or was only partially downloaded is never executed.

The image is a separate binary and cannot link the bootloader's symbols. The timeout helpers and the
shared erase/erase-suspend state are therefore passed through the import table. They are refreshed on
every call, so no initialization call is needed after a download.

The wrappers run with XIP disabled (`flash_reg_access_protect()` stops it), so the wrappers, the check
helper and the image itself are all RAM code.

### 3. Build Configurations

Both configurations are provided in `project/tlsr_riscv/tl322x/.cproject`.

| Item | `FLASH_WRITE_AC_Demo` | `FLASH_WRITE_AC` |
| --- | --- | --- |
| Purpose | Bootloader firmware | RAM image |
| Defines | `FLASH_WRITE_AC_EN=1`, `FLASH_WRITE_AC_ADDR=0x8000` | `FLASH_WRITE_AC_BUILD=1`, `FLASH_WRITE_AC_ADDR=0x8000` |
| Linker script | `flash_boot.link` | `flash_write_ac.link` |
| Sources | The Flash_Demo project | `flash_base.c` and `mspi.c` only |
| Key options | Linker flag `--defsym=FLASH_WRITE_AC_ADDR=0x8000` | `-nostdlib`, LTO off, no pre/post build |
| Output | `FLASH_WRITE_AC_Demo.bin` | `FLASH_WRITE_AC.bin` |

The image is linked at `0x8000` by `flash_write_ac.link`: the table is placed first and the tail marker
last. Link-time assertions reject a `.bss` section (a raw binary would not initialize it) and an image
larger than the 4 KB window.

### 4. Update Flow

1. Build the firmware with `FLASH_WRITE_AC_Demo`. No erase/write implementation is left in it.
2. Build the image with `FLASH_WRITE_AC`; the result is `FLASH_WRITE_AC.bin` in that configuration's
   output directory.
3. During an update, the tool downloads `FLASH_WRITE_AC.bin` to RAM `0x8000`. Afterwards
   `flash_erase_sector()` and `flash_write_page()` work unchanged and return `-2` if the image is not
   loaded or was not completely downloaded.

The image is never stored in flash; it is downloaded by the tool on every update. It is
position-dependent, so it must be downloaded to exactly `0x8000`.

### 5. Notes and Constraints

- The RAM address appears twice per configuration, `FLASH_WRITE_AC_ADDR` (compile) and
  `-Wl,--defsym=FLASH_WRITE_AC_ADDR=...` (link): four places in total. Change them together.
- `image_size` is derived at link time from the `_flash_write_ac_end` symbol; do not maintain it by hand.
- `0x8000` must stay above the bootloader's `_ILM_USE_END`, otherwise the image overwrites its own
  RAM code. `flash_boot.link` asserts this when `--defsym` is passed; projects that do not define the
  symbol are unaffected.
- Erase, page program and status writes (write protection, `flash_lock`/`flash_unlock`, QE, OTP lock) all
  go through the two wrappers, so none of their implementations is left in the bootloader. Application
  code that calls them can remain; it enters the image at run time.
- The flash suspend/resume feature is not supported in this scenario, please ensure that the `FLASH_ERASE_SUSPEND_ENABLE` macro is not enabled,
  otherwise a compilation error will occur.
- If the IDE does not list the two configurations, close the project and open it again.

## 中文

### 1. 概述

安全要求：bootloader 自身不能修改 flash，避免程序跑飞时误擦写。因此擦写实现被单独编译成一段 RAM
code 镜像（flash write access code，AC，对应 AUTOSAR Fls 的 access code / 刷写工具里的 flash
kernel）。升级时由工具把镜像下载到 RAM，bootloader 通过一张固定表调用。读路径和对外 flash API
保持不变。

### 2. 工作原理

镜像从 `FLASH_WRITE_AC_ADDR` 处一张 40 字节的表开始，入口是表的第一个字；镜像末尾有一个 tail
marker。

| 偏移 | 字段 | 说明 |
| --- | --- | --- |
| `0x00` | `erase_write` | 镜像入口（`flash_write_ac`）。 |
| `0x04`–`0x1C` | 7 项导入 | 超时回调和擦除/擦除挂起共享状态，每次调用前刷新。 |
| `0x20` | `image_size` | 镜像长度（字节），链接期算出。 |
| `0x24` | `magic` | `0x21434146`（"FAC!"）。 |

每次写操作前，两个 wrapper `flash_mspi_write_ram()` 和 `flash_mspi_write_encrypt_ram()` 依次：

1. 校验表 magic（`0x21434146`）；
2. 在 `FLASH_WRITE_AC_ADDR + image_size - 4` 处取 tail marker，与 `0x2E434146` 比较；
3. 刷新 7 项导入；
4. 调用 `erase_write()`。

magic 不存在或 tail 不匹配时，wrapper 返回 `-2`，不会跳进 RAM，因此从未下载或只下载了一部分的
镜像不会被执行。

镜像是独立二进制，链接不到 bootloader 的符号，所以超时回调和擦除/擦除挂起共享状态通过导入表传入，
并在每次调用前刷新；下载完成后不需要任何初始化调用。

wrapper 运行时 XIP 已关闭（`flash_reg_access_protect()` 会停掉 XIP），因此 wrapper、校验函数和镜像
本身都必须是 RAM code。

### 3. 工程配置

两个配置都已在 `project/tlsr_riscv/tl322x/.cproject` 中提供。

| 项 | `FLASH_WRITE_AC_Demo` | `FLASH_WRITE_AC` |
| --- | --- | --- |
| 用途 | bootloader 固件 | RAM 镜像 |
| 宏 | `FLASH_WRITE_AC_EN=1`、`FLASH_WRITE_AC_ADDR=0x8000` | `FLASH_WRITE_AC_BUILD=1`、`FLASH_WRITE_AC_ADDR=0x8000` |
| 链接脚本 | `flash_boot.link` | `flash_write_ac.link` |
| 源码 | Flash_Demo 工程 | 仅 `flash_base.c` 和 `mspi.c` |
| 关键选项 | 链接参数 `--defsym=FLASH_WRITE_AC_ADDR=0x8000` | `-nostdlib`、关闭 LTO、无 pre/post build |
| 产物 | `FLASH_WRITE_AC_Demo.bin` | `FLASH_WRITE_AC.bin` |

镜像由 `flash_write_ac.link` 链接到 `0x8000`：表放最前，tail marker 放最后。链接期断言会拒绝
`.bss` 段（纯二进制不会初始化它）和超过 4 KB 窗口的镜像。

### 4. 升级流程

1. 用 `FLASH_WRITE_AC_Demo` 编译固件，其中不含任何擦写实现。
2. 用 `FLASH_WRITE_AC` 编译镜像，产物是该配置输出目录下的 `FLASH_WRITE_AC.bin`。
3. 升级时由工具把 `FLASH_WRITE_AC.bin` 下载到 RAM 的 `0x8000`。之后
   `flash_erase_sector()` 和 `flash_write_page()` 用法不变；镜像未加载或未下载完整时返回 `-2`。

镜像不落 flash，每次升级都由工具直接下载。镜像是位置相关代码，必须下载到 `0x8000`。

### 5. 注意事项

- RAM 地址在每个配置里出现两次，`FLASH_WRITE_AC_ADDR`（编译）和
  `-Wl,--defsym=FLASH_WRITE_AC_ADDR=...`（链接），共四处，必须一起修改。
- `image_size` 由链接符号 `_flash_write_ac_end` 在链接期算出，不要手工维护。
- `0x8000` 必须高于 bootloader 的 `_ILM_USE_END`，否则镜像会覆盖它自己的 RAM code。传入
  `--defsym` 时 `flash_boot.link` 会做断言检查；未定义该符号的工程不受影响。
- 擦除、页写和 status 写（写保护、`flash_lock`/`flash_unlock`、QE、OTP lock）底层都经过两个
  wrapper，所以这些写实现都不在 bootloader 里。调用它们的上层代码可以保留，运行时进入镜像执行。
- 本场景不支持flash suspend/resume功能，请确保`FLASH_ERASE_SUSPEND_ENABLE`宏未使能，否则会编译报错。
- 如果 IDE 中没有显示这两个配置，请关闭工程后重新打开。
