# Dynamic Interconnection 项目：NoF 与 RPC 设备架构详解

## 一、项目概述

本项目（Dynamic Interconnection）是一个支持**多种 I/O 路径**的块设备性能测试框架，核心目标是抽象出统一的 `Device` 接口，并在此基础上支持三种不同的设备类型：本地块设备（`local`）、NVMe over Fabrics 远端设备（`nof`）以及 RPC 远端设备（`rpc`）。通过配置文件驱动，项目能够灵活地在不同存储介质和传输方式之间切换，同时对上层业务代码保持统一的调用方式。

项目基于 **C++17** 开发，主要依赖以下第三方库：

- **SPDK**（Storage Performance Development Kit）：用于 NoF 设备的 NVMe-oF 协议实现和 DMA 内存管理。
- **brpc**（Baidu RPC）：用于 RPC 设备的远程过程调用，同时支持 TCP 和 RDMA 两种传输模式。
- **protobuf**：brpc 的序列化协议，用于定义 RPC 接口（`device_test.proto`）。
- **DPDK**（Data Plane Development Kit）：SPDK 的底层依赖，提供大页内存分配、CPU 亲和性管理等基础设施。
- **boost::lockfree**：用于无锁 I/O 环形队列。

---

## 二、整体架构

### 2.1 类层次结构

项目采用**面向对象**的设计，通过抽象基类 `Device` 统一封装所有设备类型的行为。类继承关系如下：

```
Device (抽象基类, device.h)
├── LocalDevice  (local_device.h / local_device.cc)
├── NoFDevice    (nof_device.h / nof_device.cc)
└── RPCDevice    (rpc_device.h / rpc_device.cc)
```

每个子类只需实现三个纯虚接口：

| 接口 | 含义 |
|------|------|
| `bool open()` | 初始化并打开设备 |
| `void close()` | 关闭设备连接 |
| `bool do_io(Object* object)` | 执行一次 I/O 操作 |

### 2.2 设备工厂模式

`DeviceFactory`（`device_factory.cc`）负责根据配置文件的 `type` 字段动态创建对应的设备实例：

```cpp
if(single_device_config.type == "local") {
  device = new LocalDevice(single_device_config);
} else if(single_device_config.type == "nof") {
  device = new NoFDevice(single_device_config);
} else if(single_device_config.type == "rpc") {
  device = new RPCDevice(single_device_config);
}
```

这种工厂模式使得新增设备类型无需修改已有代码，只需扩展 `DeviceFactory` 即可。

### 2.3 Object 核心数据对象

`Object`（`object.h`）是所有 I/O 操作的核心数据载体，包含以下字段：

| 字段 | 类型 | 说明 |
|------|------|------|
| `oid` | `uint64_t` | 对象 ID |
| `size` | `size_t` | 对象大小，默认 4096 字节 |
| `opcode` | `OpCode` | 读写操作类型（Write/Read） |
| `priority` | `uint32_t` | I/O 优先级 |
| `buffer` | `void*` | I/O 数据缓冲区 |
| `device_name` | `std::string` | 目标设备名称（用于动态路径选择） |

---

## 三、SingleDeviceConfig 配置结构

`SingleDeviceConfig`（`device_config.h`）定义了每种设备的通用配置参数：

| 字段 | 类型 | 说明 |
|------|------|------|
| `name` | `std::string` | 设备名称 |
| `type` | `std::string` | 设备类型：`local` / `nof` / `rpc` |
| `path` | `std::string` | 设备路径或标识 |
| `size` | `uint64_t` | 设备总大小（用于 LBA 回绕） |
| `addr` | `std::string` | 远端地址 |
| `use_rdma` | `bool` | RPC 设备是否使用 RDMA |
| `traddr` | `std::string` | NVMe-oF 目标 IP |
| `trsvcid` | `std::string` | NVMe-oF 目标端口 |
| `subsysnqn` | `std::string` | NVMe-oF Subsystem NQN |
| `hostnqn` | `std::string` | 本地主机 NQN（可自动生成） |

配置文件示例（`config/test_device.json`）：

```json
{
  "devices": [
    {
      "name": "dev-a",
      "type": "local",
      "size": 107374182400,
      "path": "/dev/nvme1n1"
    },
    {
      "name": "dev-b",
      "type": "local",
      "size": 107374182400,
      "path": "/dev/nvme2n1"
    }
  ]
}
```

---

## 四、NoFDevice：NVMe over Fabrics 设备

### 4.1 概述

`NoFDevice` 是本项目中**功能最复杂**的设备类型，它通过 SPDK 提供的 NVMe-oF initiator 实现，直接与远端的 NVMe-oF Target 建立连接，并通过 RDMA（或 TCP）网络进行块设备 I/O 操作。

### 4.2 核心数据结构

**NoFConn（连接上下文）**

```cpp
struct NoFConn {
  spdk_nvme_transport_id trid_;       // NVMe-oF 传输 ID（地址、端口、传输类型）
  spdk_nvme_ctrlr* ctrlr_ = nullptr;   // NVMe 控制器句柄
  std::vector<spdk_nvme_qpair*> qpairs_; // I/O 队列对列表
  spdk_nvme_ns* ns_ = nullptr;          // NVMe Namespace 句柄
  spdk_nvme_probe_ctx* probe_ctx_ = nullptr; // NVMe 发现上下文
  spdk_nvme_poll_group* poll_group_ = nullptr; // 轮询组（管理多个 qpair）
  uint16_t num_qpair_        = 0;       // qpair 数量
  uint16_t qpair_cur_        = 0;       // 当前使用的 qpair 索引
  uint64_t ns_size_          = 0;       // Namespace 总大小（字节）
  uint64_t ns_block_num_     = 0;       // LBA 块数量
  uint32_t ns_block_size_    = 0;       // LBA 块大小（通常 512 或 4096）
  uint32_t max_xfer_size_    = 0;       // 最大单次传输大小
};
```

**NoFOp（I/O 操作描述符）**

```cpp
struct NoFOp {
  uint64_t offset_;     // 逻辑块地址（LBA）偏移
  uint32_t len_;        // 数据长度
  void* buffer_;        // DMA 缓冲区地址
  std::atomic<bool> is_finished{false}; // 完成标志

  void cb() { is_finished = true; }     // 完成回调
};
```

### 4.3 open() 启动流程

`open()` 方法完成了整个 NoF 设备的初始化，流程如下：

#### 4.3.1 SPDK 环境初始化（独立线程）

```cpp
dpdk_init_thread_ = std::thread { [this](std::promise<int>&& env_ret_p){
  spdk_env_opts env_opt;
  spdk_env_opts_init(&env_opt);
  spdk_env_init(&env_opt);       // 初始化 DPDK 环境
  spdk_unaffinitize_thread();    // 解除线程与 CPU 的绑定
  // ...
  dpdk_thread_condv_.wait(lock, [this]() { return env_exit_; }); // 等待退出信号
  spdk_env_fini();               // 清理 DPDK 环境
}, std::move(env_ret_promise) };
```

关键点：
- **独立线程**：DPDK/SPDK 的初始化在一个专用线程中进行，以避免阻塞主线程。
- **大页内存**：需要 root 权限并预先分配大页内存（HugePages），这是 DPDK 高性能的基础。
- **线程亲和性**：`spdk_unaffinitize_thread()` 将线程从特定 CPU 核解除亲和，使 SPDK 可以自由调度。
- **跨线程通信**：通过 `std::promise/std::future` 机制将初始化结果传递回主线程。

#### 4.3.2 连接初始化（init_connections）

```cpp
int NoFDevice::init_connections()
{
  // 解析传输 ID（如 "TCP://192.168.1.100::4420"）
  spdk_nvme_transport_id_parse(&trid, addr.c_str());

  // 创建 NVMe 轮询组
  conn->poll_group_ = spdk_nvme_poll_group_create(this, nullptr);

  // 发现并连接 NVMe-oF Target
  spdk_nvme_probe(&trid, conn, nvme_probe_cb, nvme_attach_cb, nullptr);

  attach_controller(conn);
}
```

关键回调：
- `nvme_probe_cb`：在发现每个设备时被调用，返回 `true` 表示接受该设备。
- `nvme_attach_cb`：在控制器连接成功时被调用，保存 `spdk_nvme_ctrlr*` 句柄。

#### 4.3.3 控制器配置（attach_controller）

```cpp
void NoFDevice::attach_controller(NoFConn* conn)
{
  conn->ns_ = spdk_nvme_ctrlr_get_ns(conn->ctrlr_, 1); // 获取第一个 Namespace

  // 获取 Namespace 元信息
  conn->ns_size_       = spdk_nvme_ns_get_size(conn->ns_);
  conn->ns_block_num_  = spdk_nvme_ns_get_num_sectors(conn->ns_);
  conn->ns_block_size_ = spdk_nvme_ns_get_sector_size(conn->ns_);
  conn->max_xfer_size_ = spdk_nvme_ctrlr_get_max_xfer_size(conn->ctrlr_);

  // 配置 I/O Qpair 参数
  spdk_nvme_io_qpair_opts qpair_opts;
  qpair_opts.create_only = true;    // 仅创建，不立即连接
  qpair_opts.async_mode = true;      // 异步模式
  qpair_opts.io_queue_size = qpair_opts.io_queue_size;
  qpair_opts.io_queue_requests = 32768; // 每个 qpair 的请求槽位数

  // 分配 qpair 并加入轮询组
  spdk_nvme_qpair* qpair = spdk_nvme_ctrlr_alloc_io_qpair(conn->ctrlr_, &qpair_opts, ...);
  spdk_nvme_poll_group_add(conn->poll_group_, qpair);
  spdk_nvme_ctrlr_connect_io_qpair(conn->ctrlr_, qpair);
}
```

关键点：
- **Namespace**：NVMe 设备可划分多个 Namespace，这里使用第一个（NS ID = 1）。
- **qpair**：NVMe 的 Submission Queue 和 Completion Queue 配对组成 qpair，用于提交和接收 I/O 命令。
- **轮询组（Poll Group）**：将多个 qpair 添加到同一个轮询组中，通过 `spdk_nvme_poll_group_process_completions` 可以批量处理所有 qpair 的完成事件。

#### 4.3.4 轮询线程启动

```cpp
polling_thread_ = std::thread(&NoFDevice::initiator_thread_process, this);
```

### 4.4 轮询线程架构

`NoFDevice` 的轮询线程 `initiator_thread_process` 采用 **三级流水线**设计，每个循环迭代依次执行：

```
┌─────────────────────────────────────────────┐
│         initiator_thread_process              │
│                                              │
│  poll_ctrlr() → poll_submit_io() → poll_io_completion()
│       │                 │               │
│       │                 │               └── 批量处理 I/O 完成事件
│       │                 └── 从无锁队列消费 NoFOp，提交 NVMe 写命令
│       └── 处理 Admin 命令完成（控制器心跳）
└─────────────────────────────────────────────┘
```

#### poll_ctrlr() —— 控制器心跳

```cpp
void NoFDevice::poll_ctrlr()
{
  // 每 100ms 调用一次
  spdk_nvme_ctrlr_process_admin_completions(conn->ctrlr_);
}
```

处理 NVMe 控制器的 **Admin Queue** 完成事件，用于获取异步事件（如控制器状态变化、错误通知等），相当于控制器的心跳检测。

#### poll_submit_io() —— I/O 提交

```cpp
void NoFDevice::poll_submit_io()
{
  NoFOp* nofop;
  while (io_ring_queue_.pop(nofop)) {  // 无锁消费
    submit_io(nofop);
  }
}
```

从 `boost::lockfree::queue` 中消费待提交的 I/O 操作，通过 `submit_io()` 发送到 NVMe-oF 网络。

#### submit_io() —— NVMe 写命令构造

```cpp
int NoFDevice::submit_io(NoFOp* nofop)
{
  spdk_nvme_qpair* qpair = conn->qpairs_[0];
  uint32_t start_lba = nofop->offset_ / conn->ns_block_size_;
  uint32_t lba_count = nofop->len_ / conn->ns_block_size_;

  // 构造 NVMe Write 命令（Fabric DIrective Write）
  spdk_nvme_ns_cmd_write(conn->ns_, qpair, nofop->buffer_,
                         start_lba, lba_count, nvme_io_complete, nofop, 0);
  return 0;
}
```

关键点：
- LBA（Logical Block Address）计算：`start_lba = offset / block_size`，`lba_count = len / block_size`。
- 写命令使用 `spdk_nvme_ns_cmd_write`，完成后调用 `nvme_io_complete` 回调。
- **DMA 缓冲区**：写入数据需使用 `spdk_dma_zmalloc` 分配 DMA 对齐的内存，这是 SPDK 高性能 I/O 的关键——确保数据直接在用户态和 RDMA 网卡之间传输，**零拷贝**。

#### poll_io_completion() —— I/O 完成处理

```cpp
void NoFDevice::poll_io_completion()
{
  spdk_nvme_poll_group_process_completions(conn->poll_group_, 0,
                                           nvme_polling_qpair_disconnected_cb);
}
```

批量处理 `poll_group_` 内所有 qpair 的 NVMe Completion Queue 事件。如果有 qpair 断开连接，`nvme_polling_qpair_disconnected_cb` 回调会被触发。

### 4.5 do_io() 执行流程

```cpp
bool NoFDevice::do_io(Object* object)
{
  // 1. 原子递增 LBA 偏移（环形寻址）
  off_t offset = cur_lba.fetch_add(object->size);
  if (static_cast<uint64_t>(offset) > device_config.size) {
    offset = 0;
    cur_lba = 0;
  }

  // 2. 构造 I/O 操作描述符
  NoFOp* nofop = new NoFOp;
  nofop->offset_ = offset;
  nofop->len_ = object->size;
  nofop->buffer_ = spdk_dma_zmalloc(object->size, g_io_align, NULL);

  // 3. 无锁推入提交队列
  io_ring_queue_.push(nofop);

  // 4. 忙等待 I/O 完成
  while(nofop->is_finished == false) { /* spin */ }

  // 5. 更新统计，释放 DMA 缓冲区
  num_cnt++;
  bytes_cnt += object->size;
  spdk_dma_free(nofop->buffer_);

  return true;
}
```

关键点：
- **无锁 I/O 队列**：`boost::lockfree::queue<NoFOp*, ...>` 允许在多线程环境中无锁地push/pop，避免了锁竞争。
- **忙等待**：主线程通过自旋等待 I/O 完成，而非阻塞。这是一种低延迟设计——当 I/O 完成时主线程立即返回。
- **环形寻址**：超过设备大小后 LBA 从 0 重新开始，防止越界。

### 4.6 NVMe I/O 完成回调

```cpp
void nvme_io_complete(void* arg, spdk_nvme_cpl const* cpl)
{
  auto nofop = reinterpret_cast<NoFOp*>(arg);
  if (spdk_nvme_cpl_is_error(cpl)) {
    std::cerr << "nvme io failed ..." << std::exit(-1);
  } else {
    nofop->cb();  // 设置 is_finished = true，唤醒主线程
  }
}
```

### 4.7 NoF 地址格式

NoF 设备的地址通过 `addr` 字段配置，格式为 SPDK 的传输 ID 字符串：

```
<传输类型>://<IP>:<端口>
```

例如：`TCP://192.168.1.100::4420` 表示通过 TCP 传输连接到目标 IP `192.168.1.100` 的端口 `4420`。

---

## 五、RPCDevice：RPC 远端设备

### 5.1 概述

`RPCDevice` 通过 **brpc**（Baidu RPC）框架与远端的 `rpc_server` 通信，实现对远端块设备的读写操作。相比于 NoFDevice，RPCDevice 的架构更简洁，它将所有 I/O 抽象为 RPC 调用，由远端服务器执行实际的块设备操作。

### 5.2 brpc 通信架构

brpc 是百度开源的高性能 RPC 框架，底层支持 **TCP** 和 **RDMA** 两种 Socket 模式：

```cpp
brpc::ChannelOptions options;
options.socket_mode = device_config.use_rdma ? brpc::SOCKET_MODE_RDMA : brpc::SOCKET_MODE_TCP;
options.protocol = "baidu_std";
options.connection_type = "single";
options.timeout_ms = 2000;

brpc::Channel* channel = new brpc::Channel();
channel->Init(device_config.addr.c_str(), &options);
```

关键点：
- **SOCKET_MODE_RDMA**：使用 RDMA Verbs API（ibverbs + rdmacm）进行通信，大幅降低延迟和 CPU 开销。
- **baidu_std 协议**：brpc 的默认二进制协议，序列化效率高。
- **单连接模式**：`connection_type = "single"`，所有 RPC 请求复用同一个连接。

### 5.3 protobuf 接口定义

`device_test.proto` 定义了客户端与服务器之间的 RPC 接口：

```protobuf
syntax = "proto2";
option cc_generic_services = true;

package device_test;

message TestRequest {
  optional uint64 offset = 1;
  optional string attachment = 2;   // 负载数据
  optional string device_path = 3;  // 用于 open 操作
}

message TestReply {
  optional uint64 pwrite_latency_ns = 1;  // 服务端写延迟（纳秒）
}

service DeviceTest {
  rpc Test(TestRequest) returns (TestReply) {}
}
```

关键点：
- `attachment` 字段用于携带 I/O 数据（作为 RPC 附件传输）。
- `pwrite_latency_ns` 在返回中携带服务端实际执行写操作的时间，用于性能分析。
- `device_path` 用于 open 操作，告诉服务器打开哪个块设备。

### 5.4 open() 初始化流程

```cpp
bool RPCDevice::open()
{
  // 1. 创建 brpc Channel（TCP 或 RDMA）
  brpc::ChannelOptions options;
  options.socket_mode = device_config.use_rdma ? brpc::SOCKET_MODE_RDMA : brpc::SOCKET_MODE_TCP;
  channel = new brpc::Channel();
  channel->Init(device_config.addr.c_str(), &options);

  // 2. 发送 open device 命令
  TestRequest request;
  request.set_device_path(device_config.path);
  brpc::Controller cntl;
  device_test::DeviceTest_Stub stub(this->channel);
  stub.Test(&cntl, &request, &reply, NULL);

  if (cntl.Failed()) return false;
  return true;
}
```

### 5.5 do_io() 执行流程

```cpp
bool RPCDevice::do_io(Object* object)
{
  // 1. 环形寻址
  off_t offset = cur_lba.fetch_add(object->size);
  if (static_cast<uint64_t>(offset) > device_config.size) {
    offset = 0;
    cur_lba = 0;
  }

  // 2. 构造 RPC 请求
  TestRequest request;
  request.set_offset(offset);
  request.set_attachment(std::string(object->size, 'x'));  // 模拟负载

  // 3. 同步 RPC 调用
  brpc::Controller cntl;
  device_test::DeviceTest_Stub stub(this->channel);
  stub.Test(&cntl, &request, &reply, NULL);

  if (cntl.Failed()) return false;

  num_cnt++;
  bytes_cnt += object->size;
  return true;
}
```

关键点：
- **同步 RPC**：使用 `stub.Test()` 的阻塞版本，等待服务端返回后才继续。
- **数据作为附件**：I/O 数据通过 `attachment` 字段发送，brpc 会在后台使用 scatter-gather I/O 优化传输。
- **RDMA 优化**：当 `use_rdma = true` 时，数据通过 RDMA Send/Recv 操作传输，绕过内核协议栈，实现超低延迟。

---

## 六、RPC Server（rpc_device_server.cc）

### 6.1 概述

`rpc_server` 是 `RPCDevice` 的服务端 counterpart，接收客户端的 RPC 请求，在本地执行块设备 I/O，并将结果返回。

### 6.2 服务实现（DeviceTestImpl）

```cpp
class DeviceTestImpl : public DeviceTest {
  void Test(...) {
    brpc::ClosureGuard done_guard(done);

    if (request->has_device_path()) { // Open 操作
      device_fd_ = ::open(request->device_path().c_str(), O_RDWR | O_DIRECT);
      return;
    }

    // I/O 操作
    off_t offset = request->offset();
    const char* data = request->attachment().c_str();
    size_t data_size = request->attachment().size();

    // 对齐内存分配
    void* aligned_buf = nullptr;
    posix_memalign(&aligned_buf, alignment_size_, data_size);
    memcpy(aligned_buf, data, data_size);

    // 执行 pwrite 并记录延迟
    auto start_time = std::chrono::steady_clock::now();
    ssize_t bytes_written = pwrite(this->device_fd_, aligned_buf, data_size, offset);
    auto end_time = std::chrono::steady_clock::now();
    int64_t pwrite_latency_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end_time - start_time).count();
    reply->set_pwrite_latency_ns(pwrite_latency_ns);

    free(aligned_buf);
  }
};
```

关键点：
- **O_DIRECT**：使用 Direct I/O 模式，绕过页缓存，直接写入块设备。
- **对齐内存**：`posix_memalign` 分配对齐到设备块大小（4096 字节）的内存，以满足 Direct I/O 要求。
- **延迟测量**：服务端在收到请求后立即计时，到 `pwrite` 返回后结束计时，将真实的设备写入延迟返回给客户端。
- **ibv_fork_init()**：在使用 RDMA 时必须调用此函数，以支持 fork-safe 的 RDMA 初始化。

### 6.3 服务启动参数

```bash
./rpc_server --server_address=10.10.1.4:8001 --use_rdma=true
```

- `--server_address`：服务器监听地址（IP:Port）。
- `--use_rdma`：是否启用 RDMA 模式。

---

## 七、LocalDevice：本地块设备

### 7.1 概述

`LocalDevice` 是最简单的设备类型，直接在本地通过 POSIX I/O 系统调用访问块设备（如 NVMe SSD 或 loop device）。

### 7.2 实现细节

```cpp
bool LocalDevice::open() {
  fd = ::open(device_config.path.c_str(), O_RDWR | O_DIRECT);
  return fd != -1;
}

bool LocalDevice::do_io(Object* object) {
  // 环形寻址
  off_t offset = cur_lba.fetch_add(object->size);

  // 对齐内存分配
  posix_memalign(&object->buffer, 4096, object->size);
  memset(object->buffer, 0xAA, object->size);

  // Direct I/O 写入
  ssize_t ret = pwrite(fd, object->buffer, object->size, offset);
  free(object->buffer);

  if (ret == object->size) {
    num_cnt++;
    bytes_cnt += object->size;
    return true;
  }
  return false;
}
```

关键点：
- **O_DIRECT**：绕过 Linux 页缓存，直接 DMA 到设备，避免缓存污染。
- **对齐内存**：4KB 对齐，满足 Direct I/O 要求。

---

## 八、三种设备对比

| 维度 | LocalDevice | NoFDevice | RPCDevice |
|------|-------------|-----------|-----------|
| **传输层** | 直接系统调用 | NVMe-oF over RDMA/TCP | brpc over RDMA/TCP |
| **网络** | 无 | RDMA（零拷贝、低延迟）或 TCP | RDMA 或 TCP |
| **协议** | POSIX | NVMe 指令（Fabric） | 自定义 protobuf RPC |
| **代码复杂度** | 最低 | 最高（多线程轮询、无锁队列） | 中等 |
| **内存管理** | `posix_memalign` | `spdk_dma_zmalloc`（大页 DMA） | `posix_memalign` |
| **I/O 路径** | 用户 → 内核 → 设备 | 用户 → RDMA 网卡 → 远端设备 | 用户 → brpc → RDMA/TCP → 服务端 → 设备 |
| **完成模式** | 同步（pwrite 阻塞） | 异步（轮询 + 忙等待） | 同步（brpc stub 调用） |
| **错误处理** | errno | NVMe Status Code/Type | brpc Controller |
| **延迟** | 极低（本地） | 低（RDMA） | 中等（多一跳 RPC 开销） |

---

## 九、关键技术详解

### 9.1 SPDK 与 DPDK 核心组件

#### 9.1.1 DPDK（Data Plane Development Kit）

DPDK 是 Intel 主导的高性能数据平面开发套件，核心贡献是**用户态网络驱动**：

| 组件 | 作用 |
|------|------|
| **rte_eal** | Environment Abstraction Layer，DPDK 初始化入口，管理大页内存、CPU 分组、多进程支持 |
| **rte_mempool** | 大页内存池管理，预先分配固定大小的内存块，避免运行时分配开销 |
| **rte_ring** | 无锁环形缓冲区，用于生产者-消费者通信 |
| **rte_mbuf** | 网络报文描述符结构（此处未直接使用，但 SPDK 内部依赖） |
| **rte_ethdev** | Ethernet 设备管理（SPDK NVMf 的 RDMA 网卡依赖） |
| **rte_pci** | PCI 设备枚举和访问 |
| **rte_kvargs** | 键值对参数解析 |

#### 9.1.2 SPDK（Storage Performance Development Kit）

SPDK 基于 DPDK 构建，专门针对存储系统优化：

| 组件 | 作用 |
|------|------|
| **spdk_env** | SPDK 执行环境封装，基于 DPDK EAL，初始化 SPDK 特有的资源 |
| **spdk_nvme** | NVMe 驱动库，支持本地 NVMe 设备和 NVMe-oF initiator，提供 `spdk_nvme_probe`、`spdk_nvme_ctrlr_*`、`spdk_nvme_ns_*` 等 API |
| **spdk_nvmf** | NVMe over Fabrics Target 实现（服务端），本项目未直接使用 |
| **spdk_poll_group** | I/O 轮询组，将多个 NVMe qpair 聚合，统一管理完成事件 |
| **spdk_dma** | DMA 内存管理，`spdk_dma_zmalloc` 分配对齐的大页内存，确保可用于 RDMA 直接访问 |
| **spdk_sock** | 高性能 Socket 抽象层（POSIX 和 RDMA 实现） |
| **spdk_thread** | SPDK 线程抽象（轻量级协程/事件框架），本项目未直接使用 |
| **spdk_bdev** | 块设备抽象层，支持多种后端（NVMe、AIO、malloc 等），本项目未使用 |
| **spdk_rpc / spdk_jsonrpc** | SPDK 管理 RPC 接口（用于 spdk_tgt 进程），本项目未使用 |

#### 9.1.3 无锁队列（boost::lockfree）

```cpp
boost::lockfree::queue<NoFOp*, boost::lockfree::capacity<NOF_IO_RING_SIZE>> io_ring_queue_;
```

`boost::lockfree::queue` 是一个**多生产者多消费者（MPMC）无锁队列**，在 `push` 和 `pop` 时无需加锁，通过原子操作实现线程安全：

- **生产者**：`do_io()` 在主线程中调用 `push()`，将 I/O 任务放入队列。
- **消费者**：`poll_submit_io()` 在轮询线程中调用 `pop()`，取出任务提交 NVMe I/O。

无锁队列避免了传统互斥锁在高并发场景下的锁竞争和上下文切换开销，是实现高 IOPS 的关键。

#### 9.1.4 大页内存（HugePages）

DPDK/SPDK 要求系统预先分配大页内存，以获得：

1. **更大的页表项**：减少 TLB miss。
2. **连续的物理内存**：确保 DMA 传输的物理地址连续。
3. **减少内存分配开销**：预分配后直接使用，无运行时分配。

配置方法（Linux）：

```bash
# 查看当前大页使用情况
grep Huge /proc/meminfo

# 分配 1024 个 2MB 大页（共 2GB）
sudo sysctl -w vm.nr_hugepages=1024

# 挂载大页文件系统
sudo mkdir -p /mnt/huge
sudo mount -t hugetlbfs nodev /mnt/huge
```

### 9.2 RDMA（Remote Direct Memory Access）

#### 9.2.1 RDMA 基础概念

RDMA 允许**直接内存访问**：数据从本机内存通过网络直接传输到远端内存，**绕过双方操作系统内核**，零拷贝、低延迟、低 CPU 占用。

关键概念：
- **Verbs API**：RDMA 编程接口，Linux 下通过 `libibverbs` 提供。
- **ibverbs**：通用 RDMA Verbs 库，本项目 CMakeLists.txt 中链接了 `-libverbs`。
- **rdmacm**（RDMA CM）：RDMA 连接管理器，负责建立 RDMA QP（Queue Pair），本项目链接了 `-lrdmacm`。
- **ibv_fork_init()**：使 RDMA 操作与 `fork()` 兼容，RPC Server 启动时必须调用。

#### 9.2.2 brpc 中的 RDMA 支持

brpc 通过以下方式集成 RDMA：

```cpp
options.socket_mode = brpc::SOCKET_MODE_RDMA;
```

底层调用：
1. **RDMA CM** 建立连接（类似 TCP 连接建立）。
2. 使用 **RDMA Send/Recv** 操作传输数据（对应 brpc 的 RPC 请求/响应）。
3. 大数据通过 **RDMA Read/Write** 单边操作直接读写远端内存（对应 brpc 的附件/Streaming）。

#### 9.2.3 NVMe-oF 中的 RDMA 传输

NoF 设备通过 SPDK 的 NVMe-oF 实现支持 RDMA transport。在地址中指定传输类型即可：

```
RDMA://192.168.1.100::4420
```

NVMe-oF RDMA 将 NVMe 命令封装在 RDMA Send 操作中，通过单边 RDMA Read/Write 直接读写远端 NVMe 控制器的内存，实现极低延迟的远程块设备访问。

### 9.3 NVMe-oF 协议栈

```
┌──────────────────────────────────────────────────────┐
│                    Initiator (客户端)                 │
│                                                      │
│  NoFDevice                                           │
│    ├─ spdk_nvme_probe() ──── 发现远端 NQN            │
│    ├─ spdk_nvme_ctrlr_connect() ──── 建立连接       │
│    ├─ spdk_nvme_ctrlr_alloc_io_qpair() ──── 分配 qpair │
│    ├─ spdk_nvme_ns_cmd_write() ──── 构造 NVMe 写命令 │
│    └─ poll_group ──── 轮询 Completion Queue           │
│                                                      │
│         RDMA / TCP 网络传输                          │
│                                                      │
│                    Target (服务端)                   │
│    ├─ spdk_nvmf_target_create() ──── 创建 NVMf Target │
│    ├─ NVMe-oF Subsystem ──── 暴露 NVMe Namespace     │
│    └─ 本地 NVMe 驱动 ──── 操作本地 SSD                 │
└──────────────────────────────────────────────────────┘
```

### 9.4 工作负载类型与动态路径选择

项目支持两种 I/O 路径选择模式：

**固定模式（fixed）**：配置文件显式指定每个时间段使用的设备：

```json
{
  "type": "fixed",
  "times": [120, 120, 120, 120],
  "devices": ["dev-a", "dev-b", "dev-c", "dev-d"]
}
```

**动态模式（dynamic）**：由 AI 分类器或决策树根据 I/O 特征动态选择最优路径：

```json
{
  "type": "dynamic",
  "time": 300,
  "devices": []
}
```

`IOGenerator` 生成 `Object`，`Object.device_name` 为空时由分类器填充目标设备名，从而实现**动态 I/O 路径选择**。

---

## 十、编译与运行

### 10.1 依赖项

| 依赖 | 版本 | 说明 |
|------|------|------|
| CMake | ≥ 3.10 | 构建工具 |
| GCC | 支持 C++17 | 编译器 |
| SPDK | 最新稳定版 | NVMe-oF initiator |
| DPDK | 与 SPDK 匹配 | 大页内存和网络抽象 |
| brpc | 最新稳定版 | RPC 框架（已安装于 `/usr/local`） |
| protobuf | ≥ 3.x | RPC 接口序列化 |
| boost | 含 lockfree 组件 | 无锁数据结构 |
| ibverbs / rdmacm | 系统已安装 | RDMA 支持 |

### 10.2 编译

```bash
cd /home/ubuntu/dynamic_interconnection
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j1   # 单线程编译（内存限制）
```

编译产物：
- `performance_test`：主测试程序
- `rpc_server`：RPC 服务器程序

### 10.3 运行 RPC Server

```bash
# 在远端服务器上运行
./rpc_server --server_address=10.10.1.4:8001 --use_rdma=true

# 在 NVMe-oF Target 上运行（使用 SPDK spdk_tgt）
# 参考：spdk_tgt -m 0x1 -S nvmf -s 1024
```

### 10.4 运行性能测试

```bash
# 测试本地设备
./performance_test --device_config ../config/local_device.json --workload_config ../config/test_workload.json

# 测试 RPC 设备（需先启动 rpc_server）
./performance_test --device_config ../config/rpc_device.json --workload_config ../config/test_workload.json
```

---

## 十一、总结

本项目通过统一的 `Device` 抽象接口，成功封装了三种截然不同的存储 I/O 路径：

1. **LocalDevice**：本地 POSIX Direct I/O，最简单直接。
2. **NoFDevice**：基于 SPDK 的 NVMe-oF initiator，利用 RDMA 网络实现远端 NVMe SSD 的超低延迟访问，是整个项目中技术深度最高的模块，涉及多线程轮询、无锁队列、大页 DMA、NVMe 协议等核心技术。
3. **RPCDevice**：基于 brpc 的 RPC 框架，将存储 I/O 封装为远程过程调用，支持 TCP 和 RDMA 两种传输模式，架构清晰，易于扩展。

通过工厂模式，项目的设备类型扩展极为便捷；通过动态路径选择机制（AI 分类器 + 决策树），系统能够在运行时根据 I/O 特征自动选择最优的存储路径，实现了存储资源的智能化调度。
