#ifndef SERIALIZE_H
#define SERIALIZE_H
#include <json/json.h>

#include <array>
#include <netinet/in.h>  // For struct in6_addr
#include <arpa/inet.h>   // For inet_ntop
#include <string.h>      // For string functions


#include <iostream>
#include <iomanip>
#include <array>
#include <cstring>

#include "../include/robot_state.h"
#include "../include/follower_states.h"
#include <nlohmann/json.hpp>

using json = nlohmann::json;


// Function to add an IPv6 address to a JSON object
void json_add_in6_addr(json_object* jobj, const char* key, struct in6_addr addr);

// Function to add a 16-element double array to a JSON object
void json_add_array(json_object* jobj, const char* key, const std::array<double, 16>& arr);

// Function to add a 9-element double array to a JSON object
void json_add_array(json_object* jobj, const char* key, const std::array<double, 9>& arr);

// Function to add a 7-element double array to a JSON object
void json_add_array(json_object* jobj, const char* key, const std::array<double, 7>& arr);


// Function to add a robot state to a JSON object
void json_add_robot_state(json_object* jstate, const franka::RobotState* state);

// Function to serialize the FollowerState structure
char* follower_serialize_state(const FollowerState* state, int msgid);

// Function to deserialize a buffer into a FollowerState structure
FollowerState follower_deserialize_state(const char *buffer);


template <size_t N>
void json_to_array_inplace(const json& j, std::array<double, N>& arr) {
    for (size_t i = 0; i < N; ++i) {
        arr[i] = j[i].get<double>();
    }
}

template <size_t N>
void json_to_array_inplace(const json& j, std::array<double, N>& arr, size_t startIdx) {
    for (size_t i = 0; i < N; ++i) {
        arr[i] = j[i+startIdx].get<double>();
    }
}

void parse_robotstate_from_json_data(const std::string& json_str, franka::RobotState& robot_state);


#endif // SERIALIZE_H
