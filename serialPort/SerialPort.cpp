#include "SerialPort.hpp"

#include <stdexcept>
#include <cstring>
#include <cerrno>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>

SerialPort::SerialPort(const std::string& device_path){
    //步骤1：读取串口数据
    fd_ = ::open(device_path.c_str(), O_RDWR | O_NOCTTY);
    if(fd_ < 0){
        throw std::runtime_error("Failed to open serial device " + device_path + " : " + std::strerror(errno));
    }
            //步骤2：定义结构体
            struct termios tty{};
            const auto fail_config = [this](const char* step) {
                const int error = errno;
                ::close(fd_);
                fd_ = -1;
                throw std::runtime_error(std::string(step) + " : " + std::strerror(error));
            };
            
            if (::tcgetattr(fd_, &tty) == -1) {
                fail_config("tcgetattr");
            }
    
    
            ::cfmakeraw(&tty);                       // 同时设为 8 数据位、无校验
            tty.c_cflag &= ~(CSTOPB | CRTSCTS);     // 1 个停止位，关闭硬件流控
            tty.c_cflag |= CLOCAL | CREAD;          // 忽略调制解调器控制线，启用接收
            tty.c_iflag &= ~(IXOFF | IXANY);        // 补充关闭软件流控
            
            if (::cfsetspeed(&tty, B1000000) == -1) {
                fail_config("cfsetspeed");
            }
            
            tty.c_cc[VMIN] = 0;
            tty.c_cc[VTIME] = 1;
            
            if (::tcsetattr(fd_, TCSANOW, &tty) == -1) {
                fail_config("tcsetattr");
            }
}

//析构函数，用于RAII
SerialPort::~SerialPort(){
    if(fd_ >= 0){
        ::close(fd_);
    }
}    

void SerialPort::throw_err(const std::string &action) const {
    const int err = errno;
    throw std::runtime_error(action + " failed: " + std::strerror(err));
}

void SerialPort::flush_input(){
    if(::tcflush(fd_, TCIFLUSH) == -1){
        SerialPort::throw_err("flush_input");
    }
}

//写入
void SerialPort::write_bytes(const std::vector<uint8_t> &data){
    size_t total = 0;
    while(data.size() > total){
        ssize_t n = ::write(fd_, data.data() + total, data.size() - total);
        if(n < 0){
            if(errno == EAGAIN){
                continue;
            }
            else{
                SerialPort::throw_err("write");
            }
        }
        else if(n == 0){
            throw std::runtime_error("write returned 0 bytes unexpectedly");
        }
        else{
            total += static_cast<size_t>(n);
        }
    }
}

//读取
std::vector<uint8_t> SerialPort::read_bytes(size_t data_len){
    size_t total = 0;
    std::vector<uint8_t> buffer(data_len);
    while(buffer.size() > total){
        ssize_t n = ::read(fd_, buffer.data() + total, buffer.size() - total);
        if(n < 0){
            if(errno == EINTR){
                continue;
            }
            else{
                throw_err("read");
            }
        }
        else if(n == 0){
             buffer.resize(total);
             break;
        }
        else{
            total += static_cast<size_t>(n);
        }
    }
    return buffer;
}

