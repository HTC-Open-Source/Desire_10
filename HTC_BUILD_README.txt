defconfig file: a56dj_pro_dugl_defconfig (aarch64-linux-android-4.9)

Download
=========
Please get the toolchain first, we will use official android toolchain, version is aarch64-linux-android-4.9.
PATH: AOSP/prebuilts/gcc/linux-x86/aarch64/aarch64-linux-android-4.9

Build the kernel:
=================
set the following environment variables:

export TOP= [top of android AOSP code base]
export PATH=$TOP/prebuilts/gcc/linux-x86/aarch64/aarch64-linux-android-4.9/bin:$PATH (use corresponding aarch64-linux-android- bin path)
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-android-

make [the defconfig file for this device above]
make clean  (for subsequent builds)
make Image.gz-dtb O=. -j4    (in this example 4 is the number of processors of your build machine)

if build fail, please mark below Sentence:
diff --git a/Makefile b/Makefile
--- a/Makefile
+++ b/Makefile
@@ -961,7 +961,7 @@ PHONY += prepare archprepare prepare0 prepare1 prepare2 prepare3
 prepare3: include/config/kernel.release
 ifneq ($(KBUILD_SRC),)
        @$(kecho) '  Using $(srctree) as source for kernel'
-       $(Q)if [ -f $(srctree)/.config -o -d $(srctree)/include/config ]; then \
+#      $(Q)if [ -f $(srctree)/.config -o -d $(srctree)/include/config ]; then \
                echo >&2 "  $(srctree) is not clean, please run 'make mrproper'"; \
                echo >&2 "  in the '$(srctree)' directory.";\
                /bin/false; \

Output Binary Files:
====================
After the build process is finished, there should be a file named "Image.gz-dtb" found in arch/arm64/boot/
If you are building a rom with this kernel Image.gz-dtb, copy it into your build's output folder and rename it to "kernel".

You will also need the following kernel modules. These will eventually be installed into /system/lib/modules on the device.

kernel modules:
./driver/*.ko

If you have already built and installed a boot.img with root access you can also install the modules directly into the device using "adb remount" and "apb push [file] system/lib/modules/" for each file listed above. After installing files set permissions with "adb shell chmod 0644 system/lib/modules/*" and "adb reboot"

For additional information:
=========================== 
http://htcdev.com
