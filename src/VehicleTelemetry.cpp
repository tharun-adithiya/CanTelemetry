#include "VehicleTelemetry.hpp"
#include "raylib.h"
#include "cmath"
void VehicleTelemetry::render()
{
    ClearBackground(Color{18,20,24,255}); //sets background color

    DrawRectangle(0,0,screenHeight,40,Color{28,32,38,255}); //Top bar to display status
    DrawText("VEHICLE BUS: ACTIVE [vcan0]",20,12,16,GREEN);
    //Gear Indicator
    char gearStr[2]={sp.gear,'\0'}; 
    //DrawRectangle(screenHeight/2-50,6,50,28,Color{45, 52, 63, 255});
    DrawText(gearStr,screenWidth/2-6,10,20,(sp.gear=='P'?RED: (sp.gear=='D'?GREEN: SKYBLUE)));
    // Warning Lamps
    if (pt.check_engine) {
        //DrawRectangle(screenWidth - 220, 8, 90, 24, Color{180, 40, 40, 255});
        DrawText("CHECK ENG", screenWidth - 212, 14, 12, WHITE);
    }
    if (pt.abs_active) {
        DrawRectangle(screenWidth - 110, 8, 90, 24, Color{220, 140, 20, 255});
        DrawText("ABS ACTIVE", screenWidth - 105, 14, 12, BLACK);
    }
    //Left Gauge. Tachometer
    Vector2 tachCenter = { 240, 260 };
    float tachRadius = 140.0f;
    DrawCircleLines(tachCenter.x, tachCenter.y, tachRadius, DARKGRAY);
    DrawCircleSector(tachCenter, tachRadius, 135.0f, 405.0f, 36, Color{30, 35, 45, 255});
    // Redline zone (6000 to 8000 RPM)
    DrawCircleSector(tachCenter, tachRadius, 337.5f, 405.0f, 16, Color{150, 30, 30, 180});
    
    // RPM Needle Calculation (0 to 8000 RPM mapped from 135 deg to 405 deg)
    float rpmRatio = fminf(fmaxf((float)pt.rpm / 8000.0f, 0.0f), 1.0f);
    float tachAngle = (135.0f + rpmRatio * 270.0f) * (PI / 180.0f);
    Vector2 tachNeedle = {
        tachCenter.x + cosf(tachAngle) * (tachRadius - 15),
        tachCenter.y + sinf(tachAngle) * (tachRadius - 15)
    };
    DrawLineEx(tachCenter, tachNeedle, 4.0f, RED);
    DrawCircle(tachCenter.x, tachCenter.y, 8, WHITE);
    DrawText(TextFormat("%d RPM", pt.rpm), tachCenter.x - 45, tachCenter.y + 50, 18, RAYWHITE);
    // Right Gauge. Speedometer
    Vector2 speedCenter = { 560, 260 };
    float speedRadius = 140.0f;
    DrawCircleLines(speedCenter.x, speedCenter.y, speedRadius, DARKGRAY);
    DrawCircleSector(speedCenter, speedRadius, 135.0f, 405.0f, 36, Color{30, 35, 45, 255});
    
    // Speed Needle Calculation (0 to 220 km/h mapped from 135 deg to 405 deg)
    float speedRatio = fminf(fmaxf((float)pt.speed_kmh / 220.0f, 0.0f), 1.0f);
    float speedAngle = (135.0f + speedRatio * 270.0f) * (PI / 180.0f);
    Vector2 speedNeedle = {
        speedCenter.x + cosf(speedAngle) * (speedRadius - 15),
        speedCenter.y + sinf(speedAngle) * (speedRadius - 15)
    };
    DrawLineEx(speedCenter, speedNeedle, 4.0f, SKYBLUE);
    DrawCircle(speedCenter.x, speedCenter.y, 8, WHITE);
    DrawText(TextFormat("%d", pt.speed_kmh), speedCenter.x - 15, speedCenter.y + 50, 36, RAYWHITE);
    DrawText("KM/H", speedCenter.x - 20, speedCenter.y + 25, 14, GRAY);
    // Bottom Telemetry bar
    // Coolant Temp
    DrawText(TextFormat("COOLANT: %d°C", pt.coolant_temp_c), 50, 435, 16, (pt.coolant_temp_c > 105 ? RED : LIGHTGRAY));
    // Pedals (Horizontal Fuel/Throttle bars)
    DrawText("THROTTLE", 300, 425, 12, GRAY);
    DrawRectangle(370, 425, 100, 12, DARKGRAY);
    DrawRectangle(370, 425, sp.throttle_percent, 12, GREEN);
    DrawText("BRAKE", 300, 445, 12, GRAY);
    DrawRectangle(370, 445, 100, 12, DARKGRAY);
    DrawRectangle(370, 445, sp.brake_percent, 12, RED);
    // Steering Angle
    DrawText(TextFormat("STEERING: %.1f°", sp.steering_angle_deg), 540, 435, 16, LIGHTGRAY);

}
