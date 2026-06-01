Here is a concise summary of every change and why it exists.

---

## What changed and why

**`sysflash/sysflash.h` — new, mandatory.** MCUBoot's swap engine (`swap_misc.c`, `swap_scratch.c`) calls `FLASH_AREA_IMAGE_PRIMARY(x)`, `FLASH_AREA_IMAGE_SECONDARY(x)`, and `FLASH_AREA_IMAGE_SCRATCH` as macros, not functions. Without this file the swap sources simply won't compile. It was not needed in OVERWRITE_ONLY because `loader.c` called `flash_area_id_from_image_slot()` directly instead.

**`mcuboot_config.h` — two additions.** Strategy changes to `MCUBOOT_SWAP_USING_SCRATCH`, and `MCUBOOT_USE_FLASH_AREA_GET_SECTORS` is added. This flag tells the bootutil loader to call `flash_area_get_sectors()` at runtime rather than assuming a fixed geometry. Without it, swap mode will not discover sector boundaries and cannot calculate swap step count or scratch sufficiency.

**`flash_layout.h` — scratch sizing is now a hard requirement.** The scratch area must be `≥` the largest single sector in either image slot. The new file adds compile-time assertions to catch misconfiguration and documents the exact trailer size formula so you know the maximum usable image size (256 KB − 40 bytes for this layout).

**`flash_map_backend.c` — `flash_area_get_sectors()` is now the critical path.** In OVERWRITE_ONLY it was called once and errors were non-fatal. In swap mode MCUBoot calls it before every swap step to know the exact erase/write address. The updated implementation adds a partial-overlap detector that returns `-EINVAL` with a clear message if your `flash_layout.h` slot boundaries do not align with physical sector boundaries — this catches the most common misconfiguration before it silently corrupts flash.

**`boot_main.c` — scratch validation and swap-type logging.** `flash_area_scratch_is_large_enough()` is called before `boot_go()` to abort early on a bad layout. `boot_swap_type_multi(0)` is called before and after `boot_go()` so the log shows what MCUBoot decided to do, which is essential for debugging the first time a swap runs.

**`CMakeLists.txt` — two new MCUBoot source files.** `swap_misc.c` contains the trailer read/write helpers and `boot_swap_type()`. `swap_scratch.c` is the scratch swap engine itself. Neither is compiled for OVERWRITE_ONLY, which is why they were absent before.

**`app_dfu.c` / `app_dfu.h` — new, application-side only.** Wraps `boot_set_pending_multi()`, `boot_set_confirmed_multi()`, and `boot_swap_type_multi()` into a clean API with readback verification and error codes. The confirm/revert logic is the most important addition for swap mode: `dfu_confirm()` must be called by the application after its self-test passes, or MCUBoot will revert the image on the next crash.

**`STM32F407_APP.ld` — linker origin offset and trailer guard.** `ORIGIN(FLASH)` is `0x08020020` (slot base + 32-byte header). `LENGTH` is reduced by both the header and the 40-byte trailer so the linker will error if your application grows into the trailer area. The `__Vectors` symbol placed at `ORIGIN(FLASH)` is the value you write into `SCB->VTOR` in `SystemInit()`.

**`system_init_app.c` — VTOR relocation.** `SCB->VTOR = (uint32_t)&__Vectors` must be the very first statement in `SystemInit()`, before `HAL_Init()` enables SysTick. The FPU enable and flash cache restoration follow immediately after.

**imgtool command — `--pad` is now required for both images.** Without `--pad`, the swap trailer at the end of the binary is uninitialised (all `0xFF`). MCUBoot reads `image_ok` from that area on every boot; an erased `0xFF` value means "unconfirmed", so without `--pad` even the primary slot image will appear to need rollback on first boot.