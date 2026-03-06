#include <iostream>
#include <iomanip>
#include <array>
#include <cstring>
#include <arpa/inet.h>
#include <sys/socket.h>

#include <SDMBN.h>
#include "../include/SDMBNLocal.h"
#include "../include/car_data.h"

#include "../include/path_planner_states_fn.h"
#include "../include/serialize.h"
#include "../include/CarsAppStatistic.h"
#include <random>
#include <chrono>

uint64_t cxtrackerid;

PathPlannerState *bucket[BUCKET_SIZE] = {nullptr};
PreparedState bucket_tmp[BUCKET_SIZE];     // MAHDI:
PathPlannerState *bucket_dry[BUCKET_SIZE]; // MAHDI: the modified states during the preparation phase
pthread_mutex_t ConnEntryLock;
extern int PROC_enable_state_compression;
extern int PROC_enabled_sparse_representation;
extern int filtering_cars_position_type;
extern int filtering_cars_position_threshold;
void cxt_init()
{
    cxtrackerid = 0;
}
int packets_count = 0;

/**
 * This function check if the time duration between the current `state` and the last recived value is less than threshold
 * returns: `False` when the duration less than the threshold ( which mean to ignore the value), else `True`
 *
 */
bool filterStatesByTime(CarData *state)
{

    // const int cache_expiration_time_ms = 1000; // ms

    PathPlannerState *current = bucket[state->ID];
    if (current == nullptr || current->last_messages.size() < 2)
    {
        return false;
    }
    // Convert time_t to std::chrono::system_clock::time_point
    auto current_timePointT = std::chrono::system_clock::from_time_t(state->timestamp);
    auto previous_timePointT = std::chrono::system_clock::from_time_t(current->last_messages[current->last_messages.size() - 1]->time);

    // Calculate the difference in milliseconds
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(current_timePointT - previous_timePointT).count();
    std::cout << "current->last_messages.size() After: " << current->last_messages.size() << " Duration: " << duration << " ,threshold: " << filtering_cars_position_threshold << std::endl;

    if (duration < filtering_cars_position_threshold)
    {
        return true;
    }
    return false;
}


/**
 * This function will ignore the states randomly
 *
 */
bool filterStatesRandomly( CarData *state)
{

    PathPlannerState *current = bucket[state->ID];
    if (current == nullptr || current->last_messages.size() < 2)
    {
        return false;
    }

    unsigned seed = std::chrono::system_clock::now().time_since_epoch().count();
    std::mt19937 gen(seed);             // Seed the generator
    std::bernoulli_distribution d((float)filtering_cars_position_threshold/10);
    return d(gen);
}

/**
 * This function check will igonre the position if the distance from the previous value less than `filtering_cars_position_threshold`
 *
 */
bool filterStatesByDistance( CarData *state)
{

    // const int cache_expiration_time_ms = 1000; // ms

    PathPlannerState *current = bucket[state->ID];
    if (current == nullptr || current->last_messages.size() < 2)
    {
        return false;
    }

    double deltaX = state->car_x - current->last_messages[current->last_messages.size() - 1]->car_x;
    double deltaY = state->car_y - current->last_messages[current->last_messages.size() - 1]->car_y;
    double distance=sqrt(deltaX * deltaX + deltaY * deltaY);
    if (distance < filtering_cars_position_threshold)
    {
        return true;
    }
    return false;
}


/***
 * This function will handle the recived RobotState from the leader, It will initilize a new PathPlannerState if not exist
 * Or update the current PathPlannerState e.g. the last_states and the timestamps
 */
void planner_add_or_update_client_state(sockaddr_in client_addr, sockaddr_in server_addr, CarData *state, ssize_t packet_size)
{
    // Create hash key based on source IP and port (simplified hashing for illustration)
    packets_count++;
    // std::cout << "\n planner_add_or_update_client_state called count: " << packets_count << std::endl;
    // client_addr.
    struct in6_addr ip_src;
    struct in6_addr ip_dst;
    ip_src.s6_addr32[0] = client_addr.sin_addr.s_addr;
    ip_dst.s6_addr32[0] = server_addr.sin_addr.s_addr;
    uint16_t src_port = ntohs(client_addr.sin_port);
    uint16_t dst_port = ntohs(server_addr.sin_port);
    // std::cout << "\n state->ID: " << state->ID << std::endl;

    // uint16_t bucket_index = client_addr.sin_port % BUCKET_SIZE;
    // uint32_t bucket_index = CXT_HASH4(ip_src.s6_addr32[0], ip_dst.s6_addr32[0], src_port, dst_port);
    uint32_t bucket_index = state->ID;

    PathPlannerState *current = bucket[bucket_index];
    if (current != nullptr)
    {
        // if(current->last_message !=nullptr){
        //     delete current->last_message;
        // }
        // Filter the `last_messages` to reduce the state size and have random shape of the state
        switch (filtering_cars_position_type)
        {
        case 1:
            std::cout<< "filterStatesByTime, filtering_cars_position_threshold= "<< filtering_cars_position_threshold <<std::endl;

            if (filterStatesByTime(state))
            {
                return;
            }
            break;
        case 3:
            std::cout<< "filterStatesRandomly, filtering_cars_position_threshold= "<< filtering_cars_position_threshold <<std::endl;

            if (filterStatesRandomly(state))
            {
                return;
            }
            break;
        case 4:
            std::cout<< "filterStatesByDistance, filtering_cars_position_threshold= "<< filtering_cars_position_threshold <<std::endl;
            if (filterStatesByDistance(state))
            {
                return;
            }
            break;
        default:
            break;
        }

        current->last_pkt_time = time(nullptr);
        current->s_total_pkts++;
        current->s_total_bytes += packet_size;
        current->last_messages.push_back(state->toCarPosition());
        current->last_response_time = time(nullptr);

        return;
    }
    cxtrackerid++;
    PathPlannerState *new_client = new PathPlannerState();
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
    // new_client->last_message = state;
    new_client->last_messages.push_back(state->toCarPosition());
    new_client->ID = state->ID;
    new_client->last_response_time = time(nullptr);
}

PathPlannerState *get_PathPlannerState_by_ID(int ID)
{
    return bucket[ID];
}

int planner_get_number_of_states()
{
    int count = 0;
    for (int i = 0; i < BUCKET_SIZE; ++i)
    {
        PathPlannerState *current = bucket[i];
        if (current != nullptr)
        {
            count++;
        }
    }
    return count;
}

double round_double(double value, int precision)
{
    double factor = std::pow(10.0, precision);
    return std::round(value * factor) / factor;
}

std::vector<CarPosition *> deltaEncode(const std::vector<CarPosition *> &positions)
{
    std::vector<CarPosition *> deltas;
    if (positions.empty())
        return deltas;

    deltas.push_back(positions[0]);

    for (size_t i = 1; i < positions.size(); ++i)
    {
        CarPosition *delta = new CarPosition();
        delta->lane = positions[i]->lane - positions[i - 1]->lane;
        delta->time = positions[i]->time - positions[i - 1]->time;
        delta->car_x = round_double(positions[i]->car_x - positions[i - 1]->car_x, 4);
        delta->car_y = round_double(positions[i]->car_y - positions[i - 1]->car_y, 4);
        delta->car_s = round_double(positions[i]->car_s - positions[i - 1]->car_s, 4);
        delta->car_d = round_double(positions[i]->car_d - positions[i - 1]->car_d, 4);
        delta->car_yaw = round_double(positions[i]->car_yaw - positions[i - 1]->car_yaw, 4);
        delta->car_speed = round_double(positions[i]->car_speed - positions[i - 1]->car_speed, 4);
        deltas.push_back(delta);
    }

    return deltas;
}

void deltaDecode(std::vector<CarPosition *> &deltas)
{
    if (deltas.empty())
        return;

    // Start from index 1 (index 0 is the base value)
    for (size_t i = 1; i < deltas.size(); ++i)
    {
        // Get previous reconstructed position
        CarPosition *prev = deltas[i - 1];
        CarPosition *current = deltas[i];

        // Reconstruct original values by accumulating deltas
        current->lane = prev->lane + current->lane;
        current->time = prev->time + current->time;
        current->car_x = prev->car_x + current->car_x;
        current->car_y = prev->car_y + current->car_y;
        current->car_s = prev->car_s + current->car_s;
        current->car_d = prev->car_d + current->car_d;
        current->car_yaw = prev->car_yaw + current->car_yaw;
        current->car_speed = prev->car_speed + current->car_speed;
    }
}

///// SDMBN Local Perflow State Handlers /////////////////////////////////////

// char *planner_serialize_state(PathPlannerState *client, int msgid)
// {
//     char *buffer = new char[sizeof(PathPlannerState)];
//     std::memcpy(buffer, &client, sizeof(PathPlannerState));
//     return buffer;
// }

/*  state functions start*/

int planner_local_get_perflow(PerflowKey *key, int id, int raiseEvents)
{
    return 0;
}

int planner_local_put_perflow(int hashkey, PerflowKey *key, char *state)
{
    if (NULL == key || NULL == state)
    {
        return -1;
    }

    // struct timeval t1, t2, t3, t4;

    // ClientState stateObj ;
    std::cout << "deserializing connection struct with multi flow state " << std::endl;

    struct timeval start_deserialize, end_deserialize;
    gettimeofday(&start_deserialize, NULL);
    // std::cout << "\n ******* start deserialize_state ******* " << state << std::endl;

    PathPlannerState stateObj = planner_deserialize_state(state);

    if (PROC_enable_state_compression > 0)
    {
        deltaDecode(stateObj.last_messages);
    }

    // PathPlannerState stateObj = planner_deserialize_state(state);
    // std::cout << "\n ******* FINISH deserialize_state ******* " << stateObj << std::endl;

    // gettimeofday(&t1, NULL); // serilazation time
    // long t1_us = (t1.tv_sec * 1000 * 1000) + t1.tv_usec;

    uint16_t src_port = ntohs(stateObj.s_port);
    uint16_t dst_port = ntohs(stateObj.d_port);

    bucket[stateObj.ID] = &stateObj;
    std::cout << " \n ******* State added ******* " << std::endl;

    return 1;
}

int planner_local_del_perflow(PerflowKey *key, int id)
{
    return 0;
}

int planner_local_del_multiflow(PerflowKey *key, int id, int force)
{
    return 0;
}


/// MAHDI: PROC: implement the new workflow
// PROC: this function will return the keys (PerflowKey) for current flows connections
int planner_local_get_perflow_keys_info(int id, int items_count)
{
    // // MAHDI test
    // printf("\nMAHDI:PROC: cxt.c -> local_get_perflow_keys_info\n");

    int count = 0;

    return count;
}
char **batches = NULL;

extern std::unique_ptr<CarsAppStatistic> app_statistics;
int states_batches_count, states_acks_count, states_sent_count = 0;
struct timeval state_prepare_started_at, state_prepare_finished_at, state_transfer_started_at, state_transfer_endeded_at;
int planner_local_prepare_flows_for_transfer(PerflowKey *key, int id, int items_count)
{
    gettimeofday(&state_prepare_started_at, NULL);

    // MAHDI test
    printf("\nPROC:MAHDI: local_prepare_flows_for_transfer, required items count=%d\n", items_count);
    // return 0;
    batches = (char **)malloc(sizeof(char) * 10000000);
    if (batches == NULL)
    {
        perror("malloc");
        // printf("\nPROC:MAHDI: local_prepare_flows_for_transfe ERROR malloc");

        exit(EXIT_FAILURE);
    }
    int numBatches = 0;

    char *currentBatch = NULL;
    int batchSize = 0;
    int currentBatchSize = 0;
    int statesCountInBatch = 0;
    char *state_msg_string = NULL;
    int overall_pstate_size = 0;
    // TODO: PROC: reset the bucket_tmp to make it empty
    // if (NULL == key)
    // {
    //     printf("\nPROC:MAHDI: local_prepare_flows_for_transfe Key null");

    //     return -1;
    // }

    int count = 0;
    int h = 0;
    for (h = 0; h < BUCKET_SIZE; h++)
    {
        // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- for \n");

        pthread_mutex_lock(&ConnEntryLock);
        PathPlannerState *curr = bucket[h];

        if (curr != NULL)
        {
            if (count >= items_count && items_count != 0)
            {
                pthread_mutex_unlock(&ConnEntryLock);
                break;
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

            // printf("\n tt2\n");

            // Custom processing:
            //  compression Delta Encoding
            if (PROC_enable_state_compression > 0)
            {
                auto d_last_messages = deltaEncode(curr->last_messages);
                // std::cout<< " in prepare states function PROC_enabled_sparse_representation" << PROC_enabled_sparse_representation << std::endl;
                if (PROC_enabled_sparse_representation > 0)
                {
                    preparedState.state = (char *)planner_serialize_state(curr, d_last_messages, true, true, id);
                }
                else
                {
                    preparedState.state = (char *)planner_serialize_state(curr, d_last_messages, true, false, id);
                }
                // printf("\n tt24\n");
            }
            else
            {
                preparedState.state = (char *)planner_serialize_state(curr, curr->last_messages, false, false, id);
            }
            preparedState.connkey = &connkey;
            preparedState.hashkey = hashkey;
            preparedState.seq = count;
            bucket_tmp[count] = preparedState;

            // printf("\n tt0\n");
            /// save the json string
            state_msg_string = PreparedState_to_string(id, preparedState.connkey, preparedState.state, preparedState.hashkey, preparedState.seq);
            int state_size = strlen(state_msg_string);
            if (state_msg_string != NULL)
            {
                currentBatchSize = batchSize + state_size + 1;

                if (currentBatchSize > MAX_BATCH_SIZE || batchSize == 0)
                {
                    // Start a new batch
                    printf("\n- t-0 creating new batch, count=%d\n", numBatches);
                    int b_size = MAX_BATCH_SIZE;
                    if (state_size >= MAX_BATCH_SIZE)
                    {
                        b_size = state_size;
                        printf("\n state size is bigger than MAX_BATCH_SIZE, state size= %d\n", state_size);
                    }
                    currentBatch = (char *)malloc(sizeof(char) * b_size + 2);
                    if (currentBatch == NULL)
                    {
                        perror("malloc");
                        pthread_mutex_unlock(&ConnEntryLock);
                        exit(EXIT_FAILURE);
                    }
                    // *currentBatch = '[';
                    *currentBatch = '\0';
                    // strcat(currentBatch, "[");
                    batches[numBatches] = currentBatch;
                    numBatches++;
                    batchSize = 0;
                    statesCountInBatch = 0;
                    // currentBatchSize = batchSize + strlen(state_msg_string) + 1;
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
                overall_pstate_size += batchSize;


                free(state_msg_string);
                // free(currentBatch);
            }

            count++;
            // Move on to next connection
            // printf("\n Moving to the next state\n");
        }

        pthread_mutex_unlock(&ConnEntryLock);
    }
    // fix json array ending
    for (int i = 0; i < numBatches; i++)
    {
        int str_len = strlen(batches[i]);
        char last_char = batches[i][str_len - 1];
        // printf("\n\nLAST CHAR: %c",last_char);

        if (last_char != ']')
        {
            strcat(batches[i], "]");
        }

        // if()
    }

    // printf("\nNumber of batches %d\n", numBatches);
    states_batches_count = numBatches;
    states_sent_count = count;
    std::cout << "batches[0]:\n"
              << batches[0] << "\n\n"
              << std::endl;

    // printf("\n %s\n",batches[numBatches-2]);
    // printf("\n %s\n",batches[numBatches-1]);

    printf("\n PROC: finish preparing states for transfer, batchs: %d ,states count=%d, overall_pstate_size=%d \n", numBatches, count, overall_pstate_size);
    gettimeofday(&state_prepare_finished_at, NULL);

    return count;
}

// This function will loop over the bucket_dry and prepare thch batches.
int planner_local_prepare_modified_states_for_transfer(int id, int items_count)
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
    gettimeofday(&state_transfer_started_at, NULL);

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
    // return 0;
}
int modified_states_count = 0;

int planner_local_send_prepared_states(int id)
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
        planner_local_prepare_modified_states_for_transfer(id, modified_states_count);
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

int local_prepare_and_send_states(int id)
{
    std::cout << "\n local_prepare_and_send_states()" << std::endl;

    // is_statetransfer_running=true;
    // std::cout << "calling planner_local_prepare_flows_for_transfer()"<< std::endl;
    states_sent_count = planner_local_prepare_flows_for_transfer(nullptr, 1, 0);
    if (states_sent_count < 1)
    {
        // is_statetransfer_running=false;
        std::cout << "\nstates_sent_count<1" << std::endl;

        return -1;
    }
    std::cout << "\n planner_local_send_prepared_states()" << std::endl;

    gettimeofday(&state_transfer_started_at, NULL);
    // states_batches_count=get_prepared_batches_count();
    if (states_batches_count > 0)
    {
        planner_local_send_prepared_states(id);
    }
    else
    {
        //   is_statetransfer_running=false;
    }
    return states_batches_count;
}

int local_track_prepared_states(uint32_t hash)
{
    printf("\n ** local_track_prepared_states %d \n", hash);
    // pthread_mutex_lock(&ConnEntryLock);
    PathPlannerState *curr = bucket_dry[hash];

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

int local_handle_batch_Ack(int id)
{
    // if(states_batches_count<1){
    //     return 0;
    // }
    states_acks_count++;
    std::cout << " ***************** Ack Recived ******* ---- Sent: " << states_batches_count << " Acks: " << states_acks_count << std::endl;
    if (states_acks_count >= states_batches_count)
    {
        gettimeofday(&state_transfer_endeded_at, NULL);

        // struct timeval ,,,;

        long state_prepare_started_at_us = (state_prepare_started_at.tv_sec * 1000 * 1000) + state_prepare_started_at.tv_usec;
        long state_prepare_finished_at_us = (state_prepare_finished_at.tv_sec * 1000 * 1000) + state_prepare_finished_at.tv_usec;
        long state_transfer_started_at_us = (state_transfer_started_at.tv_sec * 1000 * 1000) + state_transfer_started_at.tv_usec;
        long state_transfer_endeded_at_us = (state_transfer_endeded_at.tv_sec * 1000 * 1000) + state_transfer_endeded_at.tv_usec;
        app_statistics->addTransferTime(state_prepare_started_at_us, state_prepare_finished_at_us, state_transfer_started_at_us, state_transfer_endeded_at_us, states_batches_count, states_sent_count);
        std::cout << " ***************** State Stransfer Finished ******* \n*** Sent: "
                  << states_batches_count
                  << " Acks: "
                  << states_acks_count

                  << " states_sent_count: "
                  << states_sent_count
                  << std::endl;

        states_batches_count = 0;
        states_acks_count = 0;
        states_sent_count = 0;
    }
    return 0;
}
/* state function end*/
