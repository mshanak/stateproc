#include "../include/SDMBNLocal.h"
#include "Eigen-3.3/Eigen/Core"
#include "Eigen-3.3/Eigen/QR"
#include "helpers.h"
#include "spline.h"
#include "json/json.h"
#include <SDMBN.h>
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <sys/socket.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <csignal>
#include <mutex>
#include <unordered_map>
#include <vector>

#include "../include/path_planner_states_fn.h"
#include "../include/CarsAppStatistic.h"
#include "../include/cli_helpers.h"
// for convenience
using nlohmann::json;
using std::string;
using std::vector;

extern int PROC_enabled_response_caching;
const double MAX_SPEED = 49.5;
const double MAX_ACC = .224;
const double SAFETY_DISTANCE = 50;
const double GUARD_DISTANCE = 30;
int pkt_recived_count = 0;
int cached_responses = 0, calculated_responses = 0;
volatile sig_atomic_t keepRunning = 1;

// Car cache for responses
struct CarCache {
  std::string cached_message;
  std::chrono::time_point<std::chrono::system_clock> cached_message_time;
};
std::unordered_map<int, CarCache> car_message_cache;
std::mutex cache_mutex;

int cache_expiration_time_ms = 1000; // ms
/**
 * This variable is used to select the `last_messages` filtering method, the available options are:
 * 0: NO filtering,
 * 1: time based,
 * 2: lane change
 * 3: Random ,
 * 4: Distance
 * 5: FIFO
 */
int filtering_cars_position_type=0;
int filtering_cars_position_threshold=1000;

extern int PROC_enable_state_compression;

auto app_statistics = std::make_unique<CarsAppStatistic>(std::string("cars"),60);

void handleSignal(int signal) {
    if (signal == SIGINT || signal == SIGTERM || signal == SIGQUIT || signal == SIGKILL) {
        std::cout << "\nCaught signal, preparing to exit...\n";
        keepRunning = 0;
    }
}

int main(int argc, char *argv[]) {
    // Register the signal handler
    // std::signal(SIGINT, handleSignal);







    std::string server_ip = "0.0.0.0"; // Default IP
    parseArgument(argc, argv, "--ip", server_ip, server_ip);


    int server_port = 4567;            // Default port
    parseArgument(argc, argv, "--port", server_port, server_port);

    int exp_id = 50;
    parseArgument(argc, argv, "--expirement_id", exp_id, exp_id);

    int exp_duration = 50;
    parseArgument(argc, argv, "--duration", exp_duration, exp_duration);

    parseArgument(argc, argv,  "--enable-state-compression", PROC_enable_state_compression, PROC_enable_state_compression);
    parseArgument(argc, argv,  "--filter-method", filtering_cars_position_type, filtering_cars_position_type);
    parseArgument(argc, argv,  "--filter-threshold", filtering_cars_position_threshold, filtering_cars_position_threshold);


    std::cout << "Server running on: " << server_ip << ":" << server_port <<std::endl;
    std::cout << "EXP_ID= " << exp_id << std::endl;
    std::cout << "EXP_duration= " << exp_duration << std::endl;
    std::cout << "Enable State Compression: " << (PROC_enable_state_compression ? "true" : "false") << std::endl;
    std::cout << "Filtering Method: " << filtering_cars_position_type << std::endl;
    std::cout << "Filtering Threshold: " << filtering_cars_position_threshold << " ms" << std::endl;

    // Set up UDP socket
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        std::cerr << "Error: cannot create socket\n";
        return -1;
    }

    sockaddr_in server_addr;
    bzero(&server_addr, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(server_port);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        std::cerr << "Error: bind failed\n";
        close(sockfd);
        return -1;
    }

    std::cout << "Listening on port " << server_port << " (UDP)" << std::endl;

    // Load up map values
    vector<double> map_waypoints_x;
    vector<double> map_waypoints_y;
    vector<double> map_waypoints_s;
    vector<double> map_waypoints_dx;
    vector<double> map_waypoints_dy;

    string map_file_ = "../data/highway_map.csv";
    double max_s = 6945.554;
    std::ifstream in_map_(map_file_.c_str(), std::ifstream::in);
    string line;
    while (getline(in_map_, line)) {
        std::istringstream iss(line);
        double x; double y; float s; float d_x; float d_y;
        iss >> x; iss >> y; iss >> s; iss >> d_x; iss >> d_y;
        map_waypoints_x.push_back(x);
        map_waypoints_y.push_back(y);
        map_waypoints_s.push_back(s);
        map_waypoints_dx.push_back(d_x);
        map_waypoints_dy.push_back(d_y);
    }
    app_statistics->setExperimentId(exp_id);
    app_statistics->setExperimentDuration(exp_duration);

    // Initialize SDMBN
    SDMBNLocals locals;
    bzero(&locals, sizeof(locals));
    locals.put_perflow = &planner_local_put_perflow;
    locals.delete_all_flows = &planner_local_del_multiflow;
    locals.delete_multiflow = &planner_local_del_multiflow;
    locals.delete_perflow = &planner_local_del_perflow;
    locals.local_get_perflow_keys_info = &planner_local_get_perflow_keys_info;
    locals.local_prepare_flows_for_transfer = &planner_local_prepare_flows_for_transfer;
    locals.send_prepared_states = &planner_local_send_prepared_states;
    locals.track_prepared_states = &local_track_prepared_states;
    locals.handle_batch_Ack=&local_handle_batch_Ack;
    locals.prepare_and_send_states=&local_prepare_and_send_states;
    locals.send_ack_to_controller=1;
    sdmbn_init(&locals);

    int lane = 1;
    double ref_vel = 0.0;

    // Buffer for receiving data
    const int BUF_LEN = 65536;
    char buffer[BUF_LEN];

    while (keepRunning) {
        app_statistics->checkStopCondition();
        sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        ssize_t recv_len = recvfrom(sockfd, buffer, BUF_LEN - 1, 0, (struct sockaddr *)&client_addr, &client_len);
        if (recv_len < 0) {
            if (errno == EINTR && !keepRunning) break; // Interrupted by signal
            std::cerr << "recvfrom error\n";
            continue;
        }

        buffer[recv_len] = '\0';
        pkt_recived_count++;
        auto start_time = std::chrono::high_resolution_clock::now();
        auto start_timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(start_time.time_since_epoch()).count();

        bool calculation_needed = true;


        std::string data_str(buffer);
        std::string s = hasData(data_str); // Reuse the hasData function from your original code
        if (s == "") {
            // If no data or unexpected format, ignore or send a default response
            continue;
        }

        int car_id = extractCarId(s);
        // std::cout<<"CarID: "<< car_id <<std::endl;
        if(car_id < 0){
            continue;
        }

        auto json_d = json::parse(s);
        string event = json_d[0].get<string>();

        if (event == "telemetry") {
            CarData car_data = CarData::fromJson(json_d[1]);


            if (pkt_recived_count % 10 == 0) {
              std::cout << "[States Statistics] count:" << planner_get_number_of_states() << std::endl;
              std::cout << "[Packets Statistics] Received:" << pkt_recived_count
                        << " calculated:" << calculated_responses
                        << " cached:" << cached_responses
                        << " PROC_enabled_response_caching=" << PROC_enabled_response_caching
                        << std::endl;
            }

            int prev_size = car_data.previous_path_x.size();
            if (prev_size > 0) {
                car_data.car_s = car_data.end_path_s;
            }

            // Prediction and behavior planning logic (same as before)
            bool car_ahead_in_guard_distance = false;
            bool car_ahead_in_safety_distance = false;
            bool car_left_in_guard_distance = false;
            bool car_left_in_safety_distance = false;
            bool car_right_in_guard_distance = false;
            bool car_right_in_safety_distance = false;

            double distance_to_current_lane_closest_ahead = 9999;
            double distance_to_left_lane_closest_ahead = 9999;
            double distance_to_right_lane_closest_ahead = 9999;
            double speed_current_lane = -1;
            double speed_left_lane = -1;
            double speed_right_lane = -1;

            for (int i = 0; i < car_data.sensor_fusion.size(); i++) {
                float d = car_data.sensor_fusion[i][6];
                int car_lane = -1;
                if (d > 0 && d < 4) { car_lane = 0; }
                else if (d > 4 && d < 8) { car_lane = 1; }
                else if (d > 8 && d < 12) { car_lane = 2; }

                if (car_lane < 0) continue;

                double vx = car_data.sensor_fusion[i][3];
                double vy = car_data.sensor_fusion[i][4];
                double check_speed = sqrt(vx * vx + vy * vy);
                double check_car_s = car_data.sensor_fusion[i][5];
                check_car_s += ((double)prev_size * 0.02 * check_speed);

                double distance = check_car_s - car_data.car_s;
                if (car_lane == lane) {
                    if (check_car_s > car_data.car_s) {
                        if (distance < GUARD_DISTANCE) {
                            car_ahead_in_guard_distance = true;
                        } else if (distance < SAFETY_DISTANCE) {
                            car_ahead_in_safety_distance = true;
                            if (distance < distance_to_current_lane_closest_ahead) {
                                distance_to_current_lane_closest_ahead = distance;
                                speed_current_lane = check_speed / 1.6 * 3600 / 1000;
                            }
                        }
                    }
                } else if (car_lane - lane == -1) { // left
                    if (car_data.car_s - GUARD_DISTANCE < check_car_s && car_data.car_s + GUARD_DISTANCE > check_car_s) {
                        car_left_in_guard_distance = true;
                    } else if (check_car_s > car_data.car_s && distance < SAFETY_DISTANCE) {
                        car_left_in_safety_distance = true;
                        if (distance < distance_to_left_lane_closest_ahead) {
                            distance_to_left_lane_closest_ahead = distance;
                            speed_left_lane = check_speed / 1.6 * 3600 / 1000;
                        }
                    }
                } else if (car_lane - lane == 1) { // right
                    if (car_data.car_s - GUARD_DISTANCE < check_car_s && car_data.car_s + GUARD_DISTANCE > check_car_s) {
                        car_right_in_guard_distance = true;
                    } else if (check_car_s > car_data.car_s && distance < SAFETY_DISTANCE) {
                        car_right_in_safety_distance = true;
                        if (distance < distance_to_right_lane_closest_ahead) {
                            distance_to_right_lane_closest_ahead = distance;
                            speed_right_lane = check_speed / 1.6 * 3600 / 1000;
                        }
                    }
                }
            }

            double cost_keep_lane;
            if (car_ahead_in_guard_distance) {
                cost_keep_lane = 0.9;
            } else if (car_ahead_in_safety_distance) {
                cost_keep_lane = 1 - (MAX_SPEED - speed_current_lane) / MAX_SPEED;
            } else {
                if (lane == 1) {
                    cost_keep_lane = 0;
                } else {
                    cost_keep_lane = 0.1;
                }
            }

            double cost_change_left;
            if (car_left_in_guard_distance) {
                cost_change_left = 1;
            } else if (lane == 0) {
                cost_change_left = 1;
            } else if (car_left_in_safety_distance) {
                cost_change_left = 1 - (MAX_SPEED - speed_left_lane) / MAX_SPEED;
            } else {
                if (lane == 2) {
                    cost_change_left = 0;
                } else {
                    cost_change_left = 0.2;
                }
            }

            double cost_change_right;
            if (car_right_in_guard_distance) {
                cost_change_right = 1;
            } else if (lane == 2) {
                cost_change_right = 1;
            } else if (car_right_in_safety_distance) {
                cost_change_right = 1 - (MAX_SPEED - speed_right_lane) / MAX_SPEED;
            } else {
                if (lane == 0) {
                    cost_change_right = 0;
                } else {
                    cost_change_right = 0.3;
                }
            }

            // Behavior
            if (cost_keep_lane < cost_change_left && cost_keep_lane < cost_change_right) {
                if (car_ahead_in_guard_distance) {
                    ref_vel -= MAX_ACC;
                } else if (car_ahead_in_safety_distance) {
                    if (ref_vel < speed_current_lane) { ref_vel += MAX_ACC; } else { ref_vel -= MAX_ACC; }
                } else {
                    if (ref_vel < MAX_SPEED) { ref_vel += MAX_ACC; }
                }
            } else if (cost_change_left < cost_keep_lane && cost_change_left < cost_change_right) {
                lane--;
            } else if (cost_change_right < cost_keep_lane && cost_change_right < cost_change_left) {
                lane++;
            }

            // Trajectory Generation
            vector<double> ptsx;
            vector<double> ptsy;
            double ref_x = car_data.car_x;
            double ref_y = car_data.car_y;
            double ref_yaw = deg2rad(car_data.car_yaw);

            if (prev_size < 2) {
                double prev_car_x = car_data.car_x - cos(car_data.car_yaw);
                double prev_car_y = car_data.car_y - sin(car_data.car_yaw);
                ptsx.push_back(prev_car_x);
                ptsx.push_back(car_data.car_x);
                ptsy.push_back(prev_car_y);
                ptsy.push_back(car_data.car_y);
            } else {
                ref_x = car_data.previous_path_x[prev_size - 1];
                ref_y = car_data.previous_path_y[prev_size - 1];
                double ref_x_prev = car_data.previous_path_x[prev_size - 2];
                double ref_y_prev = car_data.previous_path_y[prev_size - 2];
                ref_yaw = atan2(ref_y - ref_y_prev, ref_x - ref_x_prev);
                ptsx.push_back(ref_x_prev);
                ptsx.push_back(ref_x);
                ptsy.push_back(ref_y_prev);
                ptsy.push_back(ref_y);
            }

            vector<double> next_wp0 = getXY(car_data.car_s + 30, (2 + 4 * lane), map_waypoints_s, map_waypoints_x, map_waypoints_y);
            vector<double> next_wp1 = getXY(car_data.car_s + 60, (2 + 4 * lane), map_waypoints_s, map_waypoints_x, map_waypoints_y);
            vector<double> next_wp2 = getXY(car_data.car_s + 90, (2 + 4 * lane), map_waypoints_s, map_waypoints_x, map_waypoints_y);

            ptsx.push_back(next_wp0[0]);
            ptsx.push_back(next_wp1[0]);
            ptsx.push_back(next_wp2[0]);
            ptsy.push_back(next_wp0[1]);
            ptsy.push_back(next_wp1[1]);
            ptsy.push_back(next_wp2[1]);

            for (int i = 0; i < ptsx.size(); i++) {
                double shift_x = ptsx[i] - ref_x;
                double shift_y = ptsy[i] - ref_y;
                ptsx[i] = (shift_x * cos(0 - ref_yaw) - shift_y * sin(0 - ref_yaw));
                ptsy[i] = (shift_x * sin(0 - ref_yaw) + shift_y * cos(0 - ref_yaw));
            }

            tk::spline s;
            s.set_points(ptsx, ptsy);

            vector<double> next_x_vals;
            vector<double> next_y_vals;
            for (int i = 0; i < car_data.previous_path_x.size(); i++) {
                next_x_vals.push_back(car_data.previous_path_x[i]);
                next_y_vals.push_back(car_data.previous_path_y[i]);
            }

            double target_x = 30.0;
            double target_y = s(target_x);
            double target_dist = sqrt(target_x * target_x + target_y * target_y);
            double x_add_on = 0;
            for (int i = 1; i <= 50 - car_data.previous_path_x.size(); i++) {
                double N = (target_dist / (0.02 * ref_vel / 2.24));
                double x_point = x_add_on + (target_x) / N;
                double y_point = s(x_point);
                x_add_on = x_point;
                double x_ref = x_point;
                double y_ref = y_point;
                x_point = (x_ref * cos(ref_yaw) - y_ref * sin(ref_yaw));
                y_point = (x_ref * sin(ref_yaw) + y_ref * cos(ref_yaw));
                x_point += ref_x;
                y_point += ref_y;
                next_x_vals.push_back(x_point);
                next_y_vals.push_back(y_point);
            }

            json msgJson;
            msgJson["next_x"] = next_x_vals;
            msgJson["next_y"] = next_y_vals;
            auto msg = "42[\"control\"," + msgJson.dump() + "]";

            // Add or update planner state
            car_data.lane=lane;
            planner_add_or_update_client_state(client_addr, server_addr, (new CarData(car_data)), 0);

            auto end_timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(
                                     std::chrono::high_resolution_clock::now().time_since_epoch())
                                     .count();
            app_statistics->addPktTimeStamp(start_timestamp, end_timestamp);

        } else {
            // Handle "manual" or other events if needed
            // std::cout << "No processed." << std::endl;

            std::string msg = "42[\"manual\",{}]";
            sendto(sockfd, msg.data(), msg.size(), 0, (struct sockaddr *)&client_addr, client_len);
        }
    }

    close(sockfd);
    std::cout << "Server shutting down." << std::endl;
    return 0;
}
