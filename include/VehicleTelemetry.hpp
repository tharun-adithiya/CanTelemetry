#include "FrameDecoder.hpp"  //To access the powertrainData and SteeringPedalData struct.
#include<mutex>
class  VehicleTelemetry
{
    private:
        SteeringPedalData sp;
        PowertrainData pt;
        int screenHeight;
        int screenWidth;
        
        public:
        std::mutex mtx;  //Mutex is required to prevent data race. It prevents conditions where the worker thread writes into spData or PtData at the same instance main thread tries to read from it.
        VehicleTelemetry(int screenHeight, int screenWidth):screenHeight(screenHeight),screenWidth(screenWidth)
        {}
        VehicleTelemetry(SteeringPedalData sp, PowertrainData pt): sp(sp),pt(pt)
        {}
        void render();
        SteeringPedalData& getSteeringPedalDataReference() {return sp;}
        PowertrainData& getPowertrainDataReference() {return pt;}
};