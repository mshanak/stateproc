
#ifndef PATH_PLANNER_STATES_FN_H
#define PATH_PLANNER_STATES_FN_H

#include "path_planner_state.h"

#define BUCKET_SIZE 31337
#define MAX_BATCH_SIZE 65536  // 64KB - tcp packet size, this variable is used for batching the state transfer

PathPlannerState planner_deserialize_state(const char *);
void planner_add_or_update_client_state(sockaddr_in, sockaddr_in, CarData *, ssize_t );
void update_from_udp_data(const double *, CarData&);
std::vector<PathPlannerState *> get_expired_PathPlannerState(float);
void planner_update_state_by_prediction(int, CarData *);
// void update_from_udp_data(const double *, RobotState&);

int planner_get_number_of_states();
CarData* predictNextState(const CarData *, const CarData *);
CarData* predictNextStateByRobotID(int RobotID);
///// FUNCTION PROTOTYPES ////////////////////////////////////////////////////
int planner_local_get_perflow(PerflowKey *key, int id, int raiseEvents);
int planner_local_put_perflow(int hashkey, PerflowKey *key, char *state);
int planner_local_get_shared(int id);
int planner_local_put_shared(int hashkey, char *state);
int planner_local_get_multiflow(PerflowKey *key, int id);
int planner_local_put_multiflow(int hashkey, PerflowKey *key, char *state);
int planner_local_del_multiflow(PerflowKey *key, int id, int force);
int planner_local_del_perflow(PerflowKey *key, int id);
int planner_local_get_perflow_keys_info(int id,int limit);
int planner_local_prepare_flows_for_transfer(PerflowKey *key, int id, int items_count);
int planner_local_send_prepared_states(int id);
int local_handle_batch_Ack(int id);
int local_prepare_and_send_states(int id);
#endif
