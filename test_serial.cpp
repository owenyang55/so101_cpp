#include "serialPort/SerialPort.hpp"

#include <chrono>
#include <cstdint>
#include <exception>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {

void expect(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error("Test assertion failed: " + message);
    }
}

void print_hex(const std::string& label, const std::vector<uint8_t>& bytes) {
    std::cout << label << " (" << bytes.size() << " bytes):";
    for (uint8_t b : bytes) {
        std::cout << " 0x" << std::hex << std::uppercase
                  << std::setw(2) << std::setfill('0')
                  << static_cast<int>(b);
    }
    std::cout << std::dec << "\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <pts_a> <pts_b>\n";
        return 1;
    }

    try {
        SerialPort port_a(argv[1]);  // 模拟 Jetson 上位机
        SerialPort port_b(argv[2]);  // 模拟飞特舵机端

        // ------------------------------------------------------------
        // 测试 1：空读超时（验证 VMIN=0, VTIME=1 的 100ms 超时与 0 字节截断）
        // ------------------------------------------------------------
        auto t0 = std::chrono::steady_clock::now();
        auto empty_rx = port_a.read_bytes(8);
        auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - t0).count();
        std::cout << "[Test 1] Empty timeout read: " << empty_rx.size()
                  << " bytes in " << elapsed_ms << " ms\n";
        expect(empty_rx.empty(), "expected 0 bytes on empty timeout");
        expect(elapsed_ms >= 80 && elapsed_ms <= 250,
               "expected timeout duration around 100 ms");

        // ------------------------------------------------------------
        // 测试 2：完整二进制帧收发（含多个 0x00，验证不按 C 字符串截断）
        // ------------------------------------------------------------
        const std::vector<uint8_t> full_frame = {
            0xFF, 0xFF, 0x01, 0x04, 0x00, 0x00, 0x02, 0xFA
        };
        port_b.write_bytes(full_frame);
        auto rx_full = port_a.read_bytes(full_frame.size());
        print_hex("[Test 2] Full binary", rx_full);
        expect(rx_full == full_frame, "received bytes do not match sent frame");

        // ------------------------------------------------------------
        // 测试 3：短读自动拼包（分两次到达：先 3 字节，隔 20ms 再发 5 字节）
        // ------------------------------------------------------------
        std::thread stitched_sender([&port_b, &full_frame]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            port_b.write_bytes(std::vector<uint8_t>(
                full_frame.begin(), full_frame.begin() + 3));
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            port_b.write_bytes(std::vector<uint8_t>(
                full_frame.begin() + 3, full_frame.end()));
        });
        auto rx_stitched = port_a.read_bytes(full_frame.size());
        stitched_sender.join();
        print_hex("[Test 3] Stitched read", rx_stitched);
        expect(rx_stitched == full_frame, "short-read stitching failed");

        // ------------------------------------------------------------
        // 测试 4：半包超时截断（对端只发 3 字节后停止，期望读 8 字节）
        // 验证 buffer.resize(total) 生效，尾部不会残留 5 个 0x00
        // ------------------------------------------------------------
        const std::vector<uint8_t> partial_tx = {0xFF, 0xFF, 0x01};
        port_b.write_bytes(partial_tx);
        auto rx_partial = port_a.read_bytes(8);
        print_hex("[Test 4] Partial timeout", rx_partial);
        expect(rx_partial == partial_tx,
               "partial read was not truncated cleanly to 3 bytes");

        // ------------------------------------------------------------
        // 测试 5：flush_input() 清空内核 RX 缓冲区残留脏字节
        // ------------------------------------------------------------
        port_b.write_bytes({0xDE, 0xAD, 0xBE, 0xEF});
        // 等待 20ms，确保 socat 进程已把数据转发进 port_a 的内核接收队列
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        port_a.flush_input();
        auto rx_after_flush = port_a.read_bytes(4);
        std::cout << "[Test 5] After flush_input(): " << rx_after_flush.size()
                  << " bytes\n";
        expect(rx_after_flush.empty(), "dirty bytes remained after flush_input()");

        std::cout << "\n==> All 5 Stage 2B tests PASSED!\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n==> Test FAILED: " << e.what() << "\n";
        return 1;
    }
}