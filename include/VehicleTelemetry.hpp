#include "FrameDecoder.hpp"  //To access the powertrainData and SteeringPedalData struct.
#include<mutex>
#include<atomic>
class  VehicleTelemetry
{
    
    private:
    #ifdef USE_LOCK_FREE
        struct State   //To make sure that the states occupies different cache lines.
        {
            SteeringPedalData sp;
            PowertrainData pt;
        };
        std::atomic<int> activeIdx{0};
        State  stateBuffer [2];
    #else
        SteeringPedalData sp;
        PowertrainData pt;
        std::mutex mtx;  //Mutex is required to prevent data race. It prevents conditions where the worker thread writes into spData or PtData at the same instance main thread tries to read from it.
    #endif
        
        public:
        std::pair<PowertrainData,SteeringPedalData> consumeSnapshot();
        int screenHeight;
        int screenWidth;
        VehicleTelemetry(int screenHeight, int screenWidth):screenHeight(screenHeight),screenWidth(screenWidth)
        {}
        void updateTelemetryData(const struct can_frame& frame);
        void render();
        /*SteeringPedalData& getSteeringPedalDataReference() {return sp;}
        PowertrainData& getPowertrainDataReference() {return pt;}*/
};