# Kernel tree for Samsung SM-W2017 (veyronlte) — LineageOS 20

This is the Linux kernel source tree used to build LineageOS 20 for the
Samsung SM-W2017 (codename **veyronlte**), a Qualcomm MSM8996 based flip phone.

It is based on
[awesometic/android_kernel_samsung_msm8996](https://github.com/awesometic/android_kernel_samsung_msm8996)
(branch `lineage-20.0-caf`, Linux 3.18.140), with the device-specific work for
the W2017 applied on top.

## Contents of the W2017 port

The tree carries the DTS, defconfig and driver changes needed to bring up the
SM-W2017, including:

- Device tree sources for the veyronlte board (`arch/arm64/boot/dts/samsung/`).
- `arch/arm64/configs/veyronlte_w2017_defconfig`, the device defconfig.
- Driver fixes and additions: display panel (external + internal), touch,
  keypad, fingerprint (ET510), camera (companion sensors), Wi-Fi (bcmdhd4358),
  USB Type-C / MUIC, fuel gauge, cpufreq, NFC and related subsystems.

## Building

The kernel is a Linux 3.18 ARM64 kernel built with the standard kernel build
system:

```sh
make ARCH=arm64 veyronlte_w2017_defconfig
make ARCH=arm64 -j$(nproc)
```

A cross compiler targeting aarch64 is required, as usual for Android kernels.
The resulting image is `arch/arm64/boot/Image.gz-dtb`.

## License

This kernel is licensed under the GNU General Public License version 2
(GPL-2.0). See the `COPYING` file for the full license text.
