import subprocess
import os
import re
import threading
import time
import pexpect
import signal
import sys
import argparse

from queue import Queue
from collections import defaultdict

# 配置参数
PERFORMANCE_TEST_PATH = "../build/performance_test"  # 动态互连模拟架构可执行文件路径
CONFIG_FILE = os.path.join(os.path.dirname(__file__), "../config/multi_path.json")  # IO路径配置文件路径，默认是Monitor.py的当前路径
CONFIG_FILE2 = os.path.join(os.path.dirname(__file__), "../config/default_device.json")  # 设备配置文件路径
# RSA 登录
# 已提前在 ~/.ssh/config 中配置好
SSH_HOST = "host4"  # SSH 服务器 IP
SSH_USER = "root"  # SSH 用户名

BLOCK_DEVICES = ["/dev/sdc"]  # 要监控的远端块设备列表
LOCAL_DEVICES = ["/dev/sda", "/dev/nvme0n1"]  # 要监控的本地设备列表
SPDK_PATH = "/home/cs/spdk-24.05.x"  # SPDK 安装路径
NOF_DEVICES = ["NVMe1n1"]  # NOF 设备列表，SPDK 中 Attach 的 Controller

perf_read_rate = 0.0
perf_write_rate = 0.0
device_stats = defaultdict(lambda: {"read_rate": 0.0, "write_rate": 0.0, "utilization": 0.0})
local_stats = defaultdict(lambda: {"read_rate": 0.0, "write_rate": 0.0, "utilization": 0.0})
nof_stats = defaultdict(lambda: {"read_rate": 0.0, "write_rate": 0.0, "utilization": 0.0})
output_queue = Queue()
RATE_PATTERN = re.compile(r"Total Read Rate: ([\d.]+) MB/s, Total Write Rate: ([\d.]+) MB/s")
NOF_STATS_PATTERN = re.compile(r"(\d+\.\d+)\s+(\d+\.\d+)\s+(\d+\.\d+)")  # 匹配 NOF 设备的读写速率和利用率

def parse_args():
    parser = argparse.ArgumentParser(description='NVMe-oF 性能监控工具')
    parser.add_argument('--nof', action='store_true',
                      help='启用 NOF 设备监控')
    parser.add_argument('--spdk-path', default=SPDK_PATH,
                      help=f'SPDK 安装路径 (默认: {SPDK_PATH})')
    parser.add_argument('--perf-output', default='performance.log',
                      help='性能测试输出文件路径 (默认: performance.log)')
    parser.add_argument('--monitor-output', default='monitor.log',
                      help='设备监控输出文件路径 (默认: monitor.log)')
    return parser.parse_args()

# 信号处理函数
def create_signal_handler():
    def handler(signum, frame):
        print("\n[*] 正在清理...")
        sys.exit(0)
    return handler

# 通过 SSH 获取块设备统计信息
def monitor_devices():
    # 从 BLOCK_DEVICES 提取设备名，例如 ['nvme1n1', 'nvme0n1']
    device_names = [dev.split('/')[-1] for dev in BLOCK_DEVICES]
    while True:
        try:
            cmd = ["ssh", f"{SSH_USER}@{SSH_HOST}", f"iostat -dx 1 2"]
            process = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, 
                                    universal_newlines=True)  # 移除 timeout 参数
            try:
                output, error = process.communicate()  # 使用 communicate 的 timeout 参数
            except subprocess.TimeoutExpired:
                process.kill()
                print("[-] SSH 命令执行超时")
                time.sleep(1)
                continue
            
            if process.returncode != 0:
                print(f"SSH 命令执行失败: {error}")
                time.sleep(1)
                continue
            
            # 将输出按行拆分
            lines = output.strip().splitlines()

            
            # 找到第二次采样数据块
            found_device_time = 0
            for line in lines:
                if line.startswith("Device"):  # 检测设备数据块的标题行
                    found_device_time = found_device_time+1
                    continue
                if found_device_time == 2 and line.strip():  # 解析设备数据行
                    fields = line.split()
                    if fields and fields[0] in device_names:  # 匹配设备名
                        device_name = fields[0]
                        device_stats[device_name]["read_rate"] = float(fields[2]) / 1024  # rkB/s -> MB/s
                        device_stats[device_name]["write_rate"] = float(fields[8]) / 1024  # wkB/s -> MB/s
                        device_stats[device_name]["utilization"] = float(fields[-1])  # %util
            
        except Exception as e:
            print(f"[-] 监控设备时发生错误: {str(e)}")
            time.sleep(1)
        
        time.sleep(1)

# 执行 PerformanceTest 并捕获输出
def run_performance_test():
    global perf_read_rate, perf_write_rate
    cmd = f"{PERFORMANCE_TEST_PATH} {CONFIG_FILE} {CONFIG_FILE2}"
    try:
        process = pexpect.spawn(cmd, timeout=30)  # 添加30秒超时
        
        # 等待启动完成
        while True:
            try:
                line = process.readline().decode().strip()
                if not line:
                    break
                # 只输出启动信息到文件
                with open(args.perf_output, 'a') as f:
                    f.write(line + '\n')
                # 检查是否启动完成
                if ">>>> test start <<<<" in line:
                    with open(args.perf_output, 'a') as f:
                        f.write("[*] Performance test 启动完成，开始监控...\n")
                    # 通知其他线程可以开始监控
                    output_queue.put("START_MONITORING")
                    break
            except pexpect.TIMEOUT:
                print("[-] 性能测试输出超时")
                break
            except pexpect.EOF:
                break
            except Exception as e:
                print(f"[-] 处理性能测试输出时发生错误: {str(e)}")
                break
        
        # 启动完成后继续监控性能数据
        while True:
            try:
                line = process.readline().decode().strip()
                if not line:
                    break
                # 直接写入文件，不再放入队列
                with open(args.perf_output, 'a') as f:
                    f.write(line + '\n')
                # 检查是否测试结束
                if ">>>> test end <<<<" in line:
                    with open(args.perf_output, 'a') as f:
                        f.write("[*] Performance test 结束，准备退出...\n")
                    # 通知其他线程可以结束
                    output_queue.put("TEST_END")
                    break
                match = RATE_PATTERN.search(line)
                if match:
                    perf_read_rate = float(match.group(1))
                    perf_write_rate = float(match.group(2))
            except pexpect.TIMEOUT:
                print("[-] 性能测试输出超时")
                break
            except pexpect.EOF:
                break
            except Exception as e:
                print(f"[-] 处理性能测试输出时发生错误: {str(e)}")
                break
                
    except Exception as e:
        print(f"[-] 启动性能测试时发生错误: {str(e)}")
    finally:
        try:
            process.close()
        except:
            pass

# 监控 NOF 设备
def monitor_nof_devices(args):
    # 先执行 RPC 命令设置采样周期
    for device in NOF_DEVICES:
        rpc_cmd = f"{SPDK_PATH}/scripts/rpc.py bdev_set_qd_sampling_period {device} 50"
        ssh_rpc_cmd = ["ssh", f"{SSH_USER}@{SSH_HOST}", rpc_cmd]
        try:
            subprocess.run(ssh_rpc_cmd, check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        except subprocess.CalledProcessError as e:
            print(f"[-] 设置设备 {device} 采样周期失败: {e.stderr.decode()}")
            return
        except Exception as e:
            print(f"[-] 执行 RPC 命令时发生错误: {str(e)}")
            return

    # 执行 iostat.py 监控
    iostat_cmd = f"{SPDK_PATH}/scripts/iostat.py -i 1 -t 1000000 -mdx "
    ssh_cmd = ["ssh", f"{SSH_USER}@{SSH_HOST}", iostat_cmd]
    
    try:
        process = subprocess.Popen(ssh_cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                 universal_newlines=True)
        
        # 检查 SSH 连接是否成功
        if process.poll() is not None:
            error = process.stderr.read()
            print(f"[-] SSH 连接失败: {error}")
            return
            
        while True:
            # 读取标题行
            header = process.stdout.readline()
            if not header:
                # 检查进程是否异常退出
                if process.poll() is not None:
                    error = process.stderr.read()
                    print(f"[-] iostat.py 执行失败: {error}")
                    break
                continue
                
            # 读取设备数据行，直到遇到空行
            while True:
                line = process.stdout.readline()
                if not line or line.strip() == "":  # 遇到空行，表示这一秒的数据结束
                    break
                    
                # 解析设备数据
                # 格式示例：Device tps MB_read/s MB_wrtn/s ... utilization
                fields = line.split()
                if len(fields) >= 8:  # 确保有足够的字段，包括 utilization
                    try:
                        device_name = fields[0]
                        if device_name in NOF_DEVICES:  # 只处理指定的 NOF 设备
                            read_rate = float(fields[2])    # MB_read/s
                            write_rate = float(fields[3])   # MB_wrtn/s
                            utilization = float(fields[-1])*100  # utilization
                            
                            # 更新 NOF 设备统计信息
                            nof_stats[device_name] = {
                                "read_rate": read_rate,
                                "write_rate": write_rate,
                                "utilization": utilization
                            }
                    except (ValueError, IndexError) as e:
                        print(f"[-] 解析设备 {device_name} 数据时发生错误: {str(e)}")
                        continue
                
    except Exception as e:
        print(f"[-] 监控 NOF 设备时发生错误: {str(e)}")
    finally:
        try:
            process.terminate()
        except:
            pass

# 监控本地设备
def monitor_local_devices():
    device_names = [dev.split('/')[-1] for dev in LOCAL_DEVICES]
    while True:
        try:
            cmd = ["iostat", "-dx", "1", "2"]
            process = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, 
                                    universal_newlines=True)
            try:
                output, error = process.communicate()
            except subprocess.TimeoutExpired:
                process.kill()
                print("[-] iostat 命令执行超时")
                time.sleep(1)
                continue
            
            if process.returncode != 0:
                print(f"iostat 命令执行失败: {error}")
                time.sleep(1)
                continue
            
            lines = output.strip().splitlines()
            found_device_time = 0
            for line in lines:
                # print(line)
                if line.startswith("Device"):
                    found_device_time += 1
                    continue
                if found_device_time == 2 and line.strip():
                    fields = line.split()
                    if fields and fields[0] in device_names:
                        device_name = fields[0]
                        local_stats[device_name]["read_rate"] = float(fields[2]) / 1024  # rkB/s -> MB/s
                        local_stats[device_name]["write_rate"] = float(fields[8]) / 1024  # wkB/s -> MB/s
                        local_stats[device_name]["utilization"] = float(fields[-1])  # %util
            
        except Exception as e:
            print(f"[-] 监控本地设备时发生错误: {str(e)}")
            time.sleep(1)
        
        time.sleep(1)

# 修改显示输出函数以等待启动完成
def display_output():
    start_monitoring = False
    
    while True:
        try:
            if not output_queue.empty():
                line = output_queue.get()
                if line == "START_MONITORING":
                    start_monitoring = True
                    with open(args.monitor_output, 'a') as f:
                        f.write("[*] Performance test 启动完成，开始显示设备监控信息...\n")
                elif line == "TEST_END":
                    with open(args.monitor_output, 'a') as f:
                        f.write("[*] Performance test 结束，停止监控...\n")
                    return
            
            if start_monitoring:
                monitor_info = []
                
                for dev in BLOCK_DEVICES:
                    dev_name = dev.split('/')[-1]
                    stats = device_stats[dev_name]
                    monitor_info.append(f"Device {dev} - Read Rate: {stats['read_rate']:.2f} MB/s, "
                          f"Write Rate: {stats['write_rate']:.2f} MB/s, "
                          f"Utilization: {stats['utilization']:.2f}%")
                
                monitor_info.append("\nLocal Devices:")
                for dev in LOCAL_DEVICES:
                    dev_name = dev.split('/')[-1]
                    stats = local_stats[dev_name]
                    monitor_info.append(f"Device {dev} - Read Rate: {stats['read_rate']:.2f} MB/s, "
                          f"Write Rate: {stats['write_rate']:.2f} MB/s, "
                          f"Utilization: {stats['utilization']:.2f}%")
                
                if args.nof:
                    monitor_info.append("\nNOF Devices:")
                    for device_name, stats in nof_stats.items():
                        monitor_info.append(f"Device {device_name} - Read Rate: {stats['read_rate']:.2f} MB/s, "
                              f"Write Rate: {stats['write_rate']:.2f} MB/s, "
                              f"Utilization: {stats['utilization']:.2f}%")
                
                monitor_info.append("-" * 50)
                
                with open(args.monitor_output, 'a') as f:
                    f.write('\n'.join(monitor_info) + '\n')
            
        except Exception as e:
            print(f"[-] 显示输出时发生错误: {str(e)}")
        time.sleep(1)


def main():
    global args
    args = parse_args()
    
    open(args.perf_output, 'w').close()
    open(args.monitor_output, 'w').close()
    
    signal_handler = create_signal_handler()
    signal.signal(signal.SIGINT, signal_handler)
    signal.signal(signal.SIGTERM, signal_handler)
    
    try:
        perf_thread = threading.Thread(target=run_performance_test)
        perf_thread.start()
        
        device_thread = threading.Thread(target=monitor_devices, daemon=True)
        device_thread.start()
        
        local_thread = threading.Thread(target=monitor_local_devices, daemon=True)
        local_thread.start()
        
        if args.nof:
            nof_thread = threading.Thread(target=monitor_nof_devices, args=(args,), daemon=True)
            nof_thread.start()
        
        display_thread = threading.Thread(target=display_output, daemon=True)
        display_thread.start()
        
        perf_thread.join()
        display_thread.join()
        
        device_thread.join(timeout=5)
        local_thread.join(timeout=5)
        if args.nof:
            nof_thread.join(timeout=5)
        
    except KeyboardInterrupt:
        print("\n[*] 收到中断信号，正在清理...")
    except Exception as e:
        print(f"[-] 发生错误: {str(e)}")

if __name__ == "__main__":
    main()