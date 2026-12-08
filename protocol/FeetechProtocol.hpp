#ifndef FEETECH_PROTOCOL_H
#define FEETECH_PROTOCOL_H

#include <cstdint>
#include <vector>
#include <cstddef>

namespace feetech{
    //帧头
    constexpr std::uint8_t kHeader = 0xFF;
    constexpr std::uint8_t kBroadcastId = 0xFE;

    //指令符
    constexpr std::uint8_t kInsPing = 0x01;
    constexpr std::uint8_t kInsRead = 0x02;
    constexpr std::uint8_t kInsWrite = 0x03;

    //寄存器
    constexpr std::uint8_t kRegTorqueEnable = 0x28;  //扭矩开关
    constexpr std::uint8_t kRegGoalPosition    = 0x2A;  // 目标位置
    constexpr std::uint8_t kRegPresentPosition = 0x38;  // 当前位置
    constexpr std::uint8_t kPositionBytes      = 2;     // 位置值占两个字节
    struct ResponseFrame{
        std::uint8_t id = 0;
        std::uint8_t error = 0;
        std::vector<std::uint8_t> params;
    };

    //对比校验和函数
    std::uint8_t calc_checksum(const std::vector<std::uint8_t>& frame, std::size_t begin, std::size_t end);

    //Ping请求帧生成
    std::vector<std::uint8_t> build_ping_frame(std::uint8_t id);

    //读请求帧生成
    std::vector<std::uint8_t> build_read_frame(std::uint8_t id, std::uint8_t address, std::uint8_t length);

    //校验并解析应答帧
    ResponseFrame parse_response(const std::vector<std::uint8_t>& frame);

    //拼凑整数
    std::uint16_t decode_u16_le(std::uint8_t low, std::uint8_t high);

    //角度转换
    double raw_to_deg(std::uint16_t raw);

}

#endif
