
#ifndef SERIAL_PORT_H
#define SERIAL_PORT_H

#include <string>
#include <vector>



class SerialPort{
public:

    explicit SerialPort(const std::string& device_path);
    //析构函数
    ~SerialPort();

    //抛出错误
    void throw_err(const std::string &action) const;

    //刷新缓冲
    void flush_input();

    //写入
    void write_bytes(const std::vector<uint8_t> &data);

    //读取
    std::vector<uint8_t> read_bytes(size_t data_len);

    
    SerialPort(const SerialPort&) = delete;
    SerialPort& operator=(const SerialPort&) = delete;

private:
    int fd_ = -1 ;
};


#endif
