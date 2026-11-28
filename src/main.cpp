#include "CanSocket.hpp"
#include "FrameDecoder.hpp"
#include "VehicleTelemetry.hpp"
#include <iostream>
#include <iomanip>
#include<mutex>
#include<atomic>
#include<thread>
#include "raylib.h"
/*struct  VehicleTelemetry
{
    SteeringPedalData spData;
    PowertrainData ptData;
    std::mutex mtx;  //Mutex is required to prevent data race. It prevents conditions where the worker thread writes into spData or PtData at the same instance main thread tries to read from it.
};*/

static VehicleTelemetry g_telemetry(400,800);
static std::atomic<bool> g_running=true; //It is atomic in-order to prevent 02 compiler optimizations.

//Background worker thread: It ingests CAN frames without blocking the Raylib render loop
void CanListenerWorker()
{
    CanSocket can;
    if(!can.open("vcan0"))
    {
        std::cerr<<"[Worker] failed to bind to vcan0\n";
        return;
    }
    struct can_frame frame; 
    while(g_running)
    {
        if(can.readFrame(frame))
        {
            std::lock_guard<std::mutex> lock(g_telemetry.mtx);  //Locks the telemetry data. It prevents writing data at the same time read occurs.
            FrameDecoder::decodePowertrain(frame,g_telemetry.getPowertrainDataReference());
            FrameDecoder::decodeSteeringPedal(frame,g_telemetry.getSteeringPedalDataReference());
        }
    }
}

int main()
{
    const int screenWidth=800;
    const int screenHeight=400;
    InitWindow(screenWidth,screenHeight,"Vehicle Digital Instrumental Cluster [vcan0]");
    SetTargetFPS(60);

    std::thread listener_thread(CanListenerWorker);

    while(!WindowShouldClose())
    {
        //Get latest telemetry data
        /*PowertrainData pt;
        SteeringPedalData sp;
        {
            std::lock_guard<std::mutex> lock(g_telemetry.mtx);
            pt=g_telemetry.getPowertrainDataReference();
            sp=g_telemetry.getSteeringPedalDataReference();
        }*/
         
        //Rendering frame
        BeginDrawing();
        g_telemetry.render();
        EndDrawing();
    }

    g_running = false;
    CloseWindow();

    if(listener_thread.joinable())
    {
        listener_thread.detach();
    }

    return 0;
}
