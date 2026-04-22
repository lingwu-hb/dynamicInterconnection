# 指定 CMake 最低版本要求
cmake_minimum_required(VERSION 3.10)

# ========== 内存保护：强制单线程编译，防止 OOM ==========
# 当前环境内存仅 1.9GB，并行编译会导致系统崩溃和 SSH 断开
set(CMAKE_BUILD_PARALLEL_LEVEL 1)
set(CMAKE_JOB_POOLS ONE_JOB_POOL=1)
set(CMAKE_JOB_POOL_COMPILE ONE_JOB_POOL)
set(CMAKE_JOB_POOL_LINK ONE_JOB_POOL)

# 项目名称
project(StressTest VERSION 1.0)

# 设置 C++ 标准为 C++11
set(CMAKE_CXX_STANDARD 11)
# 设置 C++ 标准为 C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 添加编译选项
# -O1: 降低优化等级，减少编译时的内存峰值
# -pthread: POSIX 线程支持
add_compile_options(-Wall -O1 -pthread)

# 查找线程库（必需，因为使用了 std::thread）
find_package(Threads REQUIRED)

# 检查必要的系统头文件
include(CheckIncludeFile)
check_include_file("fcntl.h" HAVE_FCNTL_H)
check_include_file("unistd.h" HAVE_UNISTD_H)
check_include_file("sys/stat.h" HAVE_SYS_STAT_H)

if(NOT HAVE_FCNTL_H OR NOT HAVE_UNISTD_H OR NOT HAVE_SYS_STAT_H)
    message(FATAL_ERROR "Required system headers not found")
endif()

# 定义源文件（更新路径为 src 目录）
set(SOURCES
    src/performance_test.cc
    src/device/local_device.cc
    src/device/device_factory.cc
    src/config/workload_config.cc
    src/config/device_config.cc
    src/classifier/decision_tree.cc
    src/classifier/sequential_classfier.cc
    src/classifier/ai_classifier.cc
    src/io_generator/io_generator.cc
    src/common/json.cpp
    src/device/nof_device.cc
    src/device/rpc_device.cc
)

# 定义头文件（更新路径为 src 目录，仅用于 IDE 显示，不影响编译）
set(HEADERS
    src/config/device_config.h
    src/config/workload_config.h
    src/classifier/classifier.h
    src/classifier/decision_tree.h
    src/classifier/sequential_classifier.h
    src/classifier/ai_classifier.h
    src/device/device.h
    src/device/local_device.h
    src/device/nof_device.h
    src/device/rpc_device.h
    src/device/device_factory.h
    src/io_generator/io_generator.h
    src/common/object.h
    src/common/json.h
    src/hotspot/lru_checker.h
)

# 自动调用 protoc 编译器，把 .proto 文件转成 C++ 源代码（.cc 和 .h 文件）
find_package(Protobuf REQUIRED)
protobuf_generate_cpp(PROTO_SRC PROTO_HEADER "${CMAKE_SOURCE_DIR}/src/device/device_test.proto")

# 查找 brpc 库和头文件（安装在 /usr/local）
find_library(BRPC_LIB NAMES brpc PATHS /usr/local/lib /usr/local/lib/x86_64-linux-gnu)
find_path(BRPC_INCLUDE_DIR NAMES brpc/server.h PATHS /usr/local/include)

# 查找必要的库
find_library(GLOG_LIB NAMES glog)
find_library(GFLAGS_LIB NAMES gflags)
find_library(EVENT_LIB NAMES event)
find_library(PROTOBUF_LIB NAMES protobuf)
find_library(LEVELDB_LIB NAMES leveldb)

if(NOT BRPC_LIB)
    message(FATAL_ERROR "brpc library not found")
endif()
if(NOT GLOG_LIB)
    message(FATAL_ERROR "glog library not found")
endif()
if(NOT GFLAGS_LIB)
    message(FATAL_ERROR "gflags library not found")
endif()
if(NOT EVENT_LIB)
    message(FATAL_ERROR "event library not found")
endif()

##### SPDK #####

set(dpdk_dep
  rte_eal rte_mempool rte_mempool_ring rte_ring rte_ethdev rte_pci
  rte_kvargs rte_timer rte_log rte_bus_pci
)

set(spdk_dep
  spdk_conf spdk_env_dpdk spdk_event_nvmf spdk_event_bdev spdk_event_accel
  spdk_event_vmd spdk_event_iobuf spdk_event_scheduler spdk_event_sock spdk_event
  spdk_init spdk_env_dpdk_rpc spdk_nvmf spdk_bdev spdk_notify
  spdk_bdev_malloc spdk_bdev_null spdk_bdev_nvme spdk_bdev_passthru spdk_bdev_lvol
  spdk_bdev_raid spdk_accel spdk_accel_ioat spdk_ioat spdk_bdev_error
  spdk_bdev_gpt spdk_bdev_split spdk_bdev_delay spdk_bdev_zone_block spdk_blobfs_bdev
  spdk_nvme spdk_sock spdk_sock_posix spdk_dma spdk_bdev_aio 
  spdk_bdev_ftl spdk_ftl spdk_bdev_virtio spdk_virtio spdk_thread spdk_trace
  spdk_vfio_user spdk_rdma spdk_rpc spdk_jsonrpc spdk_json
  spdk_util spdk_log
  spdk_event_nbd spdk_nbd spdk_scheduler_dpdk_governor spdk_scheduler_dynamic spdk_scheduler_gscheduler
)

# 把 build 目录加入到头文件搜索目录中
# 添加 stubs 目录（桩头文件，用于 IDE 代码跳转）
# stubs/spdk 对应代码中的 #include <spdk/...>
# stubs/dpdk 对应代码中的 #include <dpdk/...>
include_directories(
    ${CMAKE_CURRENT_BINARY_DIR}
    ${CMAKE_SOURCE_DIR}/stubs
    ${BRPC_INCLUDE_DIR}
)

# 可执行文件: 性能测试
add_executable(performance_test ${SOURCES} ${HEADERS}
               ${PROTO_SRC} ${PROTO_HEADER})

# 可执行文件: RPC 服务器
add_executable(rpc_server src/device/rpc_device_server.cc
               ${PROTO_SRC} ${PROTO_HEADER})

# 添加库文件搜索路径（brpc 安装在 /usr/local/lib）
link_directories(/usr/local/lib /usr/local/lib/x86_64-linux-gnu)

# 链接线程库和其他依赖
target_link_libraries(performance_test PRIVATE 
    Threads::Threads
    ${PROTOBUF_LIB}
    ${BRPC_LIB}
    ${GLOG_LIB}
    ${GFLAGS_LIB}
    ${EVENT_LIB}
    pthread dl
    ibverbs
    rdmacm
    -lssl
    -lcrypto
    ${LEVELDB_LIB}
    -Wl,--as-needed
)

target_link_libraries(rpc_server PRIVATE 
    ${PROTOBUF_LIB}
    ${BRPC_LIB}
    ${GLOG_LIB}
    ${GFLAGS_LIB}
    ${EVENT_LIB}
    pthread dl
    ibverbs
    rdmacm
    -lssl
    -lcrypto
    ${LEVELDB_LIB}
    -Wl,--as-needed
)

# 设置头文件路径（指向 src 目录和 stubs 目录）
target_include_directories(performance_test PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/config
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common
    ${CMAKE_CURRENT_SOURCE_DIR}/src/classifier
    ${CMAKE_CURRENT_SOURCE_DIR}/src/io_generator
    ${CMAKE_SOURCE_DIR}/stubs
    ${BRPC_INCLUDE_DIR}
)

target_include_directories(rpc_server PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/device
    ${CMAKE_SOURCE_DIR}/stubs
    ${BRPC_INCLUDE_DIR}
)

# 添加编译定义
target_compile_definitions(performance_test PRIVATE
    $<$<CONFIG:Debug>:DEBUG>
    $<$<CONFIG:Release>:NDEBUG>
)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Choose the type of build." FORCE)
    # 可选：设置可能的构建类型选项
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "MinSizeRel" "RelWithDebInfo")
endif()

# 添加调试和发布配置的编译选项
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(performance_test PRIVATE -g -O0)
else()
    # 使用 -O1 而非 -O3，减少编译内存占用，防止 SSH 断开
    target_compile_options(performance_test PRIVATE -O1)
endif()