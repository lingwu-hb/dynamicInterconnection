cmake_minimum_required(VERSION 3.10)

project(StressTest VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_BUILD_PARALLEL_LEVEL 1)
set(CMAKE_JOB_POOLS ONE_JOB_POOL=1)
set(CMAKE_JOB_POOL_COMPILE ONE_JOB_POOL)
set(CMAKE_JOB_POOL_LINK ONE_JOB_POOL)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Choose the type of build." FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "MinSizeRel" "RelWithDebInfo")
endif()

add_compile_options(-Wall -pthread)

find_package(Threads REQUIRED)
find_package(Protobuf REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(PkgConfig REQUIRED)

include(CheckIncludeFile)
check_include_file("fcntl.h" HAVE_FCNTL_H)
check_include_file("unistd.h" HAVE_UNISTD_H)
check_include_file("sys/stat.h" HAVE_SYS_STAT_H)
if(NOT HAVE_FCNTL_H OR NOT HAVE_UNISTD_H OR NOT HAVE_SYS_STAT_H)
    message(FATAL_ERROR "Required system headers not found")
endif()

set(SPDK_ROOT "/data00/home/hanbo.lingwu/bytedriveTest/bytedrive-nvmf" CACHE PATH "SPDK source/build root")
set(ENV{PKG_CONFIG_PATH}
    "${SPDK_ROOT}/build/lib/pkgconfig:${SPDK_ROOT}/dpdk/build/lib/pkgconfig:$ENV{PKG_CONFIG_PATH}")

pkg_check_modules(SPDK REQUIRED spdk_nvme spdk_env_dpdk)

function(rewrite_spdk_paths out_var)
    set(rewritten)
    foreach(item IN LISTS ARGN)
        string(REPLACE "/workspace/bytedrive-nvmf" "${SPDK_ROOT}" item "${item}")
        list(APPEND rewritten "${item}")
    endforeach()
    set(${out_var} ${rewritten} PARENT_SCOPE)
endfunction()

rewrite_spdk_paths(SPDK_CFLAGS_FIXED ${SPDK_CFLAGS})
rewrite_spdk_paths(SPDK_LDFLAGS_FIXED ${SPDK_LDFLAGS})

find_path(BRPC_INCLUDE_DIR NAMES brpc/server.h PATHS /usr/local/include)
find_library(BRPC_LIB NAMES brpc PATHS /usr/local/lib /usr/local/lib/x86_64-linux-gnu)
find_library(GLOG_LIB NAMES glog)
find_library(GFLAGS_LIB NAMES gflags)
find_library(EVENT_LIB NAMES event)
find_library(LEVELDB_LIB NAMES leveldb)
find_library(IBVERBS_LIB NAMES ibverbs)
find_library(RDMACM_LIB NAMES rdmacm)

foreach(required_var
        BRPC_INCLUDE_DIR BRPC_LIB GLOG_LIB GFLAGS_LIB EVENT_LIB
        LEVELDB_LIB IBVERBS_LIB RDMACM_LIB)
    if(NOT ${required_var})
        message(FATAL_ERROR "Required dependency not found: ${required_var}")
    endif()
endforeach()

protobuf_generate_cpp(PROTO_SRC PROTO_HEADER "${CMAKE_SOURCE_DIR}/src/device/device_test.proto")

set(COMMON_SOURCES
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

set(PROJECT_HEADERS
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

add_executable(performance_test
    src/performance_test.cc
    ${COMMON_SOURCES}
    ${PROJECT_HEADERS}
    ${PROTO_SRC}
    ${PROTO_HEADER}
)

add_executable(rpc_server
    src/device/rpc_device_server.cc
    ${PROTO_SRC}
    ${PROTO_HEADER}
)

set_target_properties(performance_test PROPERTIES
    BUILD_RPATH "${SPDK_ROOT}/dpdk/build/lib"
)

set(PROJECT_INCLUDE_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/config
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common
    ${CMAKE_CURRENT_SOURCE_DIR}/src/classifier
    ${CMAKE_CURRENT_SOURCE_DIR}/src/io_generator
    ${CMAKE_CURRENT_BINARY_DIR}
    ${BRPC_INCLUDE_DIR}
)

target_include_directories(performance_test PRIVATE ${PROJECT_INCLUDE_DIRS})
target_include_directories(rpc_server PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/device
    ${CMAKE_CURRENT_BINARY_DIR}
    ${BRPC_INCLUDE_DIR}
)

target_compile_options(performance_test PRIVATE ${SPDK_CFLAGS_FIXED})

set(COMMON_LIBS
    Threads::Threads
    ${Protobuf_LIBRARIES}
    ${BRPC_LIB}
    ${GLOG_LIB}
    ${GFLAGS_LIB}
    ${EVENT_LIB}
    ${LEVELDB_LIB}
    ${IBVERBS_LIB}
    ${RDMACM_LIB}
    OpenSSL::SSL
    OpenSSL::Crypto
    pthread
    dl
)

target_link_libraries(performance_test PRIVATE
    ${COMMON_LIBS}
    ${SPDK_LDFLAGS_FIXED}
    -Wl,-rpath-link,${SPDK_ROOT}/dpdk/build/lib
    uuid
    rte_timer
    rte_meter
    numa
    aio
    rt
    m
)

target_link_libraries(rpc_server PRIVATE ${COMMON_LIBS})

target_compile_definitions(performance_test PRIVATE
    $<$<CONFIG:Debug>:DEBUG>
    $<$<CONFIG:Release>:NDEBUG>
)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(performance_test PRIVATE -g -O0)
else()
    target_compile_options(performance_test PRIVATE -O1)
endif()
