#ifndef CARDATA_H
#define CARDATA_H

#include <vector>
#include <string>
#include "car_position.h"
#include "nlohmann/json.hpp"

using nlohmann::json;

class CarData
{
public:
    // Car ID
    int ID;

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

    time_t timestamp;

    int lane;
    // Previous Path Data given to the Planner
    // Note: Return the previous list but with processed points removed, can be a nice tool to show how far along
    // the path has processed since last time.
    // "previous_path_x": The previous list of x points previously given to the simulator
    std::vector<double> previous_path_x;
    // "previous_path_y": The previous list of y points previously given to the simulator
    std::vector<double> previous_path_y;

    // Previous Path's end s and d values
    // "end_path_s": The previous list's last point's frenet s value
    double end_path_s;
    // "end_path_d": The previous list's last point's frenet d value
    double end_path_d;

    // Sensor Fusion Data, a list of all other car's attributes on the same side of the road.
    // "sensor_fusion": A 2d vector of cars and then that car's [car's unique ID, car's x position in map coordinates,
    // car's y position in map coordinates, car's x velocity in m/s, car's y velocity in m/s, car's s position in frenet coordinates,
    // car's d position in frenet coordinates]
    std::vector<std::vector<double> > sensor_fusion;

    // Next Path Values
    // The car uses a perfect controller and will visit every (x,y) point it receives in the list every 0.02 seconds.
    // The units for the (x,y) points are in meters, and the spacing of the points determines the speed of the car.
    std::vector<double> next_x;
    std::vector<double> next_y;

    // Constructor
    CarData() {}

    // Method to populate the path data
    void setPath(const std::vector<double> &x_coords, const std::vector<double> &y_coords)
    {
        next_x = x_coords;
        next_y = y_coords;
    }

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

    // Method to set previous path data
    void setPreviousPath(const std::vector<double> &prev_x, const std::vector<double> &prev_y, double end_s, double end_d)
    {
        previous_path_x = prev_x;
        previous_path_y = prev_y;
        end_path_s = end_s;
        end_path_d = end_d;
    }

    // Method to set sensor fusion data
    void setSensorFusionData(const std::vector<std::vector<double> > &sensor_data)
    {
        sensor_fusion = sensor_data;
    }

    // Static method to create a new CarData object from JSON
    static CarData fromJson(const json &j)
    {
        CarData data;
        if (j.contains("car_id"))
        {
            data.ID = j["car_id"];
        }
        else
        {
            data.ID = -1;
        }
        // Set localization data
        data.setLocalizationData(j["x"], j["y"], j["s"], j["d"], j["yaw"], j["speed"]);

        // Set previous path data
        std::vector<double> prev_path_x = j["previous_path_x"].get<std::vector<double> >();
        std::vector<double> prev_path_y = j["previous_path_y"].get<std::vector<double> >();
        data.setPreviousPath(prev_path_x, prev_path_y, j["end_path_s"], j["end_path_d"]);

        // Set sensor fusion data
        data.setSensorFusionData(j["sensor_fusion"].get<std::vector<std::vector<double> > >());
        data.timestamp=time(nullptr);
        return data;
    }

    CarPosition* toCarPosition(){
        CarPosition* carPosition=new CarPosition();
        carPosition->car_x=car_x;
        carPosition->car_y=car_y;
        carPosition->car_s=car_s;
        carPosition->car_d=car_d;
        carPosition->car_yaw=car_yaw;
        carPosition->car_speed=car_speed;
        carPosition->lane=lane;
        carPosition->time=timestamp;
         return carPosition;
    }
};

#endif
