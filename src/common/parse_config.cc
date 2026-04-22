/**
 * Read json files under 'config' dir
 */

#include "json.h"
#include <iostream>
#include <fstream>
#include <sstream>

using namespace xuranus::minijson;

/**
 * Config 结构体
 */

struct Device
{
    std::string name;
    std::string type;
    std::string path;
    std::string addr;

    SERIALIZE_SECTION_BEGIN
    SERIALIZE_FIELD(name, name);
    SERIALIZE_FIELD(type, type);
    SERIALIZE_FIELD(path, path);
    SERIALIZE_FIELD(addr, addr);
    SERIALIZE_SECTION_END
};

struct DefaultDevice
{
    std::vector<Device> devices;

    SERIALIZE_SECTION_BEGIN
    SERIALIZE_FIELD(devices, devices);
    SERIALIZE_SECTION_END
};

struct DynamicPathWorkload
{
    std::string name;
    std::string type;
    uint64_t threads;
    std::string rw;
    uint64_t size;
    bool hotspot;
    int64_t priority;

    SERIALIZE_SECTION_BEGIN
    SERIALIZE_FIELD(name, name);
    SERIALIZE_FIELD(type, type);
    SERIALIZE_FIELD(threads, threads);
    SERIALIZE_FIELD(rw, rw);
    SERIALIZE_FIELD(size, size);
    SERIALIZE_FIELD(hotspot, hotspot);
    SERIALIZE_FIELD(priority, priority);
    SERIALIZE_SECTION_END
};

struct DynamicPath
{
    std::vector<DynamicPathWorkload> workloads;

    SERIALIZE_SECTION_BEGIN
    SERIALIZE_FIELD(workloads, workloads);
    SERIALIZE_SECTION_END
};

// IOPath 中的 devices
struct IOPathDevice
{
    uint64_t time;
    std::string name;

    SERIALIZE_SECTION_BEGIN
    SERIALIZE_FIELD(time, time);
    SERIALIZE_FIELD(name, name);
    SERIALIZE_SECTION_END
};

struct IOPathWorkload
{
    std::string name;
    std::string type;
    uint64_t threads;
    std::string rw;
    uint64_t size;
    std::vector<IOPathDevice> devices;

    SERIALIZE_SECTION_BEGIN
    SERIALIZE_FIELD(name, name);
    SERIALIZE_FIELD(type, type);
    SERIALIZE_FIELD(threads, threads);
    SERIALIZE_FIELD(rw, rw);
    SERIALIZE_FIELD(size, size);
    SERIALIZE_FIELD(devices, devices);
    SERIALIZE_SECTION_END
};

struct IOPath
{
    std::vector<IOPathWorkload> workloads;

    SERIALIZE_SECTION_BEGIN
    SERIALIZE_FIELD(workloads, workloads);
    SERIALIZE_SECTION_END
};

// @brief 返回读取的字符串
std::string read_json_file(const std::string &json_file_path)
{
    std::ifstream json_file(json_file_path);
    if (!json_file.is_open()) 
        throw std::runtime_error("Failed to open json file: " + json_file_path);
    std::stringstream buffer;
    buffer << json_file.rdbuf();
    return buffer.str();
}

// @brief 泛式
template <typename T>
void parse_config(const std::string& json_file_path, T &config)
{
    std::string json_str = read_json_file(json_file_path);
    util::Deserialize(json_str, config);
}

int main(int argc, char* argv[])
{
    std::string default_device_json_file_path = "../../config/default_device.json";
    std::string dynamic_path_selection_json_file_path = "../../config/dynamic_path_selection.json";
    std::string multi_io_path_json_file_path = "../../config/multi_io_path.json";
    DefaultDevice default_device;
    DynamicPath dynamic_path_selection;
    IOPath multi_io_path;

    parse_config(default_device_json_file_path, default_device);
    parse_config(dynamic_path_selection_json_file_path, dynamic_path_selection);
    parse_config(multi_io_path_json_file_path, multi_io_path);
    
    std::cout << "==========" << std::endl;
    std::cout << "default_device size: " << default_device.devices.size() << std::endl;
    std::cout << "devices: " << std::endl;
    for (size_t i = 0; i < default_device.devices.size(); i++)
    {
        std::cout << default_device.devices[i].name << ", " 
                    << default_device.devices[i].type << ", " << default_device.devices[i].path << ", "
                    << default_device.devices[i].path << ", " << default_device.devices[i].addr << std::endl;
    }

    std::cout << "==========" << std::endl;
    std::cout << "dynamic_path_selection size: " << dynamic_path_selection.workloads.size() << std::endl;
    std::cout << "workloads: " << std::endl;
    for (size_t i = 0; i < dynamic_path_selection.workloads.size(); i++)
    {
        std::cout << dynamic_path_selection.workloads[i].name << ", " 
                    << dynamic_path_selection.workloads[i].type << ", " << dynamic_path_selection.workloads[i].threads << ", "
                    << dynamic_path_selection.workloads[i].rw << ", " << dynamic_path_selection.workloads[i].size << ", "
                    << dynamic_path_selection.workloads[i].hotspot << ", " << dynamic_path_selection.workloads[i].priority << std::endl;
    }

    std::cout << "==========" << std::endl;
    std::cout << "multi_io_path size: " << multi_io_path.workloads.size() << std::endl;
    std::cout << "workloads: " << std::endl;
    for (size_t i = 0; i < multi_io_path.workloads.size(); i++)
    {
        std::cout << multi_io_path.workloads[i].name << ", " 
                    << multi_io_path.workloads[i].type << ", " << multi_io_path.workloads[i].threads << ", "
                    << multi_io_path.workloads[i].rw << ", " << multi_io_path.workloads[i].size << std::endl;
        for (size_t j = 0; j < multi_io_path.workloads[i].devices.size(); j++)
            std::cout << "    " << multi_io_path.workloads[i].devices[j].time << ", " 
                        << multi_io_path.workloads[i].devices[j].name << std::endl;
    }
    std::cout << "==========" << std::endl;

    return 0;
}