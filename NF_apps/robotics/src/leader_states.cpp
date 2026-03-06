#include <iostream>
#include <iomanip>
#include <array>
#include <cstring>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "../include/robot_state.h"
// #include "server.h"
#include <cmath>

#include <SDMBN.h>
#include "../include/SDMBNLocal.h"
#include "../include/leader_states.h"
#include "../include/follower_states.h"
#include "../include/commons.h"
#include "../include/serialize.h"

uint64_t cxtrackerid;

LeaderState *bucket[BUCKET_SIZE] = {nullptr};
PreparedState bucket_tmp[BUCKET_SIZE]; // MAHDI:
LeaderState *bucket_dry[BUCKET_SIZE];  // MAHDI: the modified states during the preparation phase
pthread_mutex_t ConnEntryLock;
extern double PROC_DB_threshold; // Set the threshold value for the Deadbands
extern int PROC_IS_DB_adaptive;
extern double DB_threshold_increament_step;
extern double DB_threshold_decreament_step;
extern int DB_threshold_update_method;
extern double DB_threshold_update_threshold;
extern double DB_threshold_min;
extern double DB_threshold_max;
void cxt_init()
{
    cxtrackerid = 0;
}

void leader_add_or_update_client_state(sockaddr_in client_addr, sockaddr_in server_addr, franka::RobotState* robot_state, ssize_t packet_size)
{
    // Create hash key based on source IP and port (simplified hashing for illustration)
    // client_addr.
    struct in6_addr ip_src;
    struct in6_addr ip_dst;
    ip_src.s6_addr32[0] = client_addr.sin_addr.s_addr;
    ip_dst.s6_addr32[0] = server_addr.sin_addr.s_addr;
    uint16_t src_port = ntohs(client_addr.sin_port);
    uint16_t dst_port = ntohs(server_addr.sin_port);

    // uint16_t bucket_index = client_addr.sin_port % BUCKET_SIZE;
    uint32_t bucket_index = robot_state->robotID; //CXT_HASH4(ip_src.s6_addr32[0], ip_dst.s6_addr32[0], src_port, dst_port);
        // std::cout<< "updating state RobotID= "<< robot_state->robotID <<std::endl;

    LeaderState *current = bucket[bucket_index];
    if (current != nullptr)
    {
        // Update existing client state
        current->last_pkt_time = time(nullptr);
        current->s_total_pkts++;
        current->s_total_bytes += packet_size;
        current->last_robot_state = robot_state;
        current->last_recived_robot_state = robot_state;
        return;
    }

    // Add new client state
    cxtrackerid++;
    LeaderState *new_client = new LeaderState();
    new_client->prev = nullptr;
    new_client->cxid = cxtrackerid;

    new_client->next = bucket[bucket_index];
    if (bucket[bucket_index] != nullptr)
    {
        bucket[bucket_index]->prev = new_client;
    }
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
    new_client->last_robot_state = robot_state;
    new_client->last_recived_robot_state = robot_state;
    new_client->RobotID=robot_state->robotID;
    new_client->Robot_DB_threshold=PROC_DB_threshold;
//                    std::cout << "UPDATED last robot_state = " << new_client->last_robot_state  << std::endl;

}


/*
update the robot state to store the last robot state that was recived from the robot client
*/
void leader_update_robot_lastRecivedState( franka::RobotState* robot_state)
{
    uint32_t bucket_index = robot_state->robotID; //CXT_HASH4(ip_src.s6_addr32[0], ip_dst.s6_addr32[0], src_port, dst_port);

    LeaderState *current = bucket[bucket_index];
    if (current != nullptr)
    {
        current->last_pkt_time = time(nullptr);
        current->s_total_pkts++;
        current->last_recived_robot_state = robot_state;
        return;
    }

}



int leader_get_number_of_states()
{
    int count = 0;
    for (int i = 0; i < BUCKET_SIZE; ++i)
    {
        LeaderState *current = bucket[i];
        while (current != nullptr)
        {
            count++;
            current = current->next;
        }
    }
    return count;
}


franka::RobotState* get_Robotstate_by_RobotID(int RobotID)
{
        LeaderState *current = bucket[RobotID];
        if (current != nullptr)
        {
            return current->last_robot_state;
        }

    return nullptr;
}

LeaderState* get_LeaderState_by_RobotID(int RobotID)
{
        LeaderState *current = bucket[RobotID];
        if (current != nullptr)
        {
            return current;
        }
    return nullptr;
}

double get_DB_threshold_by_RobotID(int RobotID)
{
        LeaderState *current = bucket[RobotID];
        if (current != nullptr)
        {
            return current->Robot_DB_threshold;
        }

    return PROC_DB_threshold;
}
void update_from_json_data(const std::string& json_str, franka::RobotState& robot_state) {
   parse_robotstate_from_json_data(json_str,robot_state);
}

///// SDMBN Local Perflow State Handlers /////////////////////////////////////

char *leader_serialize_state(LeaderState *client, int msgid)
{
    char *buffer = new char[sizeof(LeaderState)];
    std::memcpy(buffer, &client, sizeof(LeaderState));
    return buffer;
}

LeaderState leader_deserialize_state(const char *buffer)
{
    LeaderState data;
    std::memcpy(&data, buffer, sizeof(LeaderState));
    return data;
}

/*  state functions start*/

int leader_local_get_perflow(PerflowKey *key, int id, int raiseEvents)
{
    return 0;
}

int leader_local_put_perflow(int hashkey, PerflowKey *key, char *state)
{
    if (NULL == key || NULL == state)
    {
        return -1;
    }

    struct timeval t1, t2, t3, t4;
     //check if the adaptiv DB is enabled, If NOT, no need to check the state and to update the deadbands value
    if(PROC_IS_DB_adaptive<1){
      return 0;
      }

    struct timeval start_deserialize, end_deserialize;
    gettimeofday(&start_deserialize, NULL);

    FollowerState follower_state = follower_deserialize_state(state);

    franka::RobotState *real_state;
    LeaderState * leader_state;
    for (size_t i = 0; i < BUCKET_SIZE; i++)
    {
        /* code */
        if (bucket[i] != nullptr)
        {
          if (bucket[i]->RobotID == follower_state.RobotID){
                real_state = bucket[i]->last_recived_robot_state;
                leader_state=bucket[i];
                // std::cout << "Real state found: " << real_state << std::endl;
            break;
          }

        }
    }

    franka::RobotState *predicted_state = follower_state.last_robot_states[0];
//    franka::RobotState *real_state = follower_state.last_robot_states[1];
    franka::RobotState *real_state_recived = follower_state.last_recived_robot_states;
    if (predicted_state != nullptr && real_state_recived != nullptr && real_state !=nullptr)
    {

      double d_real = measureDistanceBetweenTwoRobotState(real_state, real_state_recived);
      double d_pred = measureDistanceBetweenTwoRobotState(real_state, predicted_state);
      // std::cout << "d_real: " << d_real << " d_pred: "<< d_pred<< std::endl;

    double prediction_error;
        // Avoid division by zero
    if (fabs(d_real) < 1e-6) {
        prediction_error= 0.0; // No movement detected; error is 0
    }

    // Percentage error
    prediction_error= fabs(d_pred - d_real) / d_real * 100.0;

        // std::cout << "MeasurePredictionError= " << prediction_error << " , d_pred: "<< d_pred << " ,d_real: " << d_real << std::endl;
        float DB_threshold_rr;
        if(DB_threshold_update_method==0){
            if(prediction_error > DB_threshold_update_threshold){
                    DB_threshold_rr=-DB_threshold_decreament_step;
            }else{
                    DB_threshold_rr=DB_threshold_increament_step;
            }
        }else if(DB_threshold_update_method==1){
            if(d_pred > d_real){
                if(d_pred > 0.001){
                    d_pred=0.0005;
                }else{
                    d_pred=d_pred*0.01;
                }
                DB_threshold_rr =-d_pred;
            }else{
                if(d_pred < 0.001){
                    d_pred=0.001;
                }
                 DB_threshold_rr =d_pred;
              }
        }else if(DB_threshold_update_method==2){
            if(d_pred > DB_threshold_update_threshold){
                if(d_pred > 0.001){
                    DB_threshold_rr=-DB_threshold_decreament_step;
                }else{
                    DB_threshold_rr =-d_pred*2;
                }
            }else{
                if(d_pred < 0.00001){
                    DB_threshold_rr=DB_threshold_increament_step;
                }else{
                    DB_threshold_rr=d_pred;
                }
            }
        }else if(DB_threshold_update_method==3){
            if(prediction_error > DB_threshold_update_threshold){
                    DB_threshold_rr=-(DB_threshold_decreament_step+prediction_error*0.001);
            }else{
                    DB_threshold_rr=DB_threshold_increament_step+prediction_error*0.001;
            }
        }

          // DB_threshold_rr =-0.001;
        double DB_threshold=PROC_DB_threshold;
        if(leader_state!=nullptr){
            DB_threshold=leader_state->Robot_DB_threshold;
        }

        DB_threshold =DB_threshold+DB_threshold_rr ; // Set the threshold value for the Deadbands
         if(DB_threshold < DB_threshold_min){
                DB_threshold=DB_threshold_min;
         }else if(DB_threshold > DB_threshold_max){
                 DB_threshold=DB_threshold_max;
          }
          // DB_threshold_rr=0;
          // PROC_DB_threshold=0;
          if(leader_state!=nullptr){
              leader_state->Robot_DB_threshold=DB_threshold;
          }
        // std::cout << " Robot: "<< leader_state->RobotID<< " updated DB_threshold= " << DB_threshold << ", add: "<< DB_threshold_rr << std::endl;
    }
    else
    {
        std::cout << "ERROR: predicted_state or real_state is null" << predicted_state << std::endl;
    }

    return 1;

    return 1;
}

int leader_local_del_perflow(PerflowKey *key, int id)
{
    return 0;
}

int leader_local_del_multiflow(PerflowKey *key, int id, int force)
{
    return 0;
}

// PROC: this function will return the keys (PerflowKey) for current flows connections
int leader_local_get_perflow_keys_info(int id, int items_count)
{
    // MAHDI test
    printf("\nMAHDI:PROC: cxt.c -> local_get_perflow_keys_info\n");

    int count = 0;
    int h = 0;
    PerflowKey selected_keys[BUCKET_SIZE];

    for (h = 0; h < BUCKET_SIZE; h++)
    {
        pthread_mutex_lock(&ConnEntryLock);
        LeaderState *curr = bucket[h];
        while (curr != NULL)
        {
            // Construct key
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

            // 1. serilize the key
            // 2. add the serilization resutts in an array
            if (count >= items_count && items_count != 0)
            {
                break;
            }
            else
            {
                selected_keys[count] = connkey;
                // printf("\nMAHDI:PROC: key added to the list %d \n",count);
            }
            // Increment count
            count++;

            // Clean-up
            // free(state);

            // Move on to next connection
            curr = curr->next;
        }

        pthread_mutex_unlock(&ConnEntryLock);
    }
    // 3. send the array of keys to the controller
    if (items_count == 0)
    {
        items_count = count;
    }
    int result = send_COMMAND_GET_FLOWS_INFO_ack(id, selected_keys, items_count);

    return count;
}
char **batches = NULL;

int leader_local_prepare_flows_for_transfer(PerflowKey *key, int id, int items_count)
{

    return 0;
}

// This function will loop over the bucket_dry and prepare thch batches.
int leader_local_prepare_modified_states_for_transfer(int id, int items_count)
{
    return 1;
}

// int pkt_count=0;
static char csv_content2[10000000] = "";
// struct timeval first_pkt_time;
// bool pkt_processing_statestic_saved=false;
void add_timestamps_csv(long t0, long t1, long t2, long t3, long t4, long t5)
{
    char csv_line[100];
    sprintf(csv_line, "%ld,%ld,%ld,%ld,%ld,%ld\n", t0, t1, t2, t3, t4, t5);
    // print(csv_line);
    // // Concatenate the timestamp to the timestamps variable
    strcat(csv_content2, csv_line);
}

int do_send_prepared_states()
{
    std::cout << "\n do_send_prepared_states()" << std::endl;
    struct timeval t1, t2, t3, t4, finish_time, start_time;
    gettimeofday(&start_time, NULL); // serilazation time
    long start_time_us = (start_time.tv_sec * 1000 * 1000) + start_time.tv_usec;

    int count = 0;
    pthread_mutex_lock(&ConnEntryLock);
    char *curr_prepared_state = batches[0];
    while (curr_prepared_state != NULL)
    {

        gettimeofday(&t1, NULL); // serilazation time
        long t1_us = (t1.tv_sec * 1000 * 1000) + t1.tv_usec;

        gettimeofday(&t2, NULL); // end of serilazation time and the begining of sending time
        long t2_us = (t2.tv_sec * 1000 * 1000) + t2.tv_usec;

        // printf("\nsendig batch:\n%s\n\n",curr_prepared_state);
        // Send perflow state
        int result = sdmbn_send_perflow_batch(curr_prepared_state);
        if (result < 0)
        {
        }
        gettimeofday(&t3, NULL);
        long t3_us = (t3.tv_sec * 1000 * 1000) + t3.tv_usec;

        // Increment count
        count++;

        // Move on to next connection
        curr_prepared_state = batches[count];
        gettimeofday(&t4, NULL);
        long t4_us = (t4.tv_sec * 1000 * 1000) + t4.tv_usec;

        // add_timestamps_csv(t0_us,t1_us,t2_us,t3_us,t4_us,0);
        printf("\nSTATE_TIMES: SEND state:%d, times (t1,t2,t3,t4): %ld, %ld, %ld, %ld\n", count, t1_us, t2_us, t3_us, t4_us);
    }
    pthread_mutex_unlock(&ConnEntryLock);

    gettimeofday(&finish_time, NULL);
    long finish_time_us = (finish_time.tv_sec * 1000 * 1000) + finish_time.tv_usec;
    long duration = finish_time_us - start_time_us;
    printf("\n PROC: finished Sending the prepared states batches, count=%d, start time=%ld , end time=%ld , duration=%ld \n", count, start_time_us, finish_time_us, duration);

    // gettimeofday(&t5, NULL);
    // long t5_us=   (t5.tv_sec * 1000 * 1000) + t5.tv_usec;
    // add_timestamps_csv(t0_us,0,0,0,0,t5_us);

    // printf("\n ---  ---- \n saving the state_processing_components_timestamp csv file \n");
    // write_results_csv(csv_content2,"send_state_time_components");

    //  long sec = t1.tv_sec - t1.tv_sec;
    //  long usec = t1.tv_usec - t1.tv_usec;
    //  long total_export_time = (sec * 1000 * 1000) + usec;
    // long difference= total_export_time- overall_pserz_time;
    // printf("STATS: TIME TO SERIALIZE OVERALL = %ldus , TIME EXPORT = %ldus, difference= %ldus\n", overall_pserz_time,total_export_time,difference);

    return count;
    return 0;
}
int modified_states_count = 0;

int local_send_prepared_states(int id)
{
    struct timeval phase_1_start, phase_1_end, phase_2_start, phase_2_end;

    gettimeofday(&phase_1_start, NULL);
    long phase_1_start_us = (phase_1_start.tv_sec * 1000 * 1000) + phase_1_start.tv_usec;

    std::cout << "PROC: MAHDI: local_send_prepared_states" << std::endl;
    printf("PROC: MAHDI: local_send_prepared_states");
    int count = do_send_prepared_states();
    printf("PROC: MAHDI: local_send_prepared_states phase-1 FINISH, batch count=%d\n ", count);
    gettimeofday(&phase_1_end, NULL);
    long phase_1_end_us = (phase_1_end.tv_sec * 1000 * 1000) + phase_1_end.tv_usec;

    gettimeofday(&phase_2_start, NULL);
    long phase_2_start_us = (phase_2_start.tv_sec * 1000 * 1000) + phase_2_start.tv_usec;
    int count2 = 0;
    if (modified_states_count > 0)
    {
        printf("PROC: MAHDI: local_send_prepared_states phase-2 START ");

        printf("\nPROC: MAHDI: found modified states, count=%d\n", modified_states_count);
        leader_local_prepare_modified_states_for_transfer(id, modified_states_count);
        printf("\nPROC: MAHDI: finish preparing modified states, batches count=%d\n", count2);

        count2 = do_send_prepared_states();
        printf("\nPROC: MAHDI: finish sending modified states, count=%d\n", count2);
        printf("PROC: MAHDI: local_send_prepared_states phase-2 FINISH ");
    }
    else
    {
        printf("\nPROC: MAHDI: no state modified during the preparation  phase , count=%d\n ", modified_states_count);
    }
    gettimeofday(&phase_2_end, NULL);
    long phase_2_end_us = (phase_2_end.tv_sec * 1000 * 1000) + phase_2_end.tv_usec;

    printf("\n Phase-1 batch count=%d , Phase-2 batch count=%d ,STATE_TIMES: SEND batches, phase_1_start_us: %ld, phase_1_end_us: %ld, phase_2_start_us: %ld, phase_2_end_us: %ld\n", count, count2, phase_1_start_us, phase_1_end_us, phase_2_start_us, phase_2_end_us);

    return count + count2;
}

int local_track_prepared_states(uint32_t hash)
{
    printf("\n ** local_track_prepared_states %d \n", hash);
    // pthread_mutex_lock(&ConnEntryLock);
    LeaderState *curr = bucket_dry[hash];

    if (curr == NULL)
    {
        bucket_dry[hash] = bucket[hash];
        modified_states_count++;
        printf("\n ** state is modified, NEW tracked states count=%d , hash=%d\n", modified_states_count, hash);
        return 1;
    }
    // else{
    //     printf("\n ** state is modified, ALREADY tracked states\n");
    // }
    return 0;
}

/* state function end*/
