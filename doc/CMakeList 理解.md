# Part01 基础语法
## set 
```CMake
set(dpdk_dep
  rte_eal rte_mempool rte_mempool_ring rte_ring rte_ethdev rte_pci
  rte_kvargs rte_timer rte_log rte_bus_pci
)
```

> 这里的 set 的作用是？

将后面的一系列 DPDK 的依赖项命名为 `dpdk_dep`，方便后续进行使用。

## find_library

```CMake
find_library(BRPC_LIB brpc)
find_library(GLOG_LIB glog)
# ...
if(NOT BRPC_LIB) ...
```

> 理解这里的 `find_library` 函数的作用

这种写法非常依赖库文件必须在系统默认路径（如 /usr/lib 或 /usr/local/lib）。

brpc 和 SPDK 通常是用户自行编译安装在非标准路径的。如果你的环境里这些库安装在 /opt/brpc 或其他位置，cmake 会直接报错。

# Part02 全局理解

## Cmake 各部分分工

| 部分                             | 主要负责什么                      | 典型命令 / 概念                                                                                                                      | 重要程度         |
| ------------------------------ | --------------------------- | ------------------------------------------------------------------------------------------------------------------------------ | ------------ |
| 1. 项目基本结构                      | 定义项目、设置最低版本、组织目录            | cmake_minimum_required, project, add_subdirectory                                                                              | ★★★★★        |
| 2. 寻找依赖                        | 找到外部库、工具、路径                 | find_package, find_library, find_path, pkg_check_modules                                                                       | ★★★★★        |
| 3. 创建目标                        | 告诉 CMake 要生成什么（可执行文件/库）     | add_executable, add_library, add_custom_target                                                                                 | ★★★★★        |
| 4. 设置属性                        | 编译选项、include 路径、宏定义、标准、优化等级 | target_include_directories, target_compile_definitions, target_compile_options, set_target_properties, target_compile_features | ★★★★☆        |
| 5. 指定链接                        | 链接库、链接选项、依赖关系               | **target_link_libraries**（你问的这个）                                                                                               | ★★★★★        |
| 6. 安装与导出                       | 把产物安装到哪里、生成 config 文件给别人使用  | install, export, install(TARGETS ... EXPORT)                                                                                   | ★★★★☆        |
| 7. 变量与流程控制                     | 自定义变量、条件、循环、函数、选项           | set, option, if/elseif/else/endif, foreach, function/macro                                                                     | ★★★★☆        |
| 8. 测试与打包                       | CTest、CPack                 | enable_testing, add_test, include(CPack)                                                                                       | ★★★☆☆        |
| 9. 工具链/交叉编译                    | 指定编译器、sysroot、架构            | CMAKE_TOOLCHAIN_FILE, set(CMAKE_C_COMPILER …)                                                                                  | ★★☆☆☆        |
| 10. 现代 imported target / alias | 用命名空间方式使用第三方库               | add_library(xx::xx ALIAS xx), find_package(xx CONFIG)                                                                          | ★★★★☆（越来越重要） |
## 依赖
取决于项目复杂程度，引入依赖可以有多种方式。

### 依赖查找

> TODO

## 目标

一般来说，常见的 CMake 生成的目标主要有两种：`1. 可执行文件 2. 静态库和动态库`。

可执行文件是本项目需要生成的执行文件，这个好理解。

静态库：将一些经常使用到的功能代码打包好，后续自己和其他人都可以使用的文件。这些库在编译的时候就需要被引入。

动态库：与静态库相似，区别在于动态库是在链接/运行时引入的。

> 上文提到的依赖，本质上就是第三方提供的各种静态和动态库文件。


## 属性
在确定目标之后，目标此时只知道自己由哪些源文件组成，还不知道自己的头文件，具体的依赖项，以及如何进行编译等等。

* 常见的设置属性相关命令

| 类别         | 含义（通俗解释）                                          | 最常用命令                                                  | 典型写法示例                                                                 |
| ---------- | ------------------------------------------------- | ------------------------------------------------------ | ---------------------------------------------------------------------- |
| 头文件搜索路径    | 编译时去哪里找 `#include <xxx>` 的文件                      | `target_include_directories`                           | `target_include_directories(myexe PRIVATE src)`                        |
| 预处理器宏定义    | 相当于在代码里全局写 `#define XXX 1`                        | `target_compile_definitions`                           | `target_compile_definitions(myexe PRIVATE NDEBUG)`                     |
| 编译器选项      | -Wall、-O3、-march=native、-fPIC 等                   | `target_compile_options`                               | `target_compile_options(myexe PRIVATE -O3 -Wall)`                      |
| C/C++ 语言标准 | -std=c++17、-std=c++20、-std=gnu++20 等              | `target_compile_features` 或 `CMAKE_CXX_STANDARD`       | `target_compile_features(myexe PRIVATE cxx_std_17)`                    |
| 链接选项       | -Wl,--as-needed、-fuse-ld=lld 等                    | `target_link_options`                                  | `target_link_options(myexe PRIVATE -Wl,--gc-sections)`                 |
| 链接的库       | 要链接哪些 .a / .so                                    | `target_link_libraries`                                | `target_link_libraries(myexe PRIVATE fmt::fmt)`                        |
| 输出文件名/位置   | 生成的可执行文件/库叫什么名字，放在哪里                              | `set_target_properties` + `RUNTIME_OUTPUT_DIRECTORY` 等 | `set_target_properties(myexe PROPERTIES OUTPUT_NAME "perf_test")`      |
| 其他杂项属性     | POSITION_INDEPENDENT_CODE、CXX_VISIBILITY_PRESET 等 | `set_target_properties`                                | `set_target_properties(myexe PROPERTIES POSITION_INDEPENDENT_CODE ON)` |

# 其他

```Cmake
include(FindProtobuf)
protobuf_generate_cpp(PROTO_SRC PROTO_HEADER "${CMAKE_SOURCE_DIR}/src/device/device_test.proto")
```

> 上面这两行具体什么意思？如何理解 Protobuf 的作用?

