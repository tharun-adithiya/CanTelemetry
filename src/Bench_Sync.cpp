#include "VehicleTelemetry.hpp"
#include <atomic>
#include <chrono>
#include <iostream>
#include <linux/can.h>
#include <thread>

constexpr uint64_t ITERATIONS = 10'000'000;

int main() {
    VehicleTelemetry telemetry(400, 800);
    std::atomic<bool> startFlag{false};
    std::atomic<bool> producerDone{false};

    // Prepare a synthetic 0x100 CAN frame
    struct can_frame frame{};
    frame.can_id = 0x100;
    frame.can_dlc = 5;
    frame.data[0] = 0x11;
    frame.data[1] = 0x11;
    frame.data[2] = 0x50; // 80 km/h
    frame.data[3] = 0x5A; // 90 C
    frame.data[4] = 0x00;

    volatile int sink = 0; // Prevents GCC -O3 from optimizing out consumer reads

    std::thread producer([&]() {
        while (!startFlag.load(std::memory_order_acquire)) {}
        for (uint64_t i = 0; i < ITERATIONS; ++i) {
            frame.data[2] = static_cast<uint8_t>(i & 0xFF);
            telemetry.updateTelemetryData(frame);
        }
        producerDone.store(true, std::memory_order_release);
    });

    std::thread consumer([&]() {
        while (!startFlag.load(std::memory_order_acquire)) {}
        uint64_t reads = 0;
        while (!producerDone.load(std::memory_order_acquire) || reads < ITERATIONS) {
            auto [pt, sp] = telemetry.consumeSnapshot();
            sink = pt.speed_kmh;
            ++reads;
            if (reads >= ITERATIONS) break;
        }
    });

    auto t0 = std::chrono::steady_clock::now();
    startFlag.store(true, std::memory_order_release);

    producer.join();
    consumer.join();
    auto t1 = std::chrono::steady_clock::now();

    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    std::cout << "Completed " << ITERATIONS << " updates in " << ms << " ms\n";
    return 0;
}