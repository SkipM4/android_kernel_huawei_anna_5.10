# Building the Huawei P40 kernel

This branch targets the Huawei P40 ANA-AN00 (Anna, Kirin 990). It combines
Huawei's HarmonyOS 3.0.0 Linux 5.10.43 source release with Android common
`android12-5.10` at `1a83dacb829f`, including Linux stable `v5.10.276`.
The initial Android common join at `955f917251d8` is a reference point,
not a claim that the vendor snapshot was built from that exact commit.

The TEE client and related firmware interface changes use the Huawei
ALN-AL00 HarmonyOS 4.2 Linux 5.10.43 release as a reference. See the
individual commits for attribution and the adaptations required on Anna.

## Build

Set `CLANG_DIR` to the absolute path of Android's `clang-r416183b1`
directory (Clang 12.0.7). Put the kernel build tools, including `bc`,
on `PATH`. Run the following in Bash from the kernel source root:

```bash
export PATH="$CLANG_DIR/bin:$PATH"
args=(ARCH=arm64 LOCALVERSION= O=../out/anna-5.10.276
      CLANG_PREBUILTS_PATH="$CLANG_DIR/"
      CLANG_FLAGS="--target=aarch64-linux-gnu -fintegrated-as"
      HOSTCFLAGS_extract-cert.o=-DOPENSSL_ENGINE_STUBS)
make "${args[@]}" merge_kirin990_defconfig
make "${args[@]}" -j8
```

The defconfig is a single file; no external configuration fragments are
required. The host flag is for `extract-cert` on OpenSSL 3 systems.
The compressed kernel is `../out/anna-5.10.276/arch/arm64/boot/Image.gz`,
not a flashable boot image. Anna uses a v2 boot image and a separate
ramdisk partition. Retain the matching stock DTB, command line and
embedded ramdisk when replacing the kernel.
