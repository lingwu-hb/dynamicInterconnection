from drawer import  draw_pictures


workload_name_map = {
    'workloada' : 'Random 4K IO',
    'workloadb' : 'Random 128K IO',
    'workloadc' : 'Hotspot 4K IO',
    'workloadd' : 'Hotspot 128K IO',
    'workloade' : 'High priority 4K IO',
}

device_name_map = {
    'dev-a': 'Local NVMe',
    'dev-b': 'Remote NVMe (NoF)',
    'dev-c': 'Local SATA',
    'dev-d': 'Remote SATA (RPC)',
}

def draw_result(testname, workload_data, device_data):
    savepath = fr'./result/{testname}'
    text_size = 30
    pics = []
    for pair1 in sorted(workload_data.items()):
        workload_name, data1 = pair1
        workload_name = workload_name_map[workload_name]
        for pair2 in sorted(data1.items()):
            device_name, data2 = pair2
            # print(workload_name, device_name, data2)
            device_name = device_name_map[device_name]
            picture = {
                'x': range(len(data2)),
                'lines': [
                    {
                        'x': range(len(data2)),
                        'y': data2,
                        'ls': '-',
                        'marker': None,
                        'lw': 2.5,
                        'alpha': 1,
                        'color': 'red',
                        'label': fr'{workload_name} - {device_name}',
                    }
                ],
                'xlabel': f'{workload_name}\n[{device_name}]',
                'ylabel': 'IOPS',
            }
            pics.append(picture)
    if testname == 'multi':
        draw_pictures(type='line', pictures=pics, suptitle=f'workload', savepath=savepath,
                      figsize=(24, 5), rows=1,
                      title_fontsize=text_size, label_fontsize=text_size, ticks_fontsize=text_size,
                      legend_fontsize=text_size,
                      show_legend=False, )
    else:
        draw_pictures(type='line', pictures=pics, suptitle=f'workload', savepath=savepath,
                      figsize=(24, 25), rows=5,
                      title_fontsize=text_size, label_fontsize=text_size, ticks_fontsize=text_size,
                      legend_fontsize=text_size,
                      show_legend=False, )

    pics = []
    for pair in sorted(device_data.items()):
        name, data = pair
        name = device_name_map[name]
        picture = {
            'x': range(len(data)),
            'lines': [
                {
                    'x': range(len(data)),
                    'y': data,
                    'ls': '-',
                    'marker': None,
                    'lw': 2.5,
                    'alpha': 1,
                    'color': 'red',
                    'label': fr'{name}',
                }
            ],
            'xlabel': fr'{name}',
            'ylabel': 'IOPS',
        }
        pics.append(picture)

    draw_pictures(type='line', pictures=pics, suptitle=f'device', savepath=savepath,
                      figsize=(24, 5), rows=1,
                      title_fontsize=text_size, label_fontsize=text_size, ticks_fontsize=text_size,
                      legend_fontsize=text_size,
                      show_legend=False, )


def parse_performance(testname):
    filepath = fr'./data/{testname}/performance_{testname}.log'
    workloads = {}
    devices = {}
    with open(filepath) as fo:
        lines = fo.readlines()
        for i in range(len(lines)):
            line = lines[i].strip()
            if not line:
                i += 1
                continue
            if line.startswith('Workload ['):
                workload_name = line.split('[')[1].split(']')[0]
                workload_data = {}
                i += 1
                if i < len(lines):
                    metrics_line = lines[i].strip()
                    metrics = [m.strip() for m in metrics_line.split(',')]
                    for metric in metrics:
                        if ':' in metric:
                            key, value = metric.split(':', 1)
                            workload_data[key.strip()] = value.strip()
                if workload_name not in workloads.keys():
                    workloads[workload_name] = [workload_data]
                else:
                    workloads[workload_name].append(workload_data)
            elif line.startswith('Device ['):
                # Parse device section
                device_name = line.split('[')[1].split(']')[0]
                device_data = {}

                i += 1
                if i < len(lines):
                    metrics_line = lines[i].strip()
                    metrics = [m.strip() for m in metrics_line.split(',')]
                    for metric in metrics:
                        if ':' in metric:
                            key, value = metric.split(':', 1)
                            device_data[key.strip()] = value.strip()

                if device_name not in devices.keys():
                    devices[device_name] = [device_data]
                else:
                    devices[device_name].append(device_data)
    return {
                'workloads': workloads,
                'devices': devices
            }


def parse_monitor(testname):
    filepath = fr'./data/{testname}/monitor_{testname}.log'
    devices = {}
    with open(filepath) as fo:
        lines = fo.readlines()
        for i in range(len(lines)):
            line = lines[i].strip()
            if line.startswith("Device "):
                # 提取设备名称
                device_part = line.split(" - ")[0]
                device_name = device_part.replace("Device ", "").strip()

                # 提取指标
                metrics = {}
                metrics_part = line.split(" - ")[1]
                for metric in metrics_part.split(", "):
                    key, value = metric.split(": ")
                    metrics[key.strip()] = value.strip()

                # 如果设备已存在，则更新指标（保留最后一次记录）
                devices[device_name] = metrics


def analyze():
    test_list = ['multi', 'dynamic']
    for testname in test_list:
        performance_data = parse_performance(testname)
        monitor_data = parse_monitor(testname)
        workloads_data = {}
        devices_data = {}
        for workload in performance_data['workloads'].keys():
            workloads_data[workload] = {}
            for record in performance_data['workloads'][workload]:
                for metric in record.keys():
                    if 'Total' in metric:
                        continue
                    device_name = metric.split()[0]
                    # print(workload, device_name, record[metric])
                    if device_name in workloads_data[workload].keys():
                        workloads_data[workload][device_name].append(float(record[metric]))
                    else:
                        workloads_data[workload][device_name] = [float(record[metric])]
        for device in performance_data['devices'].keys():
            devices_data[device] = []
            for record in performance_data['devices'][device]:
                devices_data[device].append(float(record['IOPS']))
        draw_result(testname,workloads_data,devices_data)


if __name__ == '__main__':
    analyze()
