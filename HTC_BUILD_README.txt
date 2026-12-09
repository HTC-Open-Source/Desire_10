defconfig file: a56djdugl_defconfig

Download:
========
Download the corresponding official android toolchain:

linux-x86:
git clone https://android.googlesource.com/platform/prebuilts/gcc/linux-x86/arm/arm-eabi-4.8

darwin-x86:
git clone https://android.googlesource.com/platform/prebuilts/gcc/darwin-x86/arm/arm-eabi-4.8

Build the kernel:
=================
set the following environment variables:

$ mkdir -p out
$ make ARCH=arm CROSS_COMPILE=<path-to-toolchain>/bin/arm-eabi- O=out a56djdugl_defconfig
$ make ARCH=arm CROSS_COMPILE=<path-to-toolchain>/bin/arm-eabi- O=out -j16

Output binary files:
====================
After the build process finishes, the kernel image will be located at out/arch/arm/boot/zImage-dtb


For additional information:
===========================
http://htcdev.com

