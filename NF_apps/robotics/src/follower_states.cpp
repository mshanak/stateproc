#include <iostream>
#include <iomanip>
#include <array>
#include <cstring>
#include <arpa/inet.h>
#include <iterator>
#include <memory>
#include <ostream>
#include <sys/socket.h>
#include <SDMBN.h>
#include "../include/SDMBNLocal.h"
#include "../include/serialize.h"
#include "../include/commons.h"
#include "../include/ddm_drift.h"
#include <cmath>
#include <fstream>
#include <unistd.h>
#include <vector>

uint64_t cxtrackerid;

FollowerState *bucket[BUCKET_SIZE] = {nullptr};
PreparedState bucket_tmp[BUCKET_SIZE];  // MAHDI:
FollowerState *bucket_dry[BUCKET_SIZE]; // MAHDI: the modified states during the preparation phase
std::vector<char*> batches;

pthread_mutex_t ConnEntryLock,BucketTmpLock,DryBucketLock,BatchesLock;
extern int PROC_linear_prediction_feedback_ratio;
extern int PROC_send_feedback;
extern int PROC_enabled_linear_prediction;

bool is_statetransfer_running=false;
int states_batches_count,states_acks_count,states_sent_count=0;
struct timeval state_transfer_started_at,state_transfer_endeded_at;

int no_drift_count=0;
int MAX_PROC_linear_prediction_feedback_ratio=10; //
int MIN_PROC_linear_prediction_feedback_ratio=2;
//Used to check how many continues no_drift needed befor increasing the PROC_enabled_linear_prediction
int THRESHOLD_PROC_linear_prediction_feedback_ratio_INCREMENT=30;

std::unique_ptr<RoboticsAppStatistic> app_statistics=std::make_unique<RoboticsAppStatistic>("follower");
robotics::DDM ddm;

void cxt_init()
{
    cxtrackerid = 0;
}

double errors_sum=0;
int errors_count=0;

// Function to safely clear the array and its contents
// void clear_batches() {
//     // std::cout << " Clearing batches ... ";

//     // if (batches == NULL) {
//     //     return; // Array is already NULL
//     // }

//     for (size_t i = 0; batches[i] != nullptr; i++) {
//         free(batches[i]); // Free each string
//         batches[i] = NULL; // Optional: Set pointer to NULL
//     }

//     // free(batches); // Free the array of pointers
//     // batches = NULL; // Optional: Set pointer to NULL
//     // std::cout << " DONE clearing batches ... "<<std::endl;
//     batches.clear();
//     batches.shrink_to_fit();
// }
//

// function to print distance
float calc_3Dpoints_distance(double x1, double y1, double z1,
                        double x2,double y2, double z2)
{
    float d = sqrt(pow(x2 - x1, 2) +
                   pow(y2 - y1, 2) +
                   pow(z2 - z1, 2) * 1.0);
    // printf("Distance is %f", d);
    return d;

}

/***
 * This function will handle the recived RobotState from the leader, It will initilize a new FollowerState if not exist
 * Or update the current Followerstate e.g. the last_robot_states and the timestamps
 */
void follower_add_or_update_client_state(sockaddr_in client_addr, sockaddr_in server_addr, franka::RobotState *robot_state, ssize_t packet_size)
{

    app_statistics->incrementPacketsReceived();
//     if(app_statistics->getPacketsReceived()<=10){
             // std::cout<<"Received packets from server\n" <<std::endl;
//     }
    struct in6_addr ip_src;
    struct in6_addr ip_dst;
    ip_src.s6_addr32[0] = client_addr.sin_addr.s_addr;
    ip_dst.s6_addr32[0] = server_addr.sin_addr.s_addr;
    uint16_t src_port = ntohs(client_addr.sin_port);
    uint16_t dst_port = ntohs(server_addr.sin_port);


    uint32_t bucket_index = robot_state->robotID;
	pthread_mutex_lock(&ConnEntryLock);
    FollowerState *current = bucket[bucket_index];
    if (current != nullptr)
    {
        // check the prediction error
        if (current->last_recived_robot_states != nullptr && PROC_enabled_linear_prediction >0 )
        {
          franka::RobotState *predicted_state;
          franka::RobotState *predicted_state0;
              if (current != NULL && current->last_robot_states[0] != NULL && current->last_robot_states[1] != NULL && current->last_robot_states[2] != NULL) {
                   predicted_state = predictNextState(current->last_robot_states[1],current->last_robot_states[0]) ;// predictNextStateByRobotID(robot_state->robotID);
                   // predicted_state = predictNextState(current->last_robot_states[2],current->last_robot_states[1],current->last_robot_states[0],1) ;// predictNextStateByRobotID(robot_state->robotID);

                if (predicted_state != nullptr)
                {
                    double d_real = measureDistanceBetweenTwoRobotState(current->last_robot_states[0], robot_state);
                    // std::cout << " prediction_error" <<std::endl;
                    double d_pred = measureDistanceBetweenTwoRobotState(current->last_robot_states[0], predicted_state);
                    // double d_pred0 = measureDistanceBetweenTwoRobotState(current->last_recived_robot_states, predicted_state0);
                    // We'll store the accuracy here
                    double prediction_accuracy;

                    // Avoid division by zero or extremely small values
                    if (fabs(d_real) < 1e-6) {
                        // If there's effectively no real movement, you can decide on
                        // how to define "accuracy" in this edge case. Common approaches:
                        //   - Set accuracy to 100.0 (i.e., "perfect" if there was nothing to predict).
                        //   - Or set accuracy to 0.0 (i.e., "cannot measure accuracy").
                        prediction_accuracy = 100.0;
                    } else {
                        // First, compute the error (as before)
                        double prediction_error = fabs(d_pred - d_real) / d_real * 100.0;

                        // Then convert error to accuracy
                        prediction_accuracy = 100.0 - prediction_error;

                        // Finally, clamp accuracy into [0, 100]
                        if (prediction_accuracy < 0.0) {
                            prediction_accuracy = 0.0;
                        } else if (prediction_accuracy > 100.0) {
                            prediction_accuracy = 100.0;
                        }
                    }
                   // std::cout << "\nd_real: " << d_real << " d_pred: " << d_pred << std::endl;
                   // std::cout << "MeasurePredictionError= " << prediction_error << std::endl;
                   auto d_in_cm=calc_3Dpoints_distance(robot_state->O_T_EE[12],robot_state->O_T_EE[13],robot_state->O_T_EE[14],
                                            predicted_state->O_T_EE[12],predicted_state->O_T_EE[13],predicted_state->O_T_EE[14]
                   );
                    app_statistics->addPredictionError(prediction_accuracy,current->RobotID,d_in_cm);

                    // DDM (Drift Detection Method): Monitors error rates and triggers a warning or drift signal if significant changes occur.
                    // we will use DDM to control the selective state transfer threshould
                    // Convert prediction_accuracy to a binary correct/incorrect signal
                    // if PROC_linear_prediction_feedback_ratio==0: this means the selective state transfer is disabled,
                    // if it is disabled we dont need to measure the DDM
                    if(PROC_linear_prediction_feedback_ratio > 0){
                        double model_accuracy = 1.0; // Initialize model accuracy to 100%
                        bool is_correct = (prediction_accuracy > 90);
                        bool drift_detected = ddm.update(is_correct, model_accuracy);
                        if (drift_detected) {
                            PROC_linear_prediction_feedback_ratio--;
                            if(PROC_linear_prediction_feedback_ratio<MIN_PROC_linear_prediction_feedback_ratio){
                                PROC_linear_prediction_feedback_ratio=MIN_PROC_linear_prediction_feedback_ratio;
                            }
                            std::cout << "******* > Warning, Drift detected.  \nModel accuracy updated to: " << model_accuracy * 100 << "% and PROC_linear_prediction_feedback_ratio updated to: "<<PROC_linear_prediction_feedback_ratio << std::endl;
                        }else{
                            // std::cout<< "No drift, accuracy: "<< prediction_accuracy << " is_correct: "<<is_correct<<std::endl;
                            no_drift_count++;
                            if(no_drift_count>THRESHOLD_PROC_linear_prediction_feedback_ratio_INCREMENT){
                                PROC_linear_prediction_feedback_ratio++;
                                if(PROC_linear_prediction_feedback_ratio>MAX_PROC_linear_prediction_feedback_ratio){
                                    PROC_linear_prediction_feedback_ratio=MAX_PROC_linear_prediction_feedback_ratio;
                                    no_drift_count=0;
                                }
                            }
                        }
                    }

                }
            }
        }

        current->last_pkt_time = time(nullptr);
        current->s_total_pkts++;
        current->s_total_bytes += packet_size;
        current->last_recived_robot_states = robot_state;
        current->last_robot_states[2] = current->last_robot_states[1];
        current->last_robot_states[1] = current->last_robot_states[0];
        current->last_robot_states[0] = robot_state;
        current->last_recived_robotstate_time = time(nullptr);
        current->predictions_count = 0; // reset the couter of the predicted states
        pthread_mutex_unlock(&ConnEntryLock);
        // std::cout<<"end of follower_add_or_update_client_state" <<std::endl;

        return;
    }

    // Add new client state
    // std::cout << "\n[STATES] create new state for robotID= " << robot_state->robotID << std::endl;
    cxtrackerid++;
    FollowerState *new_client = new FollowerState();
    new_client->cxid = cxtrackerid;
    bucket[bucket_index] = new_client;

    new_client->af = AF_INET;
    new_client->proto = 1;
    new_client->hw_proto = 1;
    new_client->start_time = time(nullptr);
    new_client->last_pkt_time = new_client->start_time;
    new_client->s_ip = ip_src; // client_addr.sin_addr.s_addr;
    new_client->s_port = ntohs(client_addr.sin_port);
    new_client->d_ip = ip_dst;
    new_client->d_port = ntohs(server_addr.sin_port); // Assuming destination port from client_addr
    new_client->s_total_pkts = 1;
    new_client->s_total_bytes = packet_size;
    new_client->d_total_pkts = 0;
    new_client->d_total_bytes = 0;
    new_client->last_recived_robot_states = robot_state;
    new_client->last_robot_states[0] = robot_state;
    new_client->RobotID = robot_state->robotID;
    new_client->last_recived_robotstate_time = time(nullptr);
    new_client->predictions_count = 0; // reset the couter of the predicted states
    pthread_mutex_unlock(&ConnEntryLock);
}

/***
 * This function will handle the recived RobotState from the leader, It will initilize a new FollowerState if not exist
 * Or update the current Followerstate e.g. the last_robot_states and the timestamps
 */
void follower_update_state_by_prediction(int RobotID, franka::RobotState *robot_state)
{
    app_statistics->incrementPacketsPredicted();
    //pthread_mutex_lock(&ConnEntryLock); // Lock the shared resource
    FollowerState *current = bucket[RobotID];
    bool should_send_feedback = false;
    if (current != nullptr) {

            current->last_robot_states[2] = current->last_robot_states[1];
            current->last_robot_states[1] = current->last_robot_states[0];
            current->last_robot_states[0] = robot_state;
            current->predictions_count++;
// //TODO:MAHDI: move this feedback logic to the main prediction function, to avoid sending the states many times in
// //one miliseconds in case we have multiple robots
//         if (current->predictions_count > PROC_linear_prediction_feedback_ratio && PROC_send_feedback > 0) {
//             should_send_feedback=true;
//             current->predictions_count=0;//reset the counter, this will prevent sending feedback many times
//         }
    }
    // //pthread_mutex_unlock(&ConnEntryLock); // Unlock after accessing
    // if (should_send_feedback) {
    //     // std::cout <<" calling local_prepare_and_send_states()"<< std::endl;
    //         int batch_count = local_prepare_and_send_states();
    //         if (batch_count > 0) {
    //              app_statistics->incrementSentBatchesCount(batch_count);
    //              // std::cout << "sent batches: " << batch_count << std::endl;
    //         }
    //     should_send_feedback=false;
    //     }
    // // std::cout << "END of follower_update_state_by_prediction " << std::endl;

}

FollowerState *get_FollowerState_by_RobotID(int RobotID)
{
    pthread_mutex_lock(&ConnEntryLock);
    FollowerState *state = bucket[RobotID];
    pthread_mutex_unlock(&ConnEntryLock); // Unlock before return
    return state;
}

/**
 * This function check the expiry condition of the state
 */
bool is_state_expired(FollowerState *state, float duration_threshold)
{
    time_t now = time(nullptr);
    if (state != nullptr)
    {
        // Calculate the difference in time
        long duration = (now - state->last_recived_robotstate_time) * 1000;
        if (duration > duration_threshold)
        {
            // std::cout << "The difference is MORE than " << duration_threshold << " millisecond =" << duration << " now= " << now << " robotstate_time= "
            //   << state->last_recived_robotstate_time << std::endl;
            // std::cout << "The difference is more than "<< duration_threshold <<" millisecond." << std::endl;
            return true;
        }
        else
        {
            // std::cout << "The difference is less than " << duration_threshold << " millisecond =" << duration << " now= " << now << " robotstate_time= "
            //   << state->last_recived_robotstate_time << std::endl;
            return false;
        }
    }
    return false;
}

int tmp_prediction_count=0;
void predict_missing_follower_states(std::vector<int> updated_robots_ids){
    int prediction_count=0;
         // std::cout << "predict missing follower states, IDs: " << std::endl;
    //    std::vector<FollowerState *> expired_states =get_expired_FollowerState(0.001);
    bool should_send_feedback = false;
    for (int i = 0; i < 600; ++i)
    {
        pthread_mutex_lock(&ConnEntryLock);
        //        if (bucket[i] != nullptr && is_state_expired(bucket[i], duration_threshold))
        if (bucket[i] != nullptr
            && bucket[i]->RobotID >= 0
            && bucket[i]->last_robot_states[2]!=nullptr
            && bucket[i]->last_robot_states[1]!=nullptr
            && bucket[i]->last_robot_states[0]!=nullptr)
        {

            //ignore the prediction for the robot if its id is in the updated robots list,
            //which mean the robot recived a real pkt from the leader
            if (std::find(updated_robots_ids.begin(), updated_robots_ids.end(),  bucket[i]->RobotID) != updated_robots_ids.end()) {
                    // std::cout << "Element found, ignore prediction"<< std::endl;
                    pthread_mutex_unlock(&ConnEntryLock);
                    continue;
                }

            //Skip the states the predicited too much
            if(bucket[i]->predictions_count>=MAX_PREDICTION_COUNT){
                pthread_mutex_unlock(&ConnEntryLock);
                continue;
            }

            franka::RobotState *predicted_RobotState =predictNextState(bucket[i]->last_robot_states[2],bucket[i]->last_robot_states[1],bucket[i]->last_robot_states[0],tmp_prediction_count);
            if (predicted_RobotState != nullptr) {
                    should_send_feedback=true;
                    prediction_count++;
               		pthread_mutex_unlock(&ConnEntryLock);
                    follower_update_state_by_prediction(predicted_RobotState->robotID, new franka::RobotState(*predicted_RobotState));
					delete predicted_RobotState;
            }
        }else{
              pthread_mutex_unlock(&ConnEntryLock);

          }
    }

    tmp_prediction_count++;

    if (should_send_feedback && PROC_send_feedback>0 && tmp_prediction_count> 10) {
        // std::cout <<" calling local_prepare_and_send_states()"<< std::endl;
            int batch_count = local_prepare_and_send_states();
            if (batch_count > 0) {
                 app_statistics->incrementSentBatchesCount(batch_count);
                 // std::cout << "sent batches: " << batch_count << std::endl;
            }
          tmp_prediction_count=0;
        }
    should_send_feedback=false;

  }

/**
 * This function return a vector of Followerstates that didn't recive new values from the Leader
 * in the past [duration_threshold] ms
 */
std::vector<FollowerState *> get_expired_FollowerState(float duration_threshold)
{
    std::vector<FollowerState *> result = {};

     pthread_mutex_lock(&ConnEntryLock);

    for (int i = 0; i < 600; ++i)
    {
        //        if (bucket[i] != nullptr && is_state_expired(bucket[i], duration_threshold))
        if (bucket[i] != nullptr && bucket[i]->RobotID >= 0 )
        {
          result.push_back(bucket[i]);
        }
    }
    pthread_mutex_unlock(&ConnEntryLock);
    return result;
}

int follower_get_number_of_states()
{
  pthread_mutex_lock(&ConnEntryLock);
    int count = 0;
    for (int i = 0; i < BUCKET_SIZE; ++i)
    {
        FollowerState *current = bucket[i];
        if (current != nullptr)
        {
            count++;
        }
    }
    pthread_mutex_unlock(&ConnEntryLock);
    return count;
}


void update_from_udp_data(const char* buffer, franka::RobotState& robot_state) {
    const double* data = reinterpret_cast<const double*>(buffer);
       size_t idx = 0;

       std::memcpy(robot_state.O_T_EE.data(), &data[idx], 16 * sizeof(double));
       idx += 16;

       std::memcpy(robot_state.O_T_EE_d.data(), &data[idx], 16 * sizeof(double));
       idx += 16;

       std::memcpy(robot_state.F_T_EE.data(), &data[idx], 16 * sizeof(double));
       idx += 16;

       std::memcpy(robot_state.F_T_NE.data(), &data[idx], 16 * sizeof(double));
       idx += 16;

       std::memcpy(robot_state.NE_T_EE.data(), &data[idx], 16 * sizeof(double));
       idx += 16;

       std::memcpy(robot_state.EE_T_K.data(), &data[idx], 16 * sizeof(double));
       idx += 16;

       robot_state.m_ee = data[idx++];
       std::memcpy(robot_state.I_ee.data(), &data[idx], 9 * sizeof(double));
       idx += 9;
       std::memcpy(robot_state.F_x_Cee.data(), &data[idx], 3 * sizeof(double));
       idx += 3;

       robot_state.m_load = data[idx++];
       std::memcpy(robot_state.I_load.data(), &data[idx], 9 * sizeof(double));
       idx += 9;
       std::memcpy(robot_state.F_x_Cload.data(), &data[idx], 3 * sizeof(double));
       idx += 3;

       robot_state.m_total = data[idx++];
       std::memcpy(robot_state.I_total.data(), &data[idx], 9 * sizeof(double));
       idx += 9;
       std::memcpy(robot_state.F_x_Ctotal.data(), &data[idx], 3 * sizeof(double));
       idx += 3;

       std::memcpy(robot_state.elbow.data(), &data[idx], 2 * sizeof(double));
       idx += 2;
       std::memcpy(robot_state.elbow_d.data(), &data[idx], 2 * sizeof(double));
       idx += 2;
       std::memcpy(robot_state.elbow_c.data(), &data[idx], 2 * sizeof(double));
       idx += 2;
       std::memcpy(robot_state.delbow_c.data(), &data[idx], 2 * sizeof(double));
       idx += 2;
       std::memcpy(robot_state.ddelbow_c.data(), &data[idx], 2 * sizeof(double));
       idx += 2;

       std::memcpy(robot_state.tau_J.data(), &data[idx], 7 * sizeof(double));
       idx += 7;
       std::memcpy(robot_state.tau_J_d.data(), &data[idx], 7 * sizeof(double));
       idx += 7;
       std::memcpy(robot_state.dtau_J.data(), &data[idx], 7 * sizeof(double));
       idx += 7;
       std::memcpy(robot_state.q.data(), &data[idx], 7 * sizeof(double));
       idx += 7;
       std::memcpy(robot_state.q_d.data(), &data[idx], 7 * sizeof(double));
       idx += 7;
       std::memcpy(robot_state.dq.data(), &data[idx], 7 * sizeof(double));
       idx += 7;
       std::memcpy(robot_state.dq_d.data(), &data[idx], 7 * sizeof(double));
       idx += 7;
       std::memcpy(robot_state.ddq_d.data(), &data[idx], 7 * sizeof(double));
       idx += 7;

       std::memcpy(robot_state.joint_contact.data(), &data[idx], 7 * sizeof(double));
       idx += 7;
       std::memcpy(robot_state.cartesian_contact.data(), &data[idx], 6 * sizeof(double));
       idx += 6;
       std::memcpy(robot_state.joint_collision.data(), &data[idx], 7 * sizeof(double));
       idx += 7;
       std::memcpy(robot_state.cartesian_collision.data(), &data[idx], 6 * sizeof(double));
       idx += 6;

       std::memcpy(robot_state.tau_ext_hat_filtered.data(), &data[idx], 7 * sizeof(double));
       idx += 7;
       std::memcpy(robot_state.O_F_ext_hat_K.data(), &data[idx], 6 * sizeof(double));
       idx += 6;
       std::memcpy(robot_state.K_F_ext_hat_K.data(), &data[idx], 6 * sizeof(double));
       idx += 6;

       std::memcpy(robot_state.O_dP_EE_d.data(), &data[idx], 6 * sizeof(double));
       idx += 6;
       std::memcpy(robot_state.O_ddP_O.data(), &data[idx], 3 * sizeof(double));
       idx += 3;

       std::memcpy(robot_state.O_T_EE_c.data(), &data[idx], 16 * sizeof(double));
       idx += 16;
       std::memcpy(robot_state.O_dP_EE_c.data(), &data[idx], 6 * sizeof(double));
       idx += 6;
       std::memcpy(robot_state.O_ddP_EE_c.data(), &data[idx], 6 * sizeof(double));
       idx += 6;

       std::memcpy(robot_state.theta.data(), &data[idx], 7 * sizeof(double));
       idx += 7;
       std::memcpy(robot_state.dtheta.data(), &data[idx], 7 * sizeof(double));
       idx += 7;

       robot_state.control_command_success_rate = data[idx++];

       double mode_val = data[idx++];
       robot_state.robot_mode = static_cast<RobotMode>(static_cast<int>(mode_val));

       int rID_val = static_cast<int>(data[idx++]);
       robot_state.robotID = rID_val;
   }




/**
 * This function will predict the next RobotState values based on the prevouse values recived from the Leader NF
 */
franka::RobotState *predictNextStateByRobotID(int RobotID)
{
    // pthread_mutex_lock(&ConnEntryLock);
    FollowerState *rstate = bucket[RobotID];
    if (rstate != NULL && rstate->last_robot_states[0] != NULL && rstate->last_robot_states[1] != NULL) {
        franka::RobotState *state1 = rstate->last_robot_states[1];
        franka::RobotState *state2 = rstate->last_robot_states[0];
        // pthread_mutex_unlock(&ConnEntryLock); // Unlock before return
        return predictNextState(state1, state2);
    } else {
        // pthread_mutex_unlock(&ConnEntryLock); // Unlock before return
        return NULL;
    }
}

///// SDMBN Local Perflow State Handlers /////////////////////////////////////


/*  state functions start*/

int follower_local_get_perflow(PerflowKey *key, int id, int raiseEvents)
{
    return 0;
}

int follower_local_put_perflow(int hashkey, PerflowKey *key, char *state)
{
    if (NULL == key || NULL == state)
    {
        return -1;
    }

    struct timeval t1, t2, t3, t4;

    // ClientState stateObj ;
    std::cout << "deserializing connection struct with multi flow state " << std::endl;

    struct timeval start_deserialize, end_deserialize;
    gettimeofday(&start_deserialize, NULL);

    FollowerState stateObj = follower_deserialize_state(state);

    gettimeofday(&t1, NULL); // serilazation time
    long t1_us = (t1.tv_sec * 1000 * 1000) + t1.tv_usec;

    // struct in6_addr ip_src;
    // struct in6_addr ip_dst;
    // ip_src.s6_addr32[0] = stateObj.s_ip.__in6_u;
    // ip_dst.s6_addr32[0] = stateObj.d_ip.__in6_u.__u6_addr32;
    uint16_t src_port = ntohs(stateObj.s_port);
    uint16_t dst_port = ntohs(stateObj.d_port);

    // // uint16_t bucket_index = client_addr.sin_port % BUCKET_SIZE;
    // uint32_t hash = CXT_HASH4(stateObj.s_ip.s6_addr32[0], stateObj.d_ip.s6_addr32[0], src_port, dst_port);
    // std::cout << "\n Hash= " << hash << "bucket size: " << BUCKET_SIZE << std::endl;
	pthread_mutex_lock(&ConnEntryLock);
    bucket[stateObj.RobotID] = &stateObj;
        pthread_mutex_unlock(&ConnEntryLock);

    return 1;
}

int follower_local_del_perflow(PerflowKey *key, int id)
{
    return 0;
}

int follower_local_del_multiflow(PerflowKey *key, int id, int force)
{
    return 0;
}



/// MAHDI: PROC: implement the new workflow
// PROC: this function will return the keys (PerflowKey) for current flows connections
int follower_local_get_perflow_keys_info(int id, int items_count)
{
      // printf("\nMAHDI:PROC: cxt.c -> local_get_perflow_keys_info\n");

    int count = 0;
    int h = 0;
    PerflowKey selected_keys[BUCKET_SIZE];

    for (h = 0; h < BUCKET_SIZE; h++) {
          pthread_mutex_lock(&ConnEntryLock);  // Lock before entering loop

        FollowerState *curr = bucket[h];
        while (curr != NULL) {
            // Construct key
            PerflowKey connkey;
            if (AF_INET == curr->af) {
                connkey.nw_src = curr->s_ip.s6_addr32[0];
                connkey.nw_src_mask = 32;
                connkey.nw_dst = curr->d_ip.s6_addr32[0];
                connkey.nw_dst_mask = 32;
            } else {
                // Handle IPv6 if needed
            }
            connkey.tp_src = curr->s_port;
            connkey.tp_dst = curr->d_port;
            connkey.dl_type = curr->hw_proto;
            connkey.nw_proto = curr->proto;
            connkey.wildcards = WILDCARD_NONE;

            if (count >= items_count && items_count != 0) {
                pthread_mutex_unlock(&ConnEntryLock);  // Unlock before breaking
                break;
            } else {
                selected_keys[count] = connkey;
            }
            count++;
        }
            pthread_mutex_unlock(&ConnEntryLock);  // Unlock after finishing loop

    }

    int result = send_COMMAND_GET_FLOWS_INFO_ack(id, selected_keys, items_count == 0 ? count : items_count);
    return count;

}

bool should_state_be_selected(FollowerState *state)
{
    return !is_state_expired(state, 1);
}
/**
Prepare the states
return the number of prepared states
*/
int follower_local_prepare_flows_for_transfer(PerflowKey *key, int id, int items_count)
{
    int numBatches = 0;

    char *currentBatch = NULL;
    int batchSize = 0;
    int currentBatchSize = 0;
    int statesCountInBatch = 0;
    char *state_msg_string = NULL;


    int states_count = 0;
    int h = 0;

    for (h = 0; h < BUCKET_SIZE; h++)
    {
   		pthread_mutex_lock(&ConnEntryLock);

        FollowerState *curr = bucket[h];

        if (curr != NULL)
        {
            if (states_count >= items_count && items_count != 0)
            {
              	pthread_mutex_unlock(&ConnEntryLock);
                break;
            }

            if (curr->predictions_count < PROC_linear_prediction_feedback_ratio)
            {
                // std::cout << "state is ignored, PROC_linear_prediction_feedback_ratio= "<< PROC_linear_prediction_feedback_ratio << std::endl;
               	pthread_mutex_unlock(&ConnEntryLock);
                continue;
            }else{
                // std::cout << "NOT ignored, curr->predictions_count:"<< curr->predictions_count <<" , PROC_linear_prediction_feedback_ratio= " << PROC_linear_prediction_feedback_ratio << std::endl;

            }
            // Add the current state to the tmp bucket
            PreparedState preparedState;

            PerflowKey connkey;
            if (AF_INET == curr->af)
            {
                connkey.nw_src = curr->s_ip.s6_addr32[0];
                connkey.nw_src_mask = 32;
                connkey.nw_dst = curr->d_ip.s6_addr32[0];
                connkey.nw_dst_mask = 32;
            }
            else
            { /* FIXME: Handle IPv6 */
            }
            connkey.tp_src = curr->s_port;
            connkey.tp_dst = curr->d_port;
            connkey.dl_type = curr->hw_proto;
            connkey.nw_proto = curr->proto;
            connkey.wildcards = WILDCARD_NONE;

            int hashkey = curr->cxid;

            try{
                preparedState.state = (char *)follower_serialize_state(curr, id);
            }catch(...){
              perror("follower_serialize_state");
            }

            preparedState.connkey = &connkey;
            preparedState.hashkey = hashkey;
            preparedState.seq = states_count;
            pthread_mutex_unlock(&BucketTmpLock);
            bucket_tmp[states_count] = preparedState;
			pthread_mutex_unlock(&BucketTmpLock);

            state_msg_string = PreparedState_to_string(id, preparedState.connkey, preparedState.state, preparedState.hashkey, preparedState.seq);
            int state_size = strlen(state_msg_string);
            if (state_msg_string != NULL)
            {
                currentBatchSize = batchSize + state_size + 1;

                if (currentBatchSize > MAX_BATCH_SIZE || batchSize == 0)
                {
                    // Start a new batch
                    int b_size = MAX_BATCH_SIZE;
                    if (state_size >= MAX_BATCH_SIZE)
                    {
                        b_size = state_size;
                        printf("\n state size is bigger than MAX_BATCH_SIZE, state size= %d\n", state_size);
                    }
                    currentBatch = (char *)malloc( b_size + 2);
                    if (currentBatch == NULL)
                    {
                     	pthread_mutex_unlock(&ConnEntryLock);
                        perror("malloc");
                        exit(EXIT_FAILURE);
                    }
                    *currentBatch = '\0';
                    pthread_mutex_lock(&BatchesLock); // Unlock after processing
                    // batches[numBatches] = currentBatch;
                    batches.push_back(currentBatch);
                    pthread_mutex_unlock(&BatchesLock);
                    numBatches++;
                    batchSize = 0;
                    statesCountInBatch = 0;
                }
                // Add JSON string to the current batch
                if (statesCountInBatch == 0)
                {
                    strcat(currentBatch, "["); // end of the batch states array
                }
                else
                {
                    strcat(currentBatch, ","); // Add newline
                }
                strcat(currentBatch, state_msg_string);
                statesCountInBatch++;
                batchSize = strlen(currentBatch) + 1;
                free(state_msg_string);
            }

            states_count++;
        }
	    pthread_mutex_unlock(&ConnEntryLock);
    }
	    pthread_mutex_unlock(&ConnEntryLock);

    // fix json array ending
    pthread_mutex_lock(&BatchesLock);
    for (int i = 0; i < numBatches; i++)
    {
        int str_len = strlen(batches[i]);
        char last_char = batches[i][str_len - 1];
        // printf("\n\nLAST CHAR: %c",last_char);

        if (last_char != ']')
        {
            strcat(batches[i], "]");
        }
       // std::cout<< "\n\n" << batches[i] <<std::endl;
    }
	pthread_mutex_unlock(&BatchesLock);
	states_batches_count=numBatches;
    // printf("\n PROC: finish preparing states for transfer, prepared states count=%d , number of batches= %d\n", states_count,numBatches);

    return states_count;
}

// This function will loop over the bucket_dry and prepare thch batches.
int follower_local_prepare_modified_states_for_transfer(int id, int items_count)
{
    return 1;
}

int get_prepared_batches_count(){
    return batches.size();
    int count = 0;
    // pthread_mutex_lock(&BatchesLock);
    while (batches[count] != NULL) {
        count++;
    }
    // pthread_mutex_unlock(&BatchesLock); // Unlock after processing
    return count;
  }

int do_send_prepared_states()
{
    int count = 0;
    pthread_mutex_lock(&BatchesLock); // Lock before accessing shared data
    while (count < states_batches_count) {
        // std::cout<<"sending prepared states: "<< count << " ,max: "<< states_batches_count << " ,batch array size: "<< get_prepared_batches_count() <<std::endl;
        if(batches[count] != nullptr){
            // sleep(1);
            int result = sdmbn_send_perflow_batch(batches[count]);
            // std::cout<<"done sending prepared states: "<< count <<std::endl;
            if (result < 0) {
                // Handle error
                std::cout << "xxxxxx > Error sending batch "<< std::endl;
            }
        }else{
            break;
        }
        count++;
    }
    // sleep(1);
    // clear_batches();
    for (size_t i = 0; i < batches.size(); i++) {
        // std::cout << "clearing batch: " << i << std::endl;
        free(batches[i]); // Free each string
        batches[i] = NULL; // Optional: Set pointer to NULL
    }
    batches.clear();
    batches.shrink_to_fit();

    pthread_mutex_unlock(&BatchesLock); // Unlock after processing
    // std::cout<<" BatchesLock unlocked  "<<std::endl;

    return count;
}
int modified_states_count = 0;


int follower_local_send_prepared_states(int id)
{
   
    int count = do_send_prepared_states();

    int count2 = 0;

    return count + count2;
}

int local_track_prepared_states(uint32_t hash)
{
    // printf("\n ** local_track_prepared_states %d \n", hash);
    FollowerState *curr = bucket_dry[hash];

    if (curr == NULL)
    {
      pthread_mutex_lock(&DryBucketLock);
        bucket_dry[hash] = bucket[hash];
        modified_states_count++;
        // printf("\n ** state is modified, NEW tracked states count=%d , hash=%d\n", modified_states_count, hash);
        pthread_mutex_unlock(&DryBucketLock);
        return 1;
    }
    // else{
    //     printf("\n ** state is modified, ALREADY tracked states\n");
    // }
    return 0;
}




int local_prepare_and_send_states(){
       // std::cout << "\n START local_prepare_and_send_states()" << std::endl;
    if(is_statetransfer_running){
          // std::cout << "still state transfer running" << std::endl;
        return -1;
    }
    // std::cout << "\n NEXT local_prepare_and_send_states()" << std::endl;

    is_statetransfer_running=true;
    // std::cout << "calling follower_local_prepare_flows_for_transfer()"<< std::endl;
    states_sent_count=follower_local_prepare_flows_for_transfer(nullptr, 1,0);
    if(states_sent_count<1){
        is_statetransfer_running=false;
        return -1;
    }
    gettimeofday(&state_transfer_started_at, NULL);
    // states_batches_count=get_prepared_batches_count();
    if(states_batches_count>0){
          follower_local_send_prepared_states(1);
      }else{
          is_statetransfer_running=false;
      }
    return states_batches_count;
}

int local_handle_batch_Ack(int id)
{
    // if(states_batches_count<1){
    //     return 0;
    // }
    states_acks_count++;
    // std::cout<<" ***************** Ack Recived ******* ---- Sent: "<< states_batches_count <<" Acks: "<< states_acks_count << std::endl;
    if(states_acks_count>= states_batches_count){
        gettimeofday(&state_transfer_endeded_at, NULL);
        long state_transfer_started_at_us = (state_transfer_started_at.tv_sec * 1000 * 1000) + state_transfer_started_at.tv_usec;
        long state_transfer_endeded_at_us = (state_transfer_endeded_at.tv_sec * 1000 * 1000) + state_transfer_endeded_at.tv_usec;
        app_statistics->addTransferTime(state_transfer_started_at_us, state_transfer_endeded_at_us,states_batches_count, states_sent_count);

        states_batches_count=0;
        states_acks_count=0;
        states_sent_count=0;
        is_statetransfer_running=false;
        // std::cout   <<" ***************** State Stransfer Finished ******* \n*** Sent: "
        //             << states_batches_count
        //             <<" Acks: "
        //             << states_acks_count
        //             <<" total batches: "
        //             << app_statistics->getSentBatchesCount()
        //             <<" states_sent_count: "
        //             << states_sent_count
        //             << std::endl;
    }
    return 0;
}
/* state function end*/

void setExpirementID(int id){
    app_statistics->setExperimentId(id);
}
