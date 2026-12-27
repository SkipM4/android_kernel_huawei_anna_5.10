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
directory (Clang 12.0.7). Put the kernel build tools, including `bc` and `patch`,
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

The single Anna defconfig selects the built-in driver, the non-GKI
`CONFIG_KSU_MANUAL_HOOK` interface and the exported headers needed by the
preinit runner. No external configuration fragments are required. The host
flag is for `extract-cert` on OpenSSL 3 systems.

With HHEE enabled, `drivers/bakasu/Kbuild` applies `tracker.patch` to a
generated copy of the package tracker in the output directory. Scans run
with the caller's original permissions. Changing credentials during the
package list rename triggered Huawei's integrity check and terminated
`system_server` just after boot completion. The submodule stays unchanged.

With HKIP SELinux protection enabled, the same build step applies
`sepolicy.patch` and `rules.patch` in the output directory. New type data
uses the policy pool. The driver write-protects new allocations before
publishing a policy and also restores protection on error paths.

The compressed kernel is `../out/anna-5.10.276-bakasu/arch/arm64/boot/Image.gz`,
not a flashable boot image. Anna uses a v2 boot image and a separate
ramdisk partition. Retain the matching stock DTB, command line and
embedded ramdisk when replacing the kernel.

## HKIP memory budget

The stock policy uses about 5.93 MiB. BakaSU creates both a backup and
a working copy during startup. HKIP does not reclaim individual allocations
when the original policy is retired. With the old 8 MiB limit the first
copy failed with `-ENOMEM`: the manager could see the driver, but its
service could not enter the `ksu` domain and the app list timed out.

Anna now uses a 24 MiB SELinux pool within a 28 MiB PRMEM budget (14
physical chunks of 2 MiB). This reserves 20 MiB more physical memory than
before. After startup the protected policy pool held about 19.15 MiB on
both boots. The remaining 4.85 MiB cannot hold another full copy. The
existing capacity check rejects further full-policy copies with `-ENOMEM`;
this configuration does not support repeated live policy replacement.

## Validation scope

**Android boots with the separate Magisk 28102 ramdisk.** The `5.10.276`
kernel with BakaSU `177b0144` built with both modules and retained all
baseline symbol CRCs. Only `boot` was flashed. Both partitions matched
their expected images on readback. SELinux remained enforcing and the
HKIP policy pool was write-protected.

The `v1.0.0` manager (35341) displayed the driver version and loaded
selectable app rows on the Superuser page. Its child shells entered
`u:r:ksu:s0` while the manager remained in its app domain. The installed
`ksud` matched the manager's ARM64 binary. After a normal reboot, `ksud`
reported boot completion and the app list loaded again. Neither run
reproduced the 30-second service timeout. No third-party root grant was
tested. SUSFS was not enabled.

The package and window services stayed available. The earlier xreclaimer
stall stopped after removing the recursive write lock in `exit_mmap()`.
An early `init` child still received SIGSEGV on both boots. PID 1 survived
and a `vendor_init` process was running. The cause remains undetermined.

The earlier tracepoint configuration redirected PID 1's `faccessat` from
syscall 48 to 42, returning `ENOSYS` and causing `magiskinit` to exit.
Enabling kprobes did not fix it. The non-GKI interface avoids that path.
After failed trials, restoring the known-good non-BakaSU `5.10.276` boot
image alone recovered the device. An unmodified ramdisk was not tested.
