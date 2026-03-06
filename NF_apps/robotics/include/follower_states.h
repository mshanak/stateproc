#pragma once

#ifndef FOLLOWER_STATES_H
#define FOLLOWER_STATES_H

#include "SDMBNLocal.h"
#include <vector>
#include "./RoboticsAppStatistic.h"

#define BUCKET_SIZE 31337
/* the connection hash does not care whether you pass src:sp,dst:dp
 * or dst:dp,src:sp, it returns the same hashvalue! */
#define CXT_HASH4(src,dst,sp,dp) (( src + dst + sp + dp) % BUCKET_SIZE)

#define IP6ADDR0(ip) ((ip)->s6_addr32[0])
#define IP6ADDR1(ip) ((ip)->s6_addr32[1])
#define IP6ADDR2(ip) ((ip)->s6_addr32[2])
#define IP6ADDR3(ip) ((ip)->s6_addr32[3])
#define IP6ADDR(ip) \
    IP6ADDR0(ip), IP6ADDR1(ip), IP6ADDR2(ip), IP6ADDR3(ip)


#define CMP_ADDR6(a1,a2) \
    (((a1)->s6_addr32[3] == (a2)->s6_addr32[3] && \
      (a1)->s6_addr32[2] == (a2)->s6_addr32[2] && \
      (a1)->s6_addr32[1] == (a2)->s6_addr32[1] && \
      (a1)->s6_addr32[0] == (a2)->s6_addr32[0]))

// the reason why we can't get rid of pi->s6_addr32
// apples and apples
#define CMP_ADDR4A(a1,a2) \
    ((a1)->s6_addr32[0] == (a2)->s6_addr32[0])
// apples and oranges
#define CMP_ADDR4(apple,orange) \
    (((apple)->s6_addr32[0] ==  (orange)))
#define CMP_PORT(p1,p2) \
    ((p1 == p2))


#define MAC_ADDR_LEN                  6
#define MAX_PREDICTION_COUNT 50  // used for selective state transfer


typedef struct _follower_state {
    time_t start_time;          /* connection start time */
    time_t last_pkt_time;       /* last seen packet time */
    uint32_t af;                /* IP version (4/6) AF_INET */
    uint64_t cxid;              /* connection id */
    uint16_t hw_proto;          /* layer2 protocol */
    uint8_t  proto;             /* IP protocoll type */
    struct in6_addr s_ip;       /* source address */
    struct in6_addr d_ip;       /* destination address */
    uint16_t s_port;            /* source port */
    uint16_t d_port;            /* destination port */
    uint64_t s_total_pkts;      /* total source packets */
    uint64_t s_total_bytes;     /* total source bytes */
    uint64_t d_total_pkts;      /* total destination packets */
    uint64_t d_total_bytes;     /* total destination bytes */
    franka::RobotState* last_recived_robot_states;  /* last two robotState that was recived from the Leader */
    franka::RobotState* last_robot_states[3];  /* last two robotState that was recived from the Leader */
    int RobotID;
    uint64_t predictions_count;     /* number of Robotstate prediction from the last recived value from the Leader, this value will be used for selective state transfer */
    time_t last_recived_robotstate_time;          /* The time stamp of the last message reived from the Leader */


    friend std::ostream& operator<<(std::ostream& os, const _follower_state& state) {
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
           << "last_robot_states[0]: " << *state.last_robot_states[0] << "\n"
           << "last_robot_states[1]: " << *state.last_robot_states[1] << "\n"
           << "predictions_count: " << state.predictions_count << "\n"
           << "RobotID: " << state.RobotID << "\n"
           << "last_recived_robotstate_time: " << std::asctime(std::localtime(&state.last_recived_robotstate_time));
        return os;
    }



} FollowerState;

extern std::unique_ptr<RoboticsAppStatistic> app_statistics;

FollowerState follower_deserialize_state(const char *);
void follower_add_or_update_client_state(sockaddr_in, sockaddr_in, franka::RobotState *, ssize_t );
void update_from_udp_data(const double *, franka::RobotState&);
std::vector<FollowerState *> get_expired_FollowerState(float);
void follower_update_state_by_prediction(int, franka::RobotState *);
// void update_from_udp_data(const double *, RobotState&);
int follower_get_number_of_states();
franka::RobotState* predictNextStateByRobotID(int RobotID);
void predict_missing_follower_states(std::vector<int>);
void predict_missing_follower_states();

///// FUNCTION PROTOTYPES ////////////////////////////////////////////////////
int follower_local_get_perflow(PerflowKey *key, int id, int raiseEvents);
int follower_local_put_perflow(int hashkey, PerflowKey *key, char *state);
int follower_local_get_shared(int id);
int follower_local_put_shared(int hashkey, char *state);
int follower_local_get_multiflow(PerflowKey *key, int id);
int follower_local_put_multiflow(int hashkey, PerflowKey *key, char *state);
int follower_local_del_multiflow(PerflowKey *key, int id, int force);
int follower_local_del_perflow(PerflowKey *key, int id);
int follower_local_get_perflow_keys_info(int id,int limit);
int follower_local_prepare_flows_for_transfer(PerflowKey *key, int id, int items_count);
int follower_local_send_prepared_states(int id);
int local_handle_batch_Ack();
int local_prepare_and_send_states();
void setExpirementID(int id);


#endif
