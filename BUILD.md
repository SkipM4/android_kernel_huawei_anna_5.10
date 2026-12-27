# Building the Huawei P40 kernel

This branch targets the Huawei P40 ANA-AN00 (Anna, Kirin 990). It combines
Huawei's HarmonyOS 3.0.0 Linux 5.10.43 source release with Android common
`android12-5.10` at `1a83dacb829f`, including Linux stable `v5.10.276`.
The initial Android common join at `955f917251d8` is a reference point,
not a claim that the vendor snapshot was built from that exact commit.

The TEE client and related firmware interface changes use the Huawei
ALN-AL00 HarmonyOS 4.2 Linux 5.10.43 release as a reference. See the
individual commits for attribution and the adaptations required on Anna.

## BakaSU checkout

On `bakasu`, initialize the pinned [BakaSU](https://github.com/Baka-SU/BakaSU)
submodule before configuring the kernel. Run from the kernel repository root:

```bash
git submodule update --init --checkout -- BakaSU
git -C BakaSU rev-parse --is-shallow-repository  # false
git -C BakaSU rev-list --count HEAD              # 4654 at 177b0144
```

A source archive does not contain the submodule history. If the submodule
is shallow, run `git -C BakaSU fetch --unshallow --tags`. Do not use
`submodule update --remote` for a reproducible build.

The driver, manager and `ksud` derive the version code from **BakaSU's**
commit count, not this kernel's. At the pinned revision the driver reports
`v1.0.0-177b0144` and code `35354` (`30700 + 4654`). The kernel embeds the
preinit runner, not `ksud`. The manager packages `ksud` separately. Use the
same submodule revision for matching version codes; display names can differ.

## Build

Set `CLANG_DIR` to the absolute path of Android's `clang-r416183b1`
directory (Clang 12.0.7). Put the kernel build tools, including `bc`,
on `PATH`. Run the following in Bash from the kernel source root:

```bash
export PATH="$CLANG_DIR/bin:$PATH"
args=(ARCH=arm64 LOCALVERSION= O=../out/anna-5.10.276-bakasu
      CLANG_PREBUILTS_PATH="$CLANG_DIR/"
      CLANG_FLAGS="--target=aarch64-linux-gnu -fintegrated-as"
      HOSTCFLAGS_extract-cert.o=-DOPENSSL_ENGINE_STUBS)
make "${args[@]}" merge_kirin990_defconfig
make "${args[@]}" -j8
```

The single Anna defconfig selects the built-in driver, tracepoint hooks
and the exported headers needed by the preinit runner. No external
configuration fragments are required. The host flag is for `extract-cert`
on OpenSSL 3 systems.

The compressed kernel is `../out/anna-5.10.276-bakasu/arch/arm64/boot/Image.gz`,
not a flashable boot image. Anna uses a v2 boot image and a separate
ramdisk partition. Retain the matching stock DTB, command line and
embedded ramdisk when replacing the kernel.

## Validation scope

**Boot failed with the separate Magisk 28102 ramdisk.** With the release
manager `v1.0.0` (35341) installed, the kernel reached `/init`, but
`magiskinit` reported `ENOSYS` on several file operations. PID 1 exited
with status 1, triggering a kernel panic before Android started. Restoring
the previous non-BakaSU `5.10.276` boot image alone restored normal startup.
Both partitions matched their pre-test contents after rollback.

The reboot kprobe also failed to register: the Anna defconfig disables
`CONFIG_KPROBES`. This explains that registration error, not necessarily
the later `ENOSYS` errors. Identify the first failing file operation before
retesting. A stock, unmodified ramdisk has not been tested with this build.

The `5.10.276` build with BakaSU `177b0144` passed kernel and module builds.
The linked version fields and embedded ARM64 runner were checked in the
compressed image. SELinux and HKIP policy protection remain enabled. The
adapter in `drivers/bakasu/` keeps the three policy type arrays in Huawei's
SELinux pool when they grow. Policy updates within that fixed-size pool
and version reporting in the Android app remain unverified.
