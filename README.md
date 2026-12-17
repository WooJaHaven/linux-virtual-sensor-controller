# Linux 虚拟工业传感器控制器

一个面向 Linux 6.12 和 Linux 4.9.88 的虚拟工业传感器控制器驱动项目。

项目已在以下两个环境完成编译、加载和自动化测试验证：

- Ubuntu 24.04 x86_64 VMware 虚拟机 + Linux 6.12.0
- 100ask i.MX6ULL Pro 开发板 + Linux 4.9.88

该驱动模拟一个工业传感器控制器，负责生成遥测数据、缓存样本、提供用户态控制接口，
并安全处理并发读取、平台解绑和设备卸载场景。

## 工程亮点

- Linux 6.12 外部内核模块（`vsensor.ko`）
- Linux 4.9.88 BSP 兼容路径
- Platform 驱动及 probe/remove 生命周期管理
- 字符设备 `/dev/visc0`
- 自定义 ioctl ABI，支持采样、配置、统计和复位
- 支持阻塞读和非阻塞读
- 支持 `poll()` 就绪通知
- 提供 sysfs 配置和状态接口
- 提供 procfs 和可选 debugfs 诊断接口
- 基于 delayed work 的周期性遥测
- 有界环形样本缓冲区
- 设备状态锁和样本缓冲区锁分离
- 使用引用计数保护已打开文件的设备生命周期
- 支持平台解绑期间安全唤醒阻塞读者
- 运行中修改采样周期可立即生效
- 用户态控制工具 `driverctl`
- 自动化功能测试、并发测试和生命周期测试
- udev 权限规则，加载模块后自动获得 `/dev/visc0` 访问权限
- i.MX6ULL Device Tree 节点和 ARM 交叉编译脚本
- 可复现的 Makefile、构建脚本、静态分析脚本和 CI 工作流

## 架构

```text
                 +---------------------------+
                 |       delayed_work        |
                 |       生成虚拟遥测数据     |
                 +-------------+-------------+
                               |
                               v
                    +--------------------+
                    |    环形样本缓冲区   |
                    |     容量 64 个样本  |
                    +----------+---------+
                               |
       +-----------------------+------------------------+
       |                       |                        |
       v                       v                        v
  /dev/visc0              sysfs/procfs            debugfs
  read / poll / ioctl     状态与配置              调试信息
       |
       v
 用户态 `driverctl` 和自动化测试
```

## 内核接口

### 字符设备

```text
/dev/visc0
```

支持的文件操作：

```text
open             打开设备
release          关闭设备
read             读取样本
write            写入文本控制命令
poll             等待数据就绪
unlocked_ioctl   执行结构化控制命令
```

### ioctl ABI

ABI 定义位于：

```text
driver/include/virtual_sensor_uapi.h
```

| 命令 | 作用 |
|---|---|
| `VISC_IOC_GET_SAMPLE` | 获取最新样本 |
| `VISC_IOC_GET_STATS` | 获取生成、读取、丢弃和故障统计 |
| `VISC_IOC_GET_CONFIG` | 获取采样周期和启停状态 |
| `VISC_IOC_SET_CONFIG` | 设置采样周期并启动或停止遥测 |
| `VISC_IOC_START` | 启动遥测 |
| `VISC_IOC_STOP` | 停止遥测 |
| `VISC_IOC_RESET` | 停止遥测、清空缓冲区并复位统计 |

### 文本控制接口

向 `/dev/visc0` 写入以下字符串可以控制驱动：

```text
start       启动遥测
stop        停止遥测
reset       停止遥测并清空状态
```

### sysfs

```text
/sys/class/virtual_industrial_sensor/visc0/enabled
/sys/class/virtual_industrial_sensor/visc0/period_ms
/sys/class/virtual_industrial_sensor/visc0/sequence
```

### procfs 和 debugfs

```text
/proc/virtual_sensor
/sys/kernel/debug/virtual_sensor/status
```

debugfs 是可选功能。如果内核没有启用 debugfs 或 debugfs 初始化失败，
驱动仍然可以正常 probe 和工作。

## 并发与生命周期设计

- `state_lock` 保护配置、最新样本和统计信息；
- `buffer.lock` 保护环形样本缓冲区；
- 多个阻塞读者被唤醒后，会重新检查并尝试读取样本，避免其他读者先取走数据时
  错误返回 `-EAGAIN`；
- 字符设备、procfs 和 debugfs 打开的文件都会持有设备对象的 `kref` 引用；
- 设备卸载时先设置 `disconnecting` 标志，再停止遥测并唤醒阻塞读者；
- 正在解绑的设备会拒绝新的 open、ioctl 和 sysfs 写入；
- 设备对象只在平台引用和所有打开文件引用全部释放后才会被 `kfree()`。

## Linux 4.9 兼容层

为了在 i.MX6ULL Pro 的 Linux 4.9.88 BSP 内核上运行，驱动通过
`LINUX_VERSION_CODE` 条件编译兼容新旧内核 API：

- `class_create()` 参数差异；
- `proc_ops` 和旧版 `file_operations`；
- `PDE_DATA()` / `pde_data()`；
- `platform_driver.remove` 返回类型；
- `__poll_t` / `unsigned int` 以及 `EPOLL` / `POLL` 宏；
- `sysfs_emit()` / `scnprintf()`。

## 仓库结构

```text
driver/
  include/          用户态 ABI 和驱动内部头文件
  core/             核心逻辑、缓冲区、ioctl、sysfs、procfs、debugfs、遥测

userspace/
  driverctl/        用户态控制工具
  tests/            驱动集成测试、错误路径测试和并发测试

scripts/            驱动、用户态、udev 安装和静态分析脚本
tests/scripts/      测试运行脚本和生命周期测试脚本
udev/               开发环境使用的 udev 设备权限规则
dts/
  imx6ull/          i.MX6ULL 板级 Device Tree 节点片段
docs/
  BOARD_PORT_IMX6ULL.md  i.MX6ULL 板级移植和验证记录
.github/workflows/  持续集成工作流
```

## 环境要求

已验证的开发环境：

| 环境 | 内核 | 工具链 |
|---|---|---|
| Ubuntu 24.04 x86_64 VMware | Linux 6.12.0 | GCC 13 |
| 100ask i.MX6ULL Pro | Linux 4.9.88 ARMv7 | GCC Linaro 6.2.1 |

x86 虚拟机编译依赖：

```bash
sudo apt-get update
sudo apt-get install -y \
  build-essential bc bison flex libssl-dev libelf-dev \
  libncurses-dev gawk wget xz-utils cpio zstd kmod
```

可选静态分析工具：

```bash
sudo apt-get install -y sparse cppcheck
```

i.MX6ULL 交叉编译默认使用 100ask SDK 中的工具链，脚本支持通过环境变量覆盖
`KDIR` 和 `CROSS_COMPILE`。

## 构建

### 构建 Linux 6.12 虚拟机版本

```bash
make driver
```

也可以指定内核源码目录：

```bash
make driver KDIR="$HOME/kernel/linux-6.12"
```

构建用户态程序和测试：

```bash
make userspace
```

### 交叉编译 i.MX6ULL 版本

在旧 100ask 虚拟机中执行：

```bash
cd /home/book/projects/linux_visc
./scripts/build_arm_imx6ull.sh
```

脚本会生成：

```text
driver/vsensor.ko
build/arm/driverctl
build/arm/test_basic
build/arm/test_ioctl
build/arm/test_poll
build/arm/test_errors
build/arm/test_concurrency
```

### 静态分析

```bash
make static
```

或：

```bash
./scripts/static_analysis.sh
```

内核风格检查：

```bash
~/kernel/linux-6.12/scripts/checkpatch.pl --no-tree -f \
    driver/core/*.c driver/include/*.h
```

多内核兼容分支会产生预期内的 `LINUX_VERSION_CODE` 警告，但没有 error。

## 运行与验证

### Linux 6.12 VMware 环境

安装 udev 权限规则：

```bash
bash scripts/install_udev_rule.sh
```

加载模块：

```bash
sudo modprobe -r vsensor 2>/dev/null || true
sudo insmod driver/vsensor.ko
sleep 0.5

ls -l /dev/visc0
cat /proc/virtual_sensor
sudo cat /sys/kernel/debug/virtual_sensor/status
```

运行完整测试：

```bash
bash tests/scripts/run_userspace_tests.sh
```

运行生命周期测试：

```bash
make lifecycle
```

卸载模块：

```bash
sudo rmmod vsensor
```

### i.MX6ULL Pro 环境

板级 DTS 节点位于：

```text
dts/imx6ull/100ask_imx6ull-virtual-sensor.dtsi
```

编译 DTB 后，通过 ADB 部署：

```bash
adb push driver/vsensor.ko /root/
adb push build/arm/driverctl /root/
adb push build/arm/test_basic /root/
adb push build/arm/test_ioctl /root/
adb push build/arm/test_poll /root/
adb push build/arm/test_errors /root/
adb push build/arm/test_concurrency /root/

adb shell "chmod +x /root/driverctl /root/test_*"
```

更新 DTB：

```bash
adb shell "cp /boot/100ask_imx6ull-14x14.dtb /boot/100ask_imx6ull-14x14.dtb.bak"

adb push arch/arm/boot/dts/100ask_imx6ull-14x14.dtb \
    /boot/100ask_imx6ull-14x14.dtb

adb shell sync
adb reboot
adb wait-for-device
```

加载模块并验证：

```bash
adb shell "insmod /root/vsensor.ko"
adb shell "dmesg | tail -20"
adb shell "ls -l /dev/visc0"
adb shell "cat /proc/virtual_sensor"
adb shell "cat /sys/kernel/debug/virtual_sensor/status"
```

更详细的板级说明见：

```text
docs/BOARD_PORT_IMX6ULL.md
```

## 用户态控制工具

```bash
./userspace/driverctl/driverctl status
./userspace/driverctl/driverctl start
sleep 1
./userspace/driverctl/driverctl status
./userspace/driverctl/driverctl stream 3
./userspace/driverctl/driverctl stop
./userspace/driverctl/driverctl reset
./userspace/driverctl/driverctl period 100
```

## 测试覆盖

- `test_basic`：阻塞读、样本范围和故障状态校验
- `test_ioctl`：ioctl 状态转换、周期修改和 reset 语义
- `test_poll`：超时行为和 `POLLIN` 就绪通知
- `test_errors`：非法周期、空读、短读取缓冲区、未知 ioctl 和文本命令
- `test_concurrency`：8 个并发阻塞读者和 sequence 去重
- `test_sysfs.sh`：sysfs 读、写和 sequence 增长
- `run_lifecycle_test.sh`：阻塞读者、procfs/debugfs 打开文件、平台解绑/重新绑定

Linux 6.12 x86 虚拟机和 i.MX6ULL Linux 4.9.88 板子上均已完成上述功能测试
和生命周期验证。

## 已知限制

- 传感器数据由 `get_random_bytes()` 生成，属于虚拟数据；
- 没有连接真实传感器、硬件中断控制器或 DMA 引擎；
- i.MX6ULL 板载 I2C 设备 `wm8960`、`sii902x`、`gt9xx` 不是传感器；
- i.MX6ULL 移植目标为厂商 BSP Linux 4.9.88，不是主线内核；
- 板端默认 `/dev/visc0` 为 root 权限，ADB 验证使用 root shell；
- udev 规则使用 `MODE="0666"`，仅适用于开发与演示环境；
- 本项目用于展示 Linux 驱动开发能力，不是生产级传感器采集驱动。

## 后续计划

- 外接真实 I2C/SPI 传感器并增加硬件数据源后端
- 为纯逻辑辅助函数增加 KUnit 测试
- 增加故障注入和长时间压力测试
- 评估主线 Linux 内核下的 i.MX6ULL 板级支持

## 项目来源与当前优化

本项目基于一个已有的 Linux 虚拟传感器控制器原型进行优化，原始基线的
作者信息保留在源码和项目元数据中。

当前仓库完成的优化包括：

- 将 debugfs 改为可选功能
- 修复统计锁不一致和阻塞读竞态
- 增加引用计数、解绑唤醒和安全卸载处理
- 修复遥测启动和平台解绑之间的竞态
- 实现运行中修改周期和幂等启动
- 将占位测试替换为真实测试
- 增加 ioctl、sysfs、并发和生命周期自动化测试
- 增加 udev 权限规则和 ARM 交叉编译脚本
- 增加 Linux 4.9.88 兼容层和 i.MX6ULL DTS 节点
- 完成 i.MX6ULL Pro 真实板级编译、ADB 部署和功能验证
- 增加静态分析脚本、CI 工作流和完整中文文档

## 许可证

`driver/` 下的内核驱动源码使用 GPL-2.0 许可证；
用户态工具和测试使用 MIT 许可证。
具体请参考仓库根目录的 `LICENSE` 文件和源码中的 SPDX 标识。