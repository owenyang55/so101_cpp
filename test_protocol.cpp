#include "protocol/FeetechProtocol.hpp"

#include <cmath>
#include <cstdint>
#include <exception>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void expect(bool cond, const std::string& msg) {
    if (!cond) {
        throw std::runtime_error("Assertion failed: " + msg);
    }
}

void expect_throws(const std::function<void()>& fn, const std::string& case_name) {
    try {
        fn();
    } catch (const std::runtime_error&) {
        return;  // 命中预期异常
    }
    throw std::runtime_error("Expected std::runtime_error for case: " + case_name);
}

}  // namespace

int main() {
    using namespace feetech;

    // 1. 校验和
    const std::vector<std::uint8_t> sample = {0xFF, 0xFF, 0x01, 0x04, 0x02, 0x38, 0x02};
    expect(calc_checksum(sample, 2, sample.size()) == 0xBE, "calc_checksum mismatch");

    // 2. Ping 组帧
    const std::vector<std::uint8_t> expected_ping = {0xFF, 0xFF, 0x01, 0x02, 0x01, 0xFB};
    expect(build_ping_frame(1) == expected_ping, "build_ping_frame(1) mismatch");

    // 3. Read 位置组帧（0x38, 2 bytes）
    const std::vector<std::uint8_t> expected_read = {0xFF, 0xFF, 0x01, 0x04, 0x02, 0x38, 0x02, 0xBE};
    expect(build_read_frame(1, kRegPresentPosition, 2) == expected_read,
           "build_read_frame(1, 0x38, 2) mismatch");

    // 4. 正常位置回包：一直验到 raw == 2048 且 degrees == 180.0
    const std::vector<std::uint8_t> valid_rx = {0xFF, 0xFF, 0x01, 0x04, 0x00, 0x00, 0x08, 0xF2};
    const ResponseFrame resp = parse_response(valid_rx);
    expect(resp.id == 1, "response id mismatch");
    expect(resp.error == 0, "response error should be 0");
    expect(resp.params.size() == 2, "response params size should be 2");
    const std::uint16_t raw = decode_u16_le(resp.params[0], resp.params[1]);
    expect(raw == 2048, "decode_u16_le should return 2048");
    expect(std::fabs(raw_to_deg(raw) - 180.0) < 1e-9, "raw_to_deg(2048) should be 180.0");

    // 5. 报警回包：帧本身合法，必须如实暴露 error == 0x04
    const std::vector<std::uint8_t> alarm_rx = {0xFF, 0xFF, 0x01, 0x04, 0x04, 0x00, 0x08, 0xEE};
    const ResponseFrame alarm_resp = parse_response(alarm_rx);
    expect(alarm_resp.id == 1 && alarm_resp.error == 0x04, "alarm error bit not preserved");

    // 6. 各类坏包防御（空包、截断包、错帧头、错长度、错校验和）
    expect_throws([]() { parse_response({}); }, "empty frame");
    expect_throws([]() { parse_response({0xFF, 0xFF, 0x01}); }, "truncated frame");
    expect_throws([]() { parse_response({0xFE, 0xFF, 0x01, 0x02, 0x00, 0xFC}); }, "bad header");
    expect_throws([]() { parse_response({0xFF, 0xFF, 0x01, 0x05, 0x00, 0x00, 0x08, 0xF1}); }, "bad length");
    expect_throws([]() { parse_response({0xFF, 0xFF, 0x01, 0x04, 0x00, 0x00, 0x08, 0xF3}); }, "bad checksum");

    std::cout << "All protocol unit tests PASSED!\n";
    return 0;
}