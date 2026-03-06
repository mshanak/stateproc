#include <json-c/json.h>
#include "../include/path_planner_state.h"
#include <arpa/inet.h> // For inet_ntop



struct json_object* car_data_serialize(const CarData* car) {
    if (car == NULL) {
        return NULL;
    }

    struct json_object *car_obj = json_object_new_object();
    json_object_object_add(car_obj, "ID", json_object_new_int(car->ID));
    json_object_object_add(car_obj, "car_x", json_object_new_double(car->car_x));
    json_object_object_add(car_obj, "car_y", json_object_new_double(car->car_y));
    json_object_object_add(car_obj, "car_s", json_object_new_double(car->car_s));
    json_object_object_add(car_obj, "car_d", json_object_new_double(car->car_d));
    json_object_object_add(car_obj, "car_yaw", json_object_new_double(car->car_yaw));
    json_object_object_add(car_obj, "car_speed", json_object_new_double(car->car_speed));

    // Serialize previous path data
    struct json_object *prev_path_x = json_object_new_array();
    struct json_object *prev_path_y = json_object_new_array();
    for (size_t i = 0; i < car->previous_path_x.size(); i++) {
        json_object_array_add(prev_path_x, json_object_new_double(car->previous_path_x[i]));
    }
    for (size_t i = 0; i < car->previous_path_y.size(); i++) {
        json_object_array_add(prev_path_y, json_object_new_double(car->previous_path_y[i]));
    }
    json_object_object_add(car_obj, "previous_path_x", prev_path_x);
    json_object_object_add(car_obj, "previous_path_y", prev_path_y);

    // Add end path values
    json_object_object_add(car_obj, "end_path_s", json_object_new_double(car->end_path_s));
    json_object_object_add(car_obj, "end_path_d", json_object_new_double(car->end_path_d));

    // Serialize sensor fusion data
    struct json_object *sensor_fusion = json_object_new_array();
    for (const auto& sensor_data : car->sensor_fusion) {
        struct json_object *sensor_data_array = json_object_new_array();
        for (const auto& value : sensor_data) {
            json_object_array_add(sensor_data_array, json_object_new_double(value));
        }
        json_object_array_add(sensor_fusion, sensor_data_array);
    }
    json_object_object_add(car_obj, "sensor_fusion", sensor_fusion);

    // Serialize next path values
    struct json_object *next_x = json_object_new_array();
    struct json_object *next_y = json_object_new_array();
    for (size_t i = 0; i < car->next_x.size(); i++) {
        json_object_array_add(next_x, json_object_new_double(car->next_x[i]));
    }
    for (size_t i = 0; i < car->next_y.size(); i++) {
        json_object_array_add(next_y, json_object_new_double(car->next_y[i]));
    }
    json_object_object_add(car_obj, "next_x", next_x);
    json_object_object_add(car_obj, "next_y", next_y);

    return car_obj;
}

struct json_object* json_object_new_double_fmt(double d, const char *fmt)
    {
        char tmp[128];
               snprintf(tmp, 128, fmt, d);
               return(json_object_new_double_s(d, tmp));
    }

struct json_object* car_dataPosition_serialize(const CarPosition* car) {
    if (car == NULL) {
        return NULL;
    }

    struct json_object *car_obj = json_object_new_object();
    json_object_object_add(car_obj, "lane", json_object_new_int(car->lane));
    json_object_object_add(car_obj, "car_x", json_object_new_double(car->car_x));
    json_object_object_add(car_obj, "car_y", json_object_new_double(car->car_y));
    json_object_object_add(car_obj, "car_s", json_object_new_double(car->car_s));
    json_object_object_add(car_obj, "car_d", json_object_new_double(car->car_d));
    json_object_object_add(car_obj, "car_yaw", json_object_new_double(car->car_yaw));
    json_object_object_add(car_obj, "car_speed", json_object_new_double(car->car_speed));
    json_object_object_add(car_obj, "time", json_object_new_int64(car->time));
    return car_obj;
}


/*
* This function will serilize `CarPosition` object,
* It also implement sparse representation which will remove attributes which value=0.
* This will reduce the JSON size
*/
struct json_object* car_dataPosition_serialize_and_sparse(const CarPosition* car) {
    if (car == NULL) {
        return NULL;
    }

    struct json_object *car_obj = json_object_new_object();
    // json_object_object_add(car_obj, "ID", json_object_new_int(car->ID));
    if(car->lane>0) json_object_object_add(car_obj, "lane", json_object_new_int(car->lane));
    if(car->car_x>0) json_object_object_add(car_obj, "car_x", json_object_new_double_fmt(car->car_x, "%.4f"));
    if(car->car_y>0) json_object_object_add(car_obj, "car_y", json_object_new_double_fmt(car->car_y, "%.4f"));
    if(car->car_s>0) json_object_object_add(car_obj, "car_s", json_object_new_double_fmt(car->car_s, "%.4f"));
    if(car->car_d>0) json_object_object_add(car_obj, "car_d", json_object_new_double_fmt(car->car_d, "%.4f"));
    if(car->car_yaw>0) json_object_object_add(car_obj, "car_yaw", json_object_new_double_fmt(car->car_yaw, "%.4f"));
    if(car->car_speed>0) json_object_object_add(car_obj, "car_speed", json_object_new_double_fmt(car->car_speed, "%.4f"));
    if(car->time>0) json_object_object_add(car_obj, "time", json_object_new_int64(car->time));

    return car_obj;
}

struct json_object* car_dataPosition_serialize_and_compress(const CarPosition* car) {
    if (car == NULL) {
        return NULL;
    }

    struct json_object *car_obj = json_object_new_object();
    json_object_object_add(car_obj, "lane", json_object_new_int(car->lane));
    json_object_object_add(car_obj, "car_x", json_object_new_double_fmt(car->car_x, car->car_x==0?"%.1f":"%.4f"));
    json_object_object_add(car_obj, "car_y", json_object_new_double_fmt(car->car_y, car->car_y==0?"%.1f":"%.4f"));
    json_object_object_add(car_obj, "car_s", json_object_new_double_fmt(car->car_s,car->car_s==0?"%.1f":"%.4f"));
    json_object_object_add(car_obj, "car_d", json_object_new_double_fmt(car->car_d,car->car_d==0?"%.1f":"%.4f"));
    json_object_object_add(car_obj, "car_yaw", json_object_new_double_fmt(car->car_yaw,car->car_yaw==0?"%.1f":"%.4f"));
    json_object_object_add(car_obj, "car_speed", json_object_new_double_fmt(car->car_speed,car->car_speed==0?"%.1f":"%.4f"));
    json_object_object_add(car_obj, "time", json_object_new_int64(car->time));
    return car_obj;
}

char* planner_serialize_state(const PathPlannerState* state, std::vector<CarPosition*> last_messages, bool enable_compression,bool enable_sparse_representation, int msgid) {
    if (state == NULL) {
        return NULL;
    }

    struct json_object *json_obj = json_object_new_object();

    // Add basic fields to JSON object
    json_object_object_add(json_obj, "msgid", json_object_new_int(msgid));
    json_object_object_add(json_obj, "start_time", json_object_new_int64(state->start_time));
    json_object_object_add(json_obj, "last_pkt_time", json_object_new_int64(state->last_pkt_time));
    json_object_object_add(json_obj, "af", json_object_new_int(state->af));
    json_object_object_add(json_obj, "cxid", json_object_new_int64(state->cxid));
    json_object_object_add(json_obj, "hw_proto", json_object_new_int(state->hw_proto));
    json_object_object_add(json_obj, "proto", json_object_new_int(state->proto));

    // Serialize IP addresses as strings
    char s_ip_str[INET6_ADDRSTRLEN];
    char d_ip_str[INET6_ADDRSTRLEN];
    inet_ntop(AF_INET6, &state->s_ip, s_ip_str, INET6_ADDRSTRLEN);
    inet_ntop(AF_INET6, &state->d_ip, d_ip_str, INET6_ADDRSTRLEN);
    json_object_object_add(json_obj, "s_ip", json_object_new_string(s_ip_str));
    json_object_object_add(json_obj, "d_ip", json_object_new_string(d_ip_str));

    // Add port and packet information
    json_object_object_add(json_obj, "s_port", json_object_new_int(state->s_port));
    json_object_object_add(json_obj, "d_port", json_object_new_int(state->d_port));
    json_object_object_add(json_obj, "s_total_pkts", json_object_new_int64(state->s_total_pkts));
    json_object_object_add(json_obj, "s_total_bytes", json_object_new_int64(state->s_total_bytes));
    json_object_object_add(json_obj, "d_total_pkts", json_object_new_int64(state->d_total_pkts));
    json_object_object_add(json_obj, "d_total_bytes", json_object_new_int64(state->d_total_bytes));

    // // Serialize last_message if it exists
    // if (state->last_message != NULL) {
    //     struct json_object *last_msg_obj = car_data_serialize(state->last_message);
    //     json_object_object_add(json_obj, "last_message", last_msg_obj);
    // }

    // Serialize the last_messages array
    json_object *last_message_states = json_object_new_array();
    // std::cout << "last_messages size: "<< last_messages.size() <<std::endl;
    for (int i = 0; i < last_messages.size(); ++i)
    {
 		if(last_messages[i] != nullptr){
            if(enable_compression && !enable_sparse_representation  ){
                struct json_object *last_msg_obj = car_dataPosition_serialize_and_compress(last_messages[i]);
                json_object_array_add(last_message_states, last_msg_obj);
            } else if(enable_compression && enable_sparse_representation  ){
                struct json_object *last_msg_obj = car_dataPosition_serialize_and_sparse(last_messages[i]);
                json_object_array_add(last_message_states, last_msg_obj);
            }
            else{
                struct json_object *last_msg_obj = car_dataPosition_serialize(last_messages[i]);
                json_object_array_add(last_message_states, last_msg_obj);
            }

            // json_object_object_add(json_obj, "last_message", last_msg_obj);
        }
    }
    json_object_object_add(json_obj, "last_messages", last_message_states);


    // Add ID, and last response time

    json_object_object_add(json_obj, "ID", json_object_new_int(state->ID));
    json_object_object_add(json_obj, "last_response_time", json_object_new_int64(state->last_response_time));

    // Convert JSON object to string
    const char *json_str = json_object_to_json_string(json_obj);
    char *result = strdup(json_str);

    // Free JSON object
    json_object_put(json_obj);

    return result;
}









//// Deserialize






CarData* car_data_deserialize(struct json_object *json_obj) {
    if (json_obj == NULL) {
        return NULL;
    }

    CarData *car = new CarData();
    json_object *tmp;

    if (json_object_object_get_ex(json_obj, "ID", &tmp)) {
        car->ID = json_object_get_int(tmp);
    }
    if (json_object_object_get_ex(json_obj, "car_x", &tmp)) {
        car->car_x = json_object_get_double(tmp);
    }
    if (json_object_object_get_ex(json_obj, "car_y", &tmp)) {
        car->car_y = json_object_get_double(tmp);
    }
    if (json_object_object_get_ex(json_obj, "car_s", &tmp)) {
        car->car_s = json_object_get_double(tmp);
    }
    if (json_object_object_get_ex(json_obj, "car_d", &tmp)) {
        car->car_d = json_object_get_double(tmp);
    }
    if (json_object_object_get_ex(json_obj, "car_yaw", &tmp)) {
        car->car_yaw = json_object_get_double(tmp);
    }
    if (json_object_object_get_ex(json_obj, "car_speed", &tmp)) {
        car->car_speed = json_object_get_double(tmp);
    }

    // Deserialize previous path data
    if (json_object_object_get_ex(json_obj, "previous_path_x", &tmp)) {
        int array_len = json_object_array_length(tmp);
        for (int i = 0; i < array_len; i++) {
            car->previous_path_x.push_back(json_object_get_double(json_object_array_get_idx(tmp, i)));
        }
    }
    if (json_object_object_get_ex(json_obj, "previous_path_y", &tmp)) {
        int array_len = json_object_array_length(tmp);
        for (int i = 0; i < array_len; i++) {
            car->previous_path_y.push_back(json_object_get_double(json_object_array_get_idx(tmp, i)));
        }
    }

    // Deserialize end path values
    if (json_object_object_get_ex(json_obj, "end_path_s", &tmp)) {
        car->end_path_s = json_object_get_double(tmp);
    }
    if (json_object_object_get_ex(json_obj, "end_path_d", &tmp)) {
        car->end_path_d = json_object_get_double(tmp);
    }

    // Deserialize sensor fusion data
    if (json_object_object_get_ex(json_obj, "sensor_fusion", &tmp)) {
        int array_len = json_object_array_length(tmp);
        for (int i = 0; i < array_len; i++) {
            struct json_object *sensor_data_array = json_object_array_get_idx(tmp, i);
            int sensor_data_len = json_object_array_length(sensor_data_array);
            std::vector<double> sensor_data;
            for (int j = 0; j < sensor_data_len; j++) {
                sensor_data.push_back(json_object_get_double(json_object_array_get_idx(sensor_data_array, j)));
            }
            car->sensor_fusion.push_back(sensor_data);
        }
    }

    // Deserialize next path values
    if (json_object_object_get_ex(json_obj, "next_x", &tmp)) {
        int array_len = json_object_array_length(tmp);
        for (int i = 0; i < array_len; i++) {
            car->next_x.push_back(json_object_get_double(json_object_array_get_idx(tmp, i)));
        }
    }
    if (json_object_object_get_ex(json_obj, "next_y", &tmp)) {
        int array_len = json_object_array_length(tmp);
        for (int i = 0; i < array_len; i++) {
            car->next_y.push_back(json_object_get_double(json_object_array_get_idx(tmp, i)));
        }
    }

    return car;
}



CarPosition* carPositoin_data_deserialize(struct json_object *json_obj) {
    if (json_obj == NULL) {
        return NULL;
    }

    CarPosition *car = new CarPosition();
    json_object *tmp;

    if (json_object_object_get_ex(json_obj, "lane", &tmp)) {
        car->lane = json_object_get_int(tmp);
    }
    if (json_object_object_get_ex(json_obj, "car_x", &tmp)) {
        car->car_x = json_object_get_double(tmp);
    }
    if (json_object_object_get_ex(json_obj, "car_y", &tmp)) {
        car->car_y = json_object_get_double(tmp);
    }
    if (json_object_object_get_ex(json_obj, "car_s", &tmp)) {
        car->car_s = json_object_get_double(tmp);
    }
    if (json_object_object_get_ex(json_obj, "car_d", &tmp)) {
        car->car_d = json_object_get_double(tmp);
    }
    if (json_object_object_get_ex(json_obj, "car_yaw", &tmp)) {
        car->car_yaw = json_object_get_double(tmp);
    }
    if (json_object_object_get_ex(json_obj, "car_speed", &tmp)) {
        car->car_speed = json_object_get_double(tmp);
    }
    return car;
}


PathPlannerState planner_deserialize_state(const char *buffer) {
    PathPlannerState state = {};
    struct json_object *json_obj = json_tokener_parse(buffer);
    if (json_obj == NULL) {
        return state;
    }

    // Deserialize basic fields
    json_object *tmp;
    if (json_object_object_get_ex(json_obj, "start_time", &tmp)) {
        state.start_time = (time_t)json_object_get_int64(tmp);
    }
    if (json_object_object_get_ex(json_obj, "last_pkt_time", &tmp)) {
        state.last_pkt_time = (time_t)json_object_get_int64(tmp);
    }
    if (json_object_object_get_ex(json_obj, "af", &tmp)) {
        state.af = (uint32_t)json_object_get_int(tmp);
    }
    if (json_object_object_get_ex(json_obj, "cxid", &tmp)) {
        state.cxid = (uint64_t)json_object_get_int64(tmp);
    }
    if (json_object_object_get_ex(json_obj, "hw_proto", &tmp)) {
        state.hw_proto = (uint16_t)json_object_get_int(tmp);
    }
    if (json_object_object_get_ex(json_obj, "proto", &tmp)) {
        state.proto = (uint8_t)json_object_get_int(tmp);
    }

    // Deserialize IP addresses
    if (json_object_object_get_ex(json_obj, "s_ip", &tmp)) {
        inet_pton(AF_INET6, json_object_get_string(tmp), &state.s_ip);
    }
    if (json_object_object_get_ex(json_obj, "d_ip", &tmp)) {
        inet_pton(AF_INET6, json_object_get_string(tmp), &state.d_ip);
    }

    // Deserialize port and packet information
    if (json_object_object_get_ex(json_obj, "s_port", &tmp)) {
        state.s_port = (uint16_t)json_object_get_int(tmp);
    }
    if (json_object_object_get_ex(json_obj, "d_port", &tmp)) {
        state.d_port = (uint16_t)json_object_get_int(tmp);
    }
    if (json_object_object_get_ex(json_obj, "s_total_pkts", &tmp)) {
        state.s_total_pkts = (uint64_t)json_object_get_int64(tmp);
    }
    if (json_object_object_get_ex(json_obj, "s_total_bytes", &tmp)) {
        state.s_total_bytes = (uint64_t)json_object_get_int64(tmp);
    }
    if (json_object_object_get_ex(json_obj, "d_total_pkts", &tmp)) {
        state.d_total_pkts = (uint64_t)json_object_get_int64(tmp);
    }
    if (json_object_object_get_ex(json_obj, "d_total_bytes", &tmp)) {
        state.d_total_bytes = (uint64_t)json_object_get_int64(tmp);
    }

    // // Deserialize last_message if it exists
    // if (json_object_object_get_ex(json_obj, "last_message", &tmp)) {
    //     state.last_message = car_data_deserialize(tmp);
    // }


    // Deserialize last_messages if it exists
    struct json_object *j_last_messages;
    json_object_object_get_ex(json_obj, "last_messages", &j_last_messages);
    auto size=json_object_array_length(j_last_messages);
    for (int i = 0; i < size; ++i)
    {
        auto item=json_object_array_get_idx(j_last_messages, i);
        if (item != NULL)
        {
            // j_robot_state = json_object_array_get_idx(j_last_robot_states, i);
            state.last_messages.push_back(carPositoin_data_deserialize(item));
        }
    }







    // Deserialize predictions count, ID, and last response time

    if (json_object_object_get_ex(json_obj, "ID", &tmp)) {
        state.ID = json_object_get_int(tmp);
    }
    if (json_object_object_get_ex(json_obj, "last_response_time", &tmp)) {
        state.last_response_time = (time_t)json_object_get_int64(tmp);
    }
    if (json_object_object_get_ex(json_obj, "last_lane_changed_at", &tmp)) {
        state.last_lane_changed_at = (time_t)json_object_get_int64(tmp);
    }
    json_object_put(json_obj);
    return state;
}
