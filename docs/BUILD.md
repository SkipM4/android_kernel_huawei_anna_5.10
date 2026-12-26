# Building the Huawei P40 kernel

The vendor baseline is Huawei's HarmonyOS 3.0.0 source release for the
ANA-AN00 (Anna, Kirin 990), based on Linux 5.10.43. The TEE client and
related firmware interface changes use Huawei's ALN-AL00 HarmonyOS 4.2
Linux 5.10.43 release as a reference. See the individual commits for
source attribution and the adaptations required on Anna.

Set `CLANG_DIR` to the absolute path of Android's `clang-r416183b1`
directory (Clang 12.0.7). Put the kernel build tools, including `bc`,
on `PATH`. Run the following in Bash from the kernel source root:

```bash
export PATH="$CLANG_DIR/bin:$PATH"
args=(ARCH=arm64 LOCALVERSION= O=../out/anna-5.10.43
      CLANG_PREBUILTS_PATH="$CLANG_DIR/"
      CLANG_FLAGS="--target=aarch64-linux-gnu"
      HOSTCFLAGS_extract-cert.o=-DOPENSSL_ENGINE_STUBS)
make "${args[@]}" merge_kirin990_defconfig
make "${args[@]}" -j8
```

The defconfig is a single file; no external configuration fragments are
required. The host flag is for `extract-cert` on OpenSSL 3 systems.
The compressed kernel is `../out/anna-5.10.43/arch/arm64/boot/Image.gz`,
not a flashable boot image.
