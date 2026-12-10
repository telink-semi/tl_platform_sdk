# tl322x D25F Link Scripts

This directory contains the GNU LD link scripts for TL322x (D25F). Select one in the IDE project settings according to your boot mode.

| File | Boot Mode | When to Use |
|------|-----------|-------------|
| `flash_boot.link` | Flash, XIP (default) | Standard application running from Flash; most project configurations use this |
| `flash_boot_ramcode.link` | Flash, most code in RAM | All code except the boot code executes from RAM (e.g. timing-sensitive or benchmark cases like Dhrystone); Flash serves as storage only |
| `flash_write_ac.link` | Flash + Flash Access Code (RAM image) | Link script of the standalone flash erase/write image used by the `FLASH_WRITE_AC` project configuration; linked at `FLASH_WRITE_AC_ADDR` (`-Wl,--defsym=...`), the image is downloaded to RAM by the tool and never stored in Flash |
| `nvm_boot.link` | NVM, XIP | Application boots from NVM (bin base `0x00400000`) instead of Flash |
| `ram_boot.link` | RAM only | Debugging: load the ELF directly into RAM via IDE/GDB, no Flash programming needed |

---

# tl322x D25F 链接脚本说明

本目录存放 TL322x（D25F）的 GNU LD 链接脚本，可在 IDE 工程配置中按启动方式选用。

| 文件 | 启动方式 | 适用场景 |
|------|----------|----------|
| `flash_boot.link` | Flash 启动，XIP（默认） | 标准的 Flash 运行应用，绝大多数工程配置使用 |
| `flash_boot_ramcode.link` | Flash 启动，代码大部分在 RAM | 除启动代码，其他代码全部在 RAM 执行（如对时序敏感或跑性能测试 Dhrystone），Flash 仅作存储 |
| `flash_write_ac.link` | Flash 启动 + Flash Access Code（RAM 镜像） | `FLASH_WRITE_AC` 工程配置使用的独立 flash 擦写镜像链接脚本；链接到 `FLASH_WRITE_AC_ADDR`（`-Wl,--defsym=...`），镜像由工具下载到 RAM，不存 flash |
| `nvm_boot.link` | NVM 启动，XIP | 程序从 NVM（基址 `0x00400000`）启动而非 Flash |
| `ram_boot.link` | 纯 RAM 运行 | 调试用：通过 IDE/GDB 直接把 ELF 加载进 RAM，无需烧写 Flash |
