#ifndef CARPOSITION_H
#define CARPOSITION_H

#include <vector>
#include <string>
#include "nlohmann/json.hpp"

using nlohmann::json;

class CarPosition
{
public:
    // Main Car's Localization Data (No Noise)
    // "x": The car's x position in map coordinates
    double car_x;
    // "y": The car's y position in map coordinates
    double car_y;
    // "s": The car's s position in frenet coordinates
    double car_s;
    // "d": The car's d position in frenet coordinates
    double car_d;
    // "yaw": The car's yaw angle in the map
    double car_yaw;
    // "speed": The car's speed in MPH
    double car_speed;

    int lane;

    time_t time;

    // Constructor
    CarPosition() {}


    // Method to set localization data
    void setLocalizationData(double x, double y, double s, double d, double yaw, double speed)
    {
        car_x = x;
        car_y = y;
        car_s = s;
        car_d = d;
        car_yaw = yaw;
        car_speed = speed;
    }




    // Static method to create a new CarPosition object from JSON
    static CarPosition fromJson(const json &j)
    {
        CarPosition data;
        // Set localization data
        data.setLocalizationData(j["x"], j["y"], j["s"], j["d"], j["yaw"], j["speed"]);

        return data;
    }


    friend std::ostream& operator<<(std::ostream& os, const CarPosition& pos) {
    char time_buf[26];
    std::strftime(time_buf, sizeof(time_buf), "%a %b %d %H:%M:%S %Y", std::localtime(&pos.time));
    
    os << "CarPosition:\n"
       << "  car_x: " << pos.car_x << "\n"
       << "  car_y: " << pos.car_y << "\n"
       << "  car_s: " << pos.car_s << "\n"
       << "  car_d: " << pos.car_d << "\n"
       << "  car_yaw: " << pos.car_yaw << "\n"
       << "  car_speed: " << pos.car_speed << "\n"
       << "  lane: " << pos.lane << "\n"
       << "  time: " << time_buf << "\n"; // Formatted without trailing newline
    return os;
}


};

#endif
