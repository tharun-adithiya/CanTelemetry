#include "CanSocket.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <linux/can.h>
#include <poll.h>
#include <termios.h>
#include <thread>
#include <unistd.h>

struct TerminalModeGuard
{
    struct termios orig{}; //This struct holds all driver settings. Initial with null to store terminal's orginal configuration, so that we can restore it later.
    bool active{false};  //A flag to check if the terminal is modified or not
    TerminalModeGuard()
    {
        if(tcgetattr(STDIN_FILENO, &orig)==0) //reads current terminal attributes into orig.
        {
            struct termios raw=orig;  //copy to keep the original intact
            raw.c_lflag&=~(ICANON | ECHO);
            raw.c_cc[VMIN]=0; //return even if there are 0 bytes
            raw.c_cc[VTIME]=0; // //polling read
            if(tcsetattr(STDIN_FILENO,TCSANOW,&raw)==0) active =true;
        }
    }
    ~TerminalModeGuard()
    {
        if(active) tcsetattr(STDIN_FILENO,TCSANOW,&orig);
    }
};

struct SimState
{
    float rpm{800.0f};
    float speed_kmh{0.0f};
    float coolant_c{75.0f};
    float steering_deg{0.0f};
    float throttle{0.0f}; // 0..100 Throttle percentage
    float brake{0.0f};    // 0..100 Break percentage
    uint8_t gear{0};      // 0:P, 1:R, 2:N, 3:D
    bool check_engine{false};
    bool transmission_fault{false};
    bool abs_active{false};
};

static struct can_frame encodePowertrain(const SimState& s)
{
    struct can_frame f{};
    f.can_id=0x100;
    f.can_dlc=5;
    uint16_t rpm = static_cast<uint16_t>(std::clamp(s.rpm,0.0f,8000.0f));
    f.data[0]= static_cast<uint8_t>((rpm>>8)&0xFF);
    f.data[1]=static_cast<uint8_t>(rpm & 0xFF);
    f.data[2]=static_cast<uint8_t>(std::clamp(s.speed_kmh,0.0f,220.0f));
    f.data[3]=static_cast<uint8_t>(std::clamp(s.coolant_c+40.0f,0.0f,255.0f));

    uint8_t flags=0;
    if(s.check_engine) flags |=0x01;
    if(s.transmission_fault) flags |= 0x02;
    if(s.abs_active) flags |= 0x04;
    f.data[4]=flags;
     
    return f;
}
static struct can_frame encodeSteeringPedal(const SimState& s)
{
    struct can_frame f{};
    f.can_id = 0x200;
    f.can_dlc = 5;

    int16_t raw_angle = static_cast<int16_t>(std::clamp(s.steering_deg * 10.0f, -5400.0f, 5400.0f));
    f.data[0] = static_cast<uint8_t>((raw_angle >> 8) & 0xFF);
    f.data[1] = static_cast<uint8_t>(raw_angle & 0xFF);
    f.data[2] = static_cast<uint8_t>(std::clamp(s.throttle, 0.0f, 100.0f));
    f.data[3] = static_cast<uint8_t>(std::clamp(s.brake, 0.0f, 100.0f));
    f.data[4] = s.gear;

    return f;
}

int main()
{
    CanSocket can;
    if (!can.open("vcan0"))
    {
        std::cerr << "[Sim] Failed to open vcan0\n";
        return 1;
    }

    TerminalModeGuard term;
    SimState s;

    std::cout << "=== CanTelemetry WASD Engine Simulator [vcan0 @ 50Hz] ===\n"
              << "  W / S     : Throttle / Brake\n"
              << "  A / D     : Steer Left / Right\n"
              << "  P/R/N/G   : Gear (P, R, N, D)\n"
              << "  C         : Toggle Check Engine fault\n"
              << "  Q         : Quit\n\n";

    constexpr float dt = 0.02f; // 50 Hz
    bool running = true;

    while (running)
    {
        auto tick_start = std::chrono::steady_clock::now();

        bool w_pressed = false;
        bool s_pressed = false;
        bool a_pressed = false;
        bool d_pressed = false;

        // Drain all pending keypresses without blocking
        struct pollfd pfd{STDIN_FILENO, POLLIN, 0};
        while (poll(&pfd, 1, 0) > 0 && (pfd.revents & POLLIN)) //Using poll makes the readiness check explicit
        {
            char ch = 0;
            if (read(STDIN_FILENO, &ch, 1) != 1) break; //exits on short/error reads

            switch (ch)
            {
                case 'w': case 'W': w_pressed = true; break;
                case 's': case 'S': s_pressed = true; break;
                case 'a': case 'A': a_pressed = true; break;
                case 'd': case 'D': d_pressed = true; break;
                case 'p': case 'P': s.gear = 0; break;
                case 'r': case 'R': s.gear = 1; break;
                case 'n': case 'N': s.gear = 2; break;
                case 'g': case 'G': s.gear = 3; break; // 'G' for Drive since 'D' is steer right
                case 'c': case 'C': s.check_engine = !s.check_engine; break;
                case 'q': case 'Q': running = false; break;
                default: break;
            }
        }

        // Pedals ramp smoothly and decay when released
        s.throttle = w_pressed ? std::min(100.0f, s.throttle + 200.0f * dt)
                               : std::max(0.0f, s.throttle - 180.0f * dt);
        s.brake    = s_pressed ? std::min(100.0f, s.brake + 250.0f * dt)
                               : std::max(0.0f, s.brake - 220.0f * dt);

        // Steering turns and gently self-centers
        if (a_pressed)      s.steering_deg = std::max(-450.0f, s.steering_deg - 180.0f * dt);
        else if (d_pressed) s.steering_deg = std::min(450.0f, s.steering_deg + 180.0f * dt);
        else
        {
            if (s.steering_deg > 0.0f)      s.steering_deg = std::max(0.0f, s.steering_deg - 120.0f * dt);
            else if (s.steering_deg < 0.0f) s.steering_deg = std::min(0.0f, s.steering_deg + 120.0f * dt);
        }

        // Simple drivetrain physics
        if (s.gear == 3) // Drive
        {
            float accel = (s.throttle / 100.0f) * 35.0f - (s.brake / 100.0f) * 65.0f - 3.5f;
            s.speed_kmh = std::clamp(s.speed_kmh + accel * dt, 0.0f, 220.0f);
            float target_rpm = 800.0f + (s.speed_kmh / 220.0f) * 6500.0f + (s.throttle * 6.0f);
            s.rpm += (target_rpm - s.rpm) * 6.0f * dt;
        }
        else if (s.gear == 1) // Reverse
        {
            float accel = (s.throttle / 100.0f) * 18.0f - (s.brake / 100.0f) * 55.0f - 4.0f;
            s.speed_kmh = std::clamp(s.speed_kmh + accel * dt, 0.0f, 45.0f);
            float target_rpm = 850.0f + (s.speed_kmh / 45.0f) * 3200.0f;
            s.rpm += (target_rpm - s.rpm) * 6.0f * dt;
        }
        else // Park or Neutral: free-rev engine, coast speed to 0
        {
            s.speed_kmh = std::max(0.0f, s.speed_kmh - ((s.brake / 100.0f) * 60.0f + 5.0f) * dt);
            float target_rpm = 800.0f + (s.throttle / 100.0f) * 6800.0f;
            s.rpm += (target_rpm - s.rpm) * 8.0f * dt;
        }

        // ABS triggers on hard braking at speed
        s.abs_active = (s.brake > 70.0f && s.speed_kmh > 15.0f);

        // Coolant warms up under load and cools toward 88°C
        float target_temp = 85.0f + (s.rpm / 8000.0f) * 28.0f;
        s.coolant_c += (target_temp - s.coolant_c) * 0.08f * dt;

        can.writeFrame(encodePowertrain(s));
        can.writeFrame(encodeSteeringPedal(s));

        const char gear_char = (s.gear == 0 ? 'P' : s.gear == 1 ? 'R' : s.gear == 2 ? 'N' : 'D');
        std::cout << "\rGear: " << gear_char
                  << " | RPM: " << static_cast<int>(s.rpm) << "   "
                  << " | Spd: " << static_cast<int>(s.speed_kmh) << " km/h  "
                  << " | Str: " << static_cast<int>(s.steering_deg) << "°   "
                  << " | Thr: " << static_cast<int>(s.throttle) << "%  "
                  << " | Brk: " << static_cast<int>(s.brake) << "%  "
                  << std::flush;

        std::this_thread::sleep_until(tick_start + std::chrono::milliseconds(20));
    }

    std::cout << "\n[Sim] Stopped.\n";
    return 0;
}