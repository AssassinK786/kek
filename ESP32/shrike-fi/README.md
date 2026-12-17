# kek on the Vicharak Shrike-Fi (ESP32-S3FN8, no PSRAM): Unix V6

Build environment `shrike_fi` in `ESP32/platformio.ini` (`-DSHRIKE_FI=1`). Everything board-specific is under `SHRIKE_FI`:

- **Disks:** raw flash partitions instead of SD/LittleFS (`partitions-shrike-fi-8MB.csv`): `rk0` at 0x210000 and `rk1` at
  0x470000 (2.4 MB each); `disk_backend_esp32` reads with `esp_partition_read` and writes with read-modify-erase-write per 4 KB sector.
- **Memory:** the chip has 512 KB SRAM and no PSRAM, and no single 128 KB block can be allocated, so `memory` keeps PDP-11 RAM
  as 16 KB blocks; 18 pages (144 KB) by default. WiFi is not started.
- **Power-up boot:** the debugger attaches rk0/rk1, loads the RK05 bootstrap and boots `rkunix.40` (plain `rkunix` stops with
  trap type 1 on the 11/70). Press a key within 2 s for the `0>` menu.

## Flash

```
pio run -e shrike_fi
esptool --chip esp32s3 write-flash 0x0 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 firmware.bin \
        0x210000 unix0_v6_rk.dsk 0x470000 unix1_v6_rk.dsk
```

Disks: the SIMH Unix V6 kit (`uv6swre.zip`: unix0_v6_rk.dsk root, unix1_v6_rk.dsk /usr). Console: 115200 baud on the
board's USB-serial (CH9102). Log in as root; run `sync` before power-off.

**Note:** in that kit `unix0_v6_rk.dsk` has a damaged free list (block 654 three times at the top, and it belongs to
inode 100), so the first file that grows past 512 bytes loses all but its last block. Remove the three entries from the
superblock free list before writing files (`v6fs.py` can inspect the image).

## Tools here

- `v6fetch.c`: a neofetch-style program in V6 C (no `#` or `@` in the text: they are the V6 tty erase and kill
  characters). Type it in with `cat > fetch.c`, then `cc fetch.c; cp a.out /bin/fetch`.
- `v6fs.py`: a host-side tool for V6 RK05 images: ls, stat, cat, and put for files up to 4 KB.

```
  .------------------.   root on shrike-fi
  | d i g i t a l    |   -----------------
  | p d p - 1 1 / 70 |   OS:     UNIX 6th Edition
  |                  |   Kernel: rkunix.40 (1975)
  | o o o o o o o o  |   CPU:    PDP-11/70 (kek)
  | = = = = = = = =  |   Memory: 144 KB core
  | RUN BUS USER     |   Disks:  2 x RK05 (rk0, rk1)
  '------------------'   Host:   ESP32-S3FN8 240 MHz
                         Board:  Vicharak Shrike-Fi
                         Shell:  /bin/sh
                         Users:  1 logged in, 5 accounts
                         Date:   Sat Aug 20 12:19:15 1994
```
