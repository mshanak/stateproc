
#ifndef PATHPLANNERSTATE_H
#define PATHPLANNERSTATE_H
#include <ctime>
#include "SDMBNLocal.h"
#include <vector>
#include "car_data.h"
#include "car_position.h"

typedef struct _path_planner_state
{

    time_t start_time;      /* connection start time */
    time_t last_pkt_time;   /* last seen packet time */
    uint32_t af;            /* IP version (4/6) AF_INET */
    uint64_t cxid;          /* connection id */
    uint16_t hw_proto;      /* layer2 protocol */
    uint8_t proto;          /* IP protocoll type */
    struct in6_addr s_ip;   /* source address */
    struct in6_addr d_ip;   /* destination address */
    uint16_t s_port;        /* source port */
    uint16_t d_port;        /* destination port */
    uint64_t s_total_pkts;  /* total source packets */
    uint64_t s_total_bytes; /* total source bytes */
    uint64_t d_total_pkts;  /* total destination packets */
    uint64_t d_total_bytes; /* total destination bytes */
    std::vector<CarPosition*> last_messages;
    int ID;
    time_t last_lane_changed_at;
    // time_t lastSpeedChangedAt;
    time_t last_response_time; /* The time stamp of the last message reived from the Leader */

   friend std::ostream &operator<<(std::ostream &os, const _path_planner_state &state) {
    char s_ip_str[INET6_ADDRSTRLEN];
    char d_ip_str[INET6_ADDRSTRLEN];
    inet_ntop(AF_INET6, &state.s_ip, s_ip_str, INET6_ADDRSTRLEN);
    inet_ntop(AF_INET6, &state.d_ip, d_ip_str, INET6_ADDRSTRLEN);

    os << "start_time: " << std::asctime(std::localtime(&state.start_time))
       << "last_pkt_time: " << std::asctime(std::localtime(&state.last_pkt_time))
       << "af: " << state.af << "\n"
       << "cxid: " << state.cxid << "\n"
       << "hw_proto: " << state.hw_proto << "\n"
       << "proto: " << static_cast<int>(state.proto) << "\n"
       << "s_ip: " << s_ip_str << "\n"
       << "d_ip: " << d_ip_str << "\n"
       << "s_port: " << state.s_port << "\n"
       << "d_port: " << state.d_port << "\n"
       << "s_total_pkts: " << state.s_total_pkts << "\n"
       << "s_total_bytes: " << state.s_total_bytes << "\n"
       << "d_total_pkts: " << state.d_total_pkts << "\n"
       << "d_total_bytes: " << state.d_total_bytes << "\n"
       << "ID: " << state.ID << "\n"
       << "lastLaneChangedAt: " << std::asctime(std::localtime(&state.last_lane_changed_at))
       << "last_recived_robotstate_time: " << std::asctime(std::localtime(&state.last_response_time))
       << "last_messages (" << state.last_messages.size() << " entries):\n";
    
    // Print each CarPosition in last_messages
    for (const CarPosition* msg : state.last_messages) {
        if (msg) {
            os << *msg; // Use CarPosition's operator<<
        } else {
            os << "  [nullptr]\n";
        }
    }
    
    return os;
}

} PathPlannerState;


#endif
