# Dynamic Interconnection - 动态互连存储系统

## 项目简介

Dynamic Interconnection 是一个动态互连存储系统的性能测试与评估框架。该项目实现了多设备环境下的智能IO路径选择机制，支持本地设备、远程NVMe-oF设备、RPC设备等多种存储设备类型，并通过分类器（Classifier）实现动态路径选择，以优化IO性能。

## 项目结构

```
dynamic_interconnection/
├── src/                    # 核心源代码
│   ├── device/            # 设备抽象层
│   │   ├── local_device.*      # 本地设备实现
│   │   ├── nof_device.*        # NVMe-oF设备实现
│   │   ├── rpc_device.*        # RPC远程设备实现
│   │   └── device_factory.*    # 设备工厂模式
│   ├── classifier/        # 路径选择分类器
│   │   ├── decision_tree.*     # 决策树分类器
│   │   ├── sequential_classifier.*  # 序列分类器
│   │   └── ai_classifier.*     # AI分类器
│   ├── io_generator/      # IO负载生成器
│   ├── config/            # 配置管理
│   ├── common/            # 公共工具
│   └── performance_test.cc # 性能测试主程序
├── scripts/               # 监控脚本
│   └── Monitor.py         # 设备性能监控工具
├── data_analysis/         # 数据分析与可视化
│   ├── result_analysis.py # 结果分析脚本
│   ├── drawer.py          # 图表绘制工具
│   ├── data/              # 测试数据
│   └── result/            # 分析结果图表
├── config/                # 配置文件
│   ├── default_device.json      # 默认设备配置
│   ├── dynamic_selection.json   # 动态选择配置
│   └── multi_path.json          # 多路径配置
└── CMakeLists.txt         # CMake构建配置
```

## 核心功能

### 1. 多设备支持

- **本地设备（Local Device）**：直接访问本地块设备（如 `/dev/nvme0n1`, `/dev/sda`）
- **NVMe-oF设备（NoF Device）**：通过NVMe over Fabrics协议访问远程NVMe设备
- **RPC设备（RPC Device）**：通过RPC协议访问远程存储设备，支持RDMA加速

### 2. 动态路径选择

系统通过分类器（Classifier）实现智能IO路径选择：

- **决策树分类器（Decision Tree）**：基于决策树算法选择最优设备
- **序列分类器（Sequential Classifier）**：基于序列模式选择设备
- **AI分类器（AI Classifier）**：基于机器学习算法进行设备选择

### 3. IO负载生成

支持多种IO负载模式：

- **随机IO**：随机访问模式
- **热点IO**：集中访问特定区域
- **不同IO大小**：支持4KB、128KB等多种IO大小
- **读写混合**：可配置读写比例
- **优先级控制**：支持高优先级IO

### 4. 性能监控

- **实时监控**：通过 `Monitor.py` 脚本实时监控设备性能
- **多设备监控**：同时监控本地设备、远程设备和NVMe-oF设备
- **性能指标**：监控读写速率、设备利用率等关键指标

### 5. 数据分析与可视化

- **性能分析**：分析测试结果，提取关键性能指标
- **图表生成**：自动生成性能对比图表（PDF格式）
- **多维度对比**：支持按工作负载、设备类型等维度进行对比分析

## 技术栈

- **编程语言**：C++17, Python 3
- **构建系统**：CMake
- **依赖库**：
  - SPDK (Storage Performance Development Kit)
  - brpc (百度RPC框架)
  - glog, gflags (Google日志和参数解析)
  - Protobuf (数据序列化)
  - DPDK (数据平面开发工具包)
  - matplotlib (Python数据可视化)

## 编译与运行

### 环境要求

- CMake 3.10+
- C++17 编译器
- SPDK 开发库
- brpc, glog, gflags, protobuf 等依赖库
- Python 3 (用于监控和数据分析)

### 编译步骤

```bash
mkdir build && cd build
cmake ..
make
```

编译完成后会生成两个可执行文件：
- `performance_test`：性能测试主程序
- `rpc_server`：RPC设备服务器

### 运行性能测试

```bash
./performance_test <workload配置文件> <device配置文件>
```

示例：
```bash
./performance_test ../config/dynamic_selection.json ../config/default_device.json
```

### 运行监控脚本

```bash
cd ../scripts
python Monitor.py [--nof] [--perf-output <输出文件>] [--monitor-output <监控文件>]
```

参数说明：
- `--nof`：启用NVMe-oF设备监控
- `--perf-output`：性能测试输出文件路径（默认：performance.log）
- `--monitor-output`：设备监控输出文件路径（默认：monitor.log）

### 数据分析

```bash
cd ../data_analysis
python result_analysis.py
```

分析结果将保存在 `result/` 目录下，生成PDF格式的性能对比图表。

## 配置文件说明

### 设备配置文件（device_config.json）

```json
{
  "devices": [
    {
      "name": "dev-a",
      "type": "local",
      "size": 107374182400,
      "path": "/dev/nvme0n1"
    },
    {
      "name": "dev-b",
      "type": "nof",
      "size": 107374182400,
      "path": "/dev/nvme1n1",
      "addr": "trtype:rdma adrfam:IPv4 traddr:10.10.10.4 trsvcid:4420 subnqn:nqn.2024-12.io.spdk:0"
    }
  ]
}
```

### 工作负载配置文件（workload_config.json）

**动态选择模式**：
```json
{
  "workloads": [
    {
      "name": "workloada",
      "type": "dynamic",
      "threads": 1,
      "rw": "write",
      "size": 4096,
      "hotspot": false,
      "priority": 0,
      "time": 300
    }
  ]
}
```

**固定路径模式**：
```json
{
  "workloads": [
    {
      "name": "workloada",
      "type": "fixed",
      "threads": 1,
      "rw": "write",
      "size": 4096,
      "devices": [
        {"time": 120, "name": "dev-a"},
        {"time": 120, "name": "dev-b"}
      ]
    }
  ]
}
```

## 测试场景

项目支持两种主要测试场景：

1. **动态选择测试（dynamic）**：使用分类器动态选择IO路径
2. **多路径测试（multi）**：固定路径分配，用于对比分析

## 输出结果

- **性能日志**：`performance_*.log` - 记录IOPS、带宽等性能指标
- **监控日志**：`monitor_*.log` - 记录设备实时监控数据
- **分析图表**：`result/*/workload.pdf` 和 `result/*/device.pdf` - 性能对比图表

## 项目特点

1. **模块化设计**：设备、分类器、IO生成器等模块解耦，易于扩展
2. **多设备支持**：统一接口支持多种存储设备类型
3. **智能路径选择**：多种分类器算法实现动态路径优化
4. **完整监控体系**：从性能测试到数据分析的完整工具链
5. **灵活配置**：通过JSON配置文件灵活控制测试参数

## 开发状态

本项目为毕业设计中期测试项目，主要用于验证动态互连存储系统的设计理念和性能表现。

## 许可证

[待补充]

## 联系方式

[待补充]
