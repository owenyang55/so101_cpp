#include "FeetechProtocol.hpp"
#include <stdexcept>

namespace feetech{
    std::uint8_t calc_checksum(const std::vector<std::uint8_t>& frame, 
        std::size_t begin, std::size_t end){
            //1、检查begin,end
            if(begin >= end || end > frame.size()){
                throw(std::out_of_range("calc_checksum: invalid range [begin, end)"));
            }

            //2、开始读数（注意整型提升规则）
            std::uint32_t sum = 0;
            for(std::size_t i = begin; i < end; i++){
                sum += frame[i];
            }

            //校验取反
            return static_cast<std::uint8_t>((~sum) & 0xFFu);
        }

    //ping指令帧函数
    std::vector<std::uint8_t> build_ping_frame(std::uint8_t id){
        std::vector<std::uint8_t> ping = {kHeader,kHeader,id,0x02,0x01};
        uint8_t last = calc_checksum(ping, 2, ping.size());
        ping.push_back(last);
        return ping;
    }

    //read请求帧函数
    std::vector<std::uint8_t> build_read_frame(std::uint8_t id, std::uint8_t address, 
        std::uint8_t length){
        std::vector<std::uint8_t> read_string = 
        {kHeader,kHeader,id,0x04,kInsRead,address,length};
        uint8_t last = calc_checksum(read_string, 2, read_string.size());
        read_string.push_back(last);
        return  read_string;
    }

    //检查应答帧函数
    ResponseFrame parse_response(const std::vector<std::uint8_t>& frame){
        if (frame.size() < 6) {
            throw std::runtime_error("parse_response: frame too short");
        }
        if (frame[0] != kHeader || frame[1] != kHeader){
            throw std::runtime_error("parse_response: not correct for kHeader");
        }
        if (frame.size() != static_cast<std::size_t>(frame[3] + 4)){
            throw std::runtime_error("parse_response: length mismatch");
        }
        if(calc_checksum(frame, 2,frame.size() - 1) != frame.back()){
            throw std::runtime_error("parse_response: checksum error");
        }
        
        ResponseFrame response;
        response.id = frame[2];
        response.error = frame[4];
        response.params.assign(frame.begin() + 5, frame.end() - 1);
        return response;
    }

    //高低字节合并
    std::uint16_t decode_u16_le(std::uint8_t low, std::uint8_t high){
        std::uint16_t result = static_cast<std::uint16_t>(high) << 8;
        return static_cast<uint16_t>(result | low);
    }

    //编码器转换角度
    double raw_to_deg(std::uint16_t raw){
        return static_cast<double>(raw * 360.0 /4096.0);
    }
}