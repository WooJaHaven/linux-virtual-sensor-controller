# Linux 虚拟工业传感器控制器

一个面向 Linux 6.12 的虚拟工业传感器控制器驱动项目，已在
Ubuntu 24.04 x86_64 VMware 虚拟机和 Linux 6.12.0 内核上完成验证。

该驱动模拟一个工业传感器控制器，负责生成遥测数据、缓存样本、提供用户态控制接口，
并安全处理并发读取和设备卸载场景。

## 工程亮点

- Linux 6.12 外部内核模块（`vsensor.ko`）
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
- 用户态控制工具 `driverctl`
- 自动化用户态和驱动集成测试
- 可复现的 Makefile、构建脚本和 CI 工作流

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
 用户态 `driverctl` 和集成测试
```

## 内核接口

### 字符设备

```text
/dev/visc0
```

支持的文件操作：

```text
open        打开设备
release     关闭设备
read        读取样本
write       写入文本控制命令
poll        等待数据就绪
unlocked_ioctl 执行结构化控制命令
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
- 设备卸载时先设置 `disconnecting` 标志，唤醒阻塞读者，阻止继续操作，
  清理导出接口，最后在打开文件全部关闭后释放设备对象。

## 仓库结构

```text
driver/
  include/          用户态 ABI 和驱动内部头文件
  core/             核心逻辑、缓冲区、ioctl、sysfs、procfs、debugfs、遥测

userspace/
  driverctl/        用户态控制工具
  tests/            驱动集成测试和错误路径测试

scripts/            驱动、用户态和静态分析脚本
tests/scripts/      测试运行脚本
dts/                Device Tree 片段和绑定描述
docs/               架构和开发文档
.github/workflows/  持续集成工作流
```

## 环境要求

已验证的开发环境：

- Ubuntu 24.04 x86_64 VMware 虚拟机
- Linux 6.12.0
- GCC 13
- GNU make

常用编译依赖：

```bash
sudo apt-get update
sudo apt-get install -y \
  build-essential bc bison flex libssl-dev libelf-dev \
  libncurses-dev gawk wget xz-utils cpio zstd kmod
```

## 构建

### 构建内核模块

当虚拟机启动到 Linux 6.12.0 且已安装对应内核头文件时：

```bash
make driver
```

也可以指定内核源码目录：

```bash
make driver KDIR="$HOME/kernel/linux-6.12"
```

生成的模块位于：

```text
driver/vsensor.ko
```

查看模块元数据：

```bash
modinfo driver/vsensor.ko
```

### 构建用户态程序和测试

```bash
make userspace
```

生成的文件包括：

```text
userspace/driverctl/driverctl
build/tests/test_basic
build/tests/test_ioctl
build/tests/test_poll
build/tests/test_errors
build/tests/test_concurrency
```

## 运行与验证

加载模块：

```bash
sudo insmod driver/vsensor.ko
sudo chmod 666 /dev/visc0
```

检查内核日志和设备接口：

```bash
sudo dmesg | tail -20
ls -l /dev/visc0
ls -l /sys/class/virtual_industrial_sensor/visc0
cat /proc/virtual_sensor
```

运行完整测试套件：

```bash
bash tests/scripts/run_userspace_tests.sh
```

卸载模块：

```bash
sudo rmmod vsensor
```

## 用户态控制工具

基本用法：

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

测试套件包含：

- `test_basic`：阻塞读、样本范围和故障状态校验
- `test_ioctl`：ioctl ABI 配置和统计信息查询
- `test_poll`：无数据时的超时行为和启动遥测后的 `POLLIN` 就绪通知
- `test_errors`：非法周期、空缓冲区非阻塞读、短读取缓冲区、未知 ioctl、
  非法文本命令和合法文本命令
- `test_concurrency`：8 个并发阻塞读者，并检查 `sequence` 是否重复
- `test_sysfs.sh`：检查 sysfs 接口是否存在以及属性是否可读

可以单独运行测试并设置超时：

```bash
timeout 10s ./build/tests/test_concurrency
timeout 10s ./build/tests/test_errors
```

## 验证范围

当前已经完成本地验证的内容包括：

- Ubuntu 24.04 x86_64 VMware 虚拟机
- Linux 6.12.0
- 内核模块编译，`vermagic` 与运行内核一致
- 模块加载、卸载和平台设备 fallback probe
- 字符设备 read、write、poll 和 ioctl 路径
- sysfs、procfs 和 debugfs 接口
- 8 个并发读者测试
- 打开文件后平台解绑测试，未出现内核 warning

`dts/` 目录下提供了预期 Device Tree 绑定描述，但 Device Tree 运行时路径
尚未在 ARM 硬件上完成验证。

## 已知限制

- 传感器数据由 `get_random_bytes()` 生成，属于虚拟数据；
- 当前没有连接真实传感器、硬件中断控制器或 DMA 引擎；
- x86 VMware 环境使用驱动内置的 fallback platform device；
- Device Tree 路径尚未在 i.MX6ULL 上完成运行时验证；
- i.MX6ULL BSP 内核移植是后续计划中的兼容目标；
- sysfs 写入权限取决于当前运行用户，写入 sysfs 属性的测试需要相应权限；
- 本项目主要用于展示 Linux 驱动开发能力，不是生产级传感器采集驱动。

## 后续计划

- 将驱动移植到 i.MX6ULL Pro 的 BSP 内核
- 添加真实 Device Tree 节点并在板子上完成 probe 验证
- 交叉编译并部署 `vsensor.ko` 和 `driverctl`
- 在有硬件条件时增加真实 I2C 传感器后端
- 增加自动化生命周期和解绑压力测试
- 为纯逻辑辅助函数增加 KUnit 测试

## 项目来源与当前优化

本项目基于一个已有的 Linux 虚拟传感器控制器原型进行优化，原始基线的
作者信息保留在源码和项目元数据中。

当前仓库完成的优化包括：

- 将 debugfs 改为可选功能，避免 debugfs 不可用时 probe 失败
- 修复丢弃样本统计的锁不一致问题
- 修复多个阻塞读者竞争同一个样本的问题
- 增加基于引用计数的打开文件生命周期保护
- 为 procfs 和 debugfs 打开文件增加引用保护
- 平台解绑时安全唤醒并拒绝阻塞读者
- 将占位测试替换为真实的驱动测试
- 修复驱动和用户态构建、测试脚本
- 增加静态分析脚本和 CI 工作流
- 重写项目文档，使文档内容与实际实现一致

## 许可证

`driver/` 下的内核驱动源码使用 GPL-2.0 许可证；
用户态工具和测试使用 MIT 许可证。
具体请参考仓库根目录的 `LICENSE` 文件和源码中的 SPDX 标识。