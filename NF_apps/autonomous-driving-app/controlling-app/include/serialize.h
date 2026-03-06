#include <json/json.h>

#ifndef SERIALIZE_H
#define SERIALIZE_H

#include <array>
#include <netinet/in.h>  // For struct in6_addr
#include <arpa/inet.h>   // For inet_ntop
#include <string.h>      // For string functions

#include <iostream>
#include <iomanip>
#include <cstring>
// #include "car_data.h"
#include "path_planner_state.h"
// #include "../include/follower_states.h"

// Function to add an IPv6 address to a JSON object
void json_add_in6_addr(json_object* jobj, const char* key, struct in6_addr addr);

// Function to add a 16-element double array to a JSON object
void json_add_array(json_object* jobj, const char* key, const std::array<double, 16>& arr);

// Function to add a 9-element double array to a JSON object
void json_add_array(json_object* jobj, const char* key, const std::array<double, 9>& arr);

// Function to add a 7-element double array to a JSON object
void json_add_array(json_object* jobj, const char* key, const std::array<double, 7>& arr);


// Function to add a robot state to a JSON object
void json_add_robot_state(json_object* jstate, const CarData* state);

// Function to serialize the PathPlannerState structure
// char* planner_serialize_state(const PathPlannerState* state, std::vector<CarPosition*> last_messages,bool enable_sparse_representation,int msgid);
char* planner_serialize_state(const PathPlannerState* state, std::vector<CarPosition*> last_messages,bool enable_compression,bool enable_sparse_representation, int msgid);
// Function to deserialize a buffer into a PathPlannerState structure
PathPlannerState planner_deserialize_state(const char *buffer);



#endif // SERIALIZE_H
