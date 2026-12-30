#include "FrameDecoder.hpp"  //To access the powertrainData and SteeringPedalData struct.
#include<mutex>
#include<atomic>
class  VehicleTelemetry
{
    
    private:
    #ifdef USE_LOCK_FREE
        struct alignas(64) State   //To make sure that the states occupies different cache lines.
        {
            SteeringPedalData sp;
            PowertrainData pt;
        };
        static constexpr uint8_t INDEX_MASK = 0x03;
        static constexpr uint8_t DIRTY_BIT=0x04;
        State  stateBuffer [3];
        State producerState{}; //Worker only state
        int writeIdx{1};
        int readIdx{0}; //consumer only state
        std::atomic<uint8_t> sharedState{2}; //shared handoff start. Starts at index 2, clean
    #else
        SteeringPedalData sp;
        PowertrainData pt;
        std::mutex mtx;  //Mutex is required to prevent data race. It prevents conditions where the worker thread writes into spData or PtData at the same instance main thread tries to read from it.
    #endif
    #ifdef USE_LOCK_FREE
        const State& acqLatestState();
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