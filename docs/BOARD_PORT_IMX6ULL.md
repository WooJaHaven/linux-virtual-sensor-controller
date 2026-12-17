# i.MX6ULL Pro 板级移植记录

本文记录虚拟工业传感器控制器在 100ask i.MX6ULL Pro 开发板上的移植和验证过程。

## 目标平台

- 开发板：100ask i.MX6ULL Pro，设备树模型
  `Freescale i.MX6 ULL 14x14 EVK Board`
- 内核：Linux 4.9.88，ARMv7
- 内核源码：
  `/home/book/100ask_imx6ull-sdk/Linux-4.9.88`
- 交叉编译器：
  `/home/book/100ask_imx6ull-sdk/ToolChain/gcc-linaro-6.2.1-2016.11-x86_64_arm-linux-gnueabihf`
- 板级 DTS：
  `arch/arm/boot/dts/100ask_imx6ull-14x14.dts`
- 板子启动 DTB：
  `/boot/100ask_imx6ull-14x14.dtb`
- 板端部署方式：ADB root shell

## Linux 4.9 兼容修改

驱动通过 `LINUX_VERSION_CODE` 条件编译同时支持 Linux 4.9 和
Linux 6.12，主要包括：

- `class_create()` 参数差异；
- `proc_ops` 与旧版 `file_operations`；
- `PDE_DATA()` / `pde_data()`；
- `platform_driver.remove` 返回类型；
- `__poll_t` / `unsigned int` 和 `EPOLL` / `POLL` 宏；
- `sysfs_emit()` / `scnprintf()`。

真实 6.12 实现在 `master` 分支，板级兼容在 `imx6ull-bsp` 分支完成并验证。

## 设备树节点

在 `arch/arm/boot/dts/100ask_imx6ull-14x14.dts` 末尾增加：

```dts
/ {
	virtual_sensor: virtual-sensor {
		compatible = "portfolio,virtual-industrial-sensor";
		sample-period-ms = <250>;
		status = "okay";
	};
};
```

仓库内的等价片段位于：

```text
dts/imx6ull/100ask_imx6ull-virtual-sensor.dtsi
```

重新编译 DTB：

```bash
export ARCH=arm
export CROSS_COMPILE=/home/book/100ask_imx6ull-sdk/ToolChain/gcc-linaro-6.2.1-2016.11-x86_64_arm-linux-gnueabihf/bin/arm-linux-gnueabihf-

make -C /home/book/100ask_imx6ull-sdk/Linux-4.9.88 dtbs -j"$(nproc)"
```

## 交叉编译

```bash
cd /home/book/projects/linux_visc
./scripts/build_arm_imx6ull.sh
```

脚本会编译：

- ARM 版 `driver/vsensor.ko`
- 静态链接的 `build/arm/driverctl`
- 静态链接的 `build/arm/test_*`

## ADB 部署

```bash
adb push driver/vsensor.ko /root/
adb push build/arm/driverctl /root/
adb push build/arm/test_basic /root/
adb push build/arm/test_ioctl /root/
adb push build/arm/test_poll /root/
adb push build/arm/test_errors /root/
adb push build/arm/test_concurrency /root/
adb push userspace/tests/test_sysfs.sh /root/

adb shell "chmod +x /root/driverctl /root/test_* /root/test_sysfs.sh"
```

备份并更新 DTB：

```bash
adb shell "cp /boot/100ask_imx6ull-14x14.dtb /boot/100ask_imx6ull-14x14.dtb.bak"

adb push arch/arm/boot/dts/100ask_imx6ull-14x14.dtb \
    /boot/100ask_imx6ull-14x14.dtb

adb shell sync
adb reboot
adb wait-for-device
```

## 板端验证结果

### 驱动加载和设备树匹配

```text
virtual_industrial_sensor virtual-sensor: virtual industrial sensor probed
```

设备节点和接口：

```text
/dev/visc0
/sys/class/virtual_industrial_sensor/visc0
/proc/virtual_sensor
/sys/kernel/debug/virtual_sensor/status
```

### 功能测试

以下测试均在 i.MX6ULL Linux 4.9.88 板子上通过：

```text
basic read: PASS sequence=1 temp=43293 vibration=261 status=0x1
ioctl ABI test: PASS
poll test: PASS
error-path test: PASS
concurrency test: PASS (8 readers)
sysfs test: PASS
```

### 平台解绑/重新绑定

阻塞读者在平台解绑时返回：

```text
read: No such device
```

重新绑定后 `/dev/visc0` 恢复，`driverctl status` 正常。解绑测试后的
dmesg 中没有 Oops、use-after-free 或 refcount 警告。

## 已知限制

- 当前仍使用虚拟传感器数据，没有接入真实 I2C 传感器；
- 板载 I2C 设备 `wm8960`、`sii902x`、`gt9xx` 不是传感器；
- 板子上 `/dev/visc0` 默认权限为 root 可访问，ADB 测试使用 root shell；
- 如需非 root 访问，可在板子上安装仓库中的 udev 规则；
- 该移植验证的是 BSP 内核兼容路径，不代表已经完成主线内核板级支持。
