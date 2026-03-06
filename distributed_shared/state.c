#include <stdlib.h>
#include "SDMBN.h"
#include "SDMBNCore.h"
#include "SDMBNConn.h"
#include "SDMBNDebug.h"
#include "SDMBNJson.h"
#include "SDMBNConfig.h"
#include "event.h"
#include "state.h"
#include <json/json.h>
#include <pthread.h>
#include <sys/time.h>
#include <string.h>
#include <stdio.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include<sys/stat.h>    //for struct stat, stat()
#define DEST_SRV_IP "192.168.0.2" // shouldnt this be fixed. FAST must tell who is the destination and port
#define DEST_SRV_PORT (7792)      // ditto
#define max_hosts 10
#define STATEPORT (7792)
#include "proc_command.h";
// Thread for handling state messages
static pthread_t state_thread_1;
static pthread_t state_thread_2;

static pthread_t listen_thread;
static pthread_t client_thread;

// Connection for state messages
int sdmbn_conn_state = -1;

// state number for second client
int sdmbn_conn_second_state = -1;

// state number for listen thread
int sdmbn_conn_listen_state = -1;

// first send state
int first_send = 0;

// first receive state
int first_receive = 0;

// test IP address already exists
int exist = -1;

// char destHostList[sdmbn_config.max_dest_hosts][INET_ADDRSTRLEN];
// int destPortList
// memset(ip, 0, sizeof(ip));

DestHostList destHostList[max_hosts]; // for FAST
int hostCount = 0;                    // for FAST
extern int state_sent_total;
// char stateIP[INET_ADDRSTRLEN];
static void set_local_host_info(char *stateIP, int statePort)
{
    json_object *msg = json_compose_send_local_host_info(stateIP, statePort);
    json_send(msg, sdmbn_conn_state); // note that this is sent via state channel
    json_object_put(msg);
}

static void send_delete_perflow_ack(int id, int count)
{
    json_object *ack = json_compose_delete_perflow_ack(id, count);
    json_send(ack, sdmbn_conn_state);
    json_object_put(ack);
}

static void send_delete_multiflow_ack(int id, int count)
{
    json_object *ack = json_compose_delete_multiflow_ack(id, count);
    json_send(ack, sdmbn_conn_state);
    json_object_put(ack);
}

static void send_get_perflow_ack(int id, int count)
{
    json_object *ack = json_compose_get_perflow_ack(id, count);
    json_send(ack, sdmbn_conn_state);
    json_object_put(ack);
}

//this will send the ack to the src NF using the p2p channel
static void send_put_perflow_ack(int id, int hashkey,PerflowKey *key)
{
    json_object *ack = json_compose_put_perflow_ack(id, hashkey,NULL);
    // json_send(ack, sdmbn_conn_event);
    json_send(ack, sdmbn_conn_second_state);
    json_object_put(ack);
}

// This will send the ack to the controller using the events channel
static void send_put_perflow_controller_ack(int id, int hashkey,PerflowKey *key)
{
    printf("\nsending put_perflow_ack to the controller\n");
    json_object *ack = json_compose_put_perflow_ack(id, hashkey,key);
    json_send(ack, sdmbn_conn_event);
    json_object_put(ack);
}

static void send_get_multiflow_ack(int id, int count)
{
    json_object *ack = json_compose_get_multiflow_ack(id, count);
    json_send(ack, sdmbn_conn_state);
    json_object_put(ack);
}

static void send_put_multiflow_ack(int id, int hashkey)
{
    json_object *ack = json_compose_put_multiflow_ack(id, hashkey);
    json_send(ack, sdmbn_conn_event);
    json_object_put(ack);
}

static void send_get_allflows_ack(int id, int count)
{
    json_object *ack = json_compose_get_allflows_ack(id, count);
    json_send(ack, sdmbn_conn_state);
    json_object_put(ack);
}

static void send_put_allflows_ack(int id, int hashkey)
{
    json_object *ack = json_compose_put_allflows_ack(id, hashkey);
    json_send(ack, sdmbn_conn_event);
    json_object_put(ack);
}

static void send_get_config_ack(int id, int count)
{
    json_object *ack = json_compose_get_config_ack(id, count);
    json_send(ack, sdmbn_conn_state);
    json_object_put(ack);
}

static void send_put_config_ack(int id, int hashkey)
{
    json_object *ack = json_compose_put_config_ack(id, hashkey);
    json_send(ack, sdmbn_conn_event);
    json_object_put(ack);
}

static void send_error(int id, int hashkey, char *cause)
{
    json_object *error = json_compose_error(id, hashkey, cause);
    json_send(error, sdmbn_conn_state);
    json_object_put(error);
}

static int get_destination_info(json_object *msg, int id)
{
    json_object *stateip_field = json_object_object_get(msg, FIELD_STATEIP);
    if (NULL == stateip_field)
    {
        ERROR_PRINT("FAST: Destination not found. Cannot perform further step");
        send_error(id, -1, ERROR_MALFORMED);
        return -1;
    }
    json_object *stateport_field = json_object_object_get(msg, FIELD_STATEPORT);

    //    json_object *stateIpObj = json_object_object_get(destmb_field, "stateIp");
    const char *stateIp = json_object_get_string(stateip_field);
    //    json_object *statePortObj = json_object_object_get(destmb_field, "statePort");
    int statePort = json_object_get_int(stateport_field);

    //    printf("%s IP Address:%s\n", stateIp);
    INFO_PRINT("IP Address: ip=%s, port=%d", stateIp, statePort);

    strcpy(destHostList[hostCount].hostIP, stateIp);
    destHostList[hostCount].hostPort = statePort;
    hostCount++;
}

static int handle_get_perflow(json_object *msg, int id)
{

    // Check if command is supported
    if (NULL == sdmbn_locals->get_perflow)
    {
        send_error(id, -1, ERROR_UNSUPPORTED);
        return -1;
    }

    // Parse key
    json_object *key_field = json_object_object_get(msg, FIELD_KEY);
    if (NULL == key_field)
    {
        ERROR_PRINT("Get perflow has no key");
        send_error(id, -1, ERROR_MALFORMED);
        return -1;
    }
    PerflowKey key;
    json_parse_perflow_key(key_field, &key);

    // Get raiseEvents flag
    json_object *raiseEvents_field = json_object_object_get(msg, FIELD_RAISEEVENTS);
    if (NULL == raiseEvents_field)
    {
        ERROR_PRINT("JSON from controller has no raiseEvents field");
        send_error(id, -1, ERROR_MALFORMED);
        return -1;
    }
    int raiseEvents = json_object_get_int(raiseEvents_field);

    // Wait for get lock to release
    INFO_PRINT("Wait for get lock to release");
    pthread_mutex_lock(&sdmbn_lock_get);
    INFO_PRINT("Get lock released");

#ifdef SDMBN_STATS
    // Update statistics
    struct timeval start_get, end_get;
    gettimeofday(&start_get, NULL);
#endif

    // Set up extensions
    SDMBNExt *exts = NULL;
    if (sdmbn_config.max_get_flows > 0)
    {
        SDMBNExt maxChunks;
        maxChunks.id = SDMBN_EXT_MAX_CHUNKS;
        maxChunks.data = &(sdmbn_config.max_get_flows);
        maxChunks.next = NULL;
        exts = &maxChunks;
    }

    int count = sdmbn_locals->get_perflow(&key, id, raiseEvents, exts); // FAST: this will actually call a local_get_perflow in prads cxt.c line 590
    printf("\nFAST: number of count: %d\n", count);
    if (count < 0)
    {
        ERROR_PRINT("Local get perflow function failed");
        send_error(id, -1, ERROR_INTERNAL);
        return -1;
    }

    // Send ACK
    send_get_perflow_ack(id, count);

    // Release get lock
    pthread_mutex_unlock(&sdmbn_lock_get);

#ifdef SDMBN_STATS
    // Update statistics
    gettimeofday(&end_get, NULL);
    long sec = end_get.tv_sec - start_get.tv_sec;
    long usec = end_get.tv_usec - start_get.tv_usec;
    long total = (sec * 1000 * 1000) + usec;
    sdmbn_stats.gets_per_time += total;
    sdmbn_stats.gets_per_count++;
    STATS_PRINT("STATS (tung): gets_per_count=%d, gets_per_time=%ldus",
                sdmbn_stats.gets_per_count, sdmbn_stats.gets_per_time);
    STATS_PRINT("STATS (tung): num_states_moved = %d", count);
    STATS_PRINT("GETPER,%ld.%ld,%ld.%ld,", start_get.tv_sec, start_get.tv_usec,
                end_get.tv_sec, end_get.tv_usec);
#endif

    return 1;
}

// This func will be called prads cxt.c line 590
 char* PreparedState_to_string(int id, PerflowKey *key, char *state, int hashkey,
                       int seq)
{
    json_object *msg = json_compose_put_perflow_state(id, key, state, hashkey, seq);
    char* result = jsonmsg_to_string(msg);
    return result;
}
// This func will be called prads cxt.c line 590
int sdmbn_send_perflow(int id, PerflowKey *key, char *state, int hashkey,
                       int seq)
{
 printf("\n sdmbn_send_perflow,\n");
    if (NULL == key || NULL == state || seq < 0)
    {
         if (NULL == key){
                       printf("\n sdmbn_send_perflow,  NULL == key \n");

        }
        if (NULL == state){
                       printf("\n sdmbn_send_perflow,  NULL == state \n");

        }
        if (seq < 0){
                       printf("\n sdmbn_send_perflow, seq < 0 \n");

        }
         return -1; }
    printf("----------------------sdmbn_send_perflow-----------------------------------");
    // Send perflow support state
    json_object *msg = json_compose_put_perflow_state(id, key, state, hashkey,
                                                      seq);
    int result = json_send(msg, sdmbn_conn_listen_state);
    printf("\nAttempt to send state to destination %d \n", sdmbn_conn_listen_state);
    // printf("\n FAST: How state looks like %s\n", state);

    // if this time is first send, send to the controller
    if (first_send == 0)
    {
        json_object *msg1 = json_compose_perflow_state(id, key, state, hashkey, seq);

        json_send(msg1, sdmbn_conn_state);
        first_send = 1;
    }

    // Free JSON object
    json_object_put(msg);

    return result;
}
#include <signal.h>
// This func will be called prads cxt.c line 590
int sdmbn_send_perflow_batch( char *state_batch )
{
    signal(SIGPIPE, SIG_IGN);//will prevent the app from crash in case the socket is closed during sending the data
//    printf("----------------------sdmbn_send_perflow_batch-----------------------------------");
    // printf("\nBEFORE Attempt to send state batch to destination");
    int result = string_send(state_batch, sdmbn_conn_listen_state);
    // printf("\nAttempt to send state batch to destination, connection id: %d \n", sdmbn_conn_listen_state);
    // printf("\n FAST: How state looks like %s\n", state);

    // Free JSON object
    json_object_put(state_batch);

    return result;
}

static char timestamps[10000] = "";
//Time stamps of recieving put_per_flow_ack from dest NF
// static char timestamps_recieve_put_perflow_ack[10000] = "";

static struct timeval first_state_receive_at;

static int handle_put_perflow(json_object *msg, int id)
{

    // Check if command is supported
    if (NULL == sdmbn_locals->put_perflow)
    {
        send_error(id, -1, ERROR_UNSUPPORTED);
        return -1;
    }

    struct timeval t0,t5,t6;
    gettimeofday(&t0, NULL);
    long t0_us=   (t0.tv_sec * 1000 * 1000) + t0.tv_usec;
    printf("\nSTATE_TIMES: PUT (t0): %ld\n",t0_us);

    if (first_receive == 0)
    {
        struct timeval first_receive;
        gettimeofday(&first_receive, NULL);
        // printf("first_receive_time=%ld.%ld/1000us", first_receive.tv_sec, first_receive.tv_usec);
    }

#ifdef SDMBN_STATS
    // Update statistics
    struct timeval start_put, end_put;
    gettimeofday(&start_put, NULL);
#endif

    // Parse hashkey
    json_object *hashkey_field = json_object_object_get(msg, FIELD_HASHKEY);
    if (NULL == hashkey_field)
    {
        ERROR_PRINT("Put perflow has no hashkey");
        send_error(id, -1, ERROR_MALFORMED);
        return -1;
    }
    int hashkey = json_object_get_int(hashkey_field);

    // Parse key
    json_object *key_field = json_object_object_get(msg, FIELD_KEY);
    if (NULL == key_field)
    {
        ERROR_PRINT("Put perflow has no key");
        send_error(id, hashkey, ERROR_MALFORMED);
        return -1;
    }
    PerflowKey key;
    json_parse_perflow_key(key_field, &key);

    // Parse state
    json_object *state_field = json_object_object_get(msg, FIELD_STATE);
    if (NULL == state_field)
    {
        ERROR_PRINT("Put perflow has no state");
        send_error(id, hashkey, ERROR_MALFORMED);
        return -1;
    }
    char *state = (char *)json_object_get_string(state_field);

    // Call MB-specific function
    int result = sdmbn_locals->put_perflow(hashkey, &key, state);
    if (result < 0)
    {
        ERROR_PRINT("Local put perflow function failed");
        send_error(id, hashkey, ERROR_INTERNAL);
        return -1;
    }

    // Increment number of active flows
    sdmbn_stats.flows_active++;

    gettimeofday(&t5, NULL);
    long t5_us=   (t5.tv_sec * 1000 * 1000) + t5.tv_usec;
    printf("\nSTATE_TIMES: PUT (t5): %ld\n",t5_us);
    // Send ACK
    send_put_perflow_ack(id, hashkey,&key);


    gettimeofday(&t6, NULL);
    long t6_us=   (t6.tv_sec * 1000 * 1000) + t6.tv_usec;
    printf("\nSTATE_TIMES: PUT (t6): %ld\n",t6_us);

#ifdef SDMBN_STATS
    // Update statistics
    gettimeofday(&end_put, NULL);
    long sec = end_put.tv_sec - start_put.tv_sec;
    long usec = end_put.tv_usec - start_put.tv_usec;
    long total = (sec * 1000 * 1000) + usec;
    sdmbn_stats.puts_per_time += total;
    sdmbn_stats.puts_per_count++;
    STATS_PRINT("STATS: puts_per_count=%d, puts_per_time=%ldus",sdmbn_stats.puts_per_count, sdmbn_stats.puts_per_time);
    // STATS_PRINT("PUTPER,%ld.%ld,%ld.%ld", start_put.tv_sec,start_put.tv_usec, end_put.tv_sec, end_put.tv_usec);
#endif


    // if(sdmbn_stats.puts_per_count==500){
    //     add_result_csv();
    //     write_results_csv(timestamps,"dest_ack_send_timestamps");
    // }else if(sdmbn_stats.puts_per_count<500){
    //     add_result_csv();
    // }

    return result;
}
int total_state_put=0;
long total_put_time=0;
int batches_recived_count=0;
static int handle_put_perflow_batch(json_object *batch)
{
    // printf("\n ------ in handle_put_perflow_batch function ----------\n");
    int n = json_object_array_length(batch);
    // printf("\n ------ number of elements = %d\n",n);
    int result=0;
    const char *str;
    int id, hashkey;
//    struct timeval t0,t5,t6;
    batches_recived_count++;
    state_sent_total++;
//    gettimeofday(&t0, NULL);
//    long t0_us=   (t0.tv_sec * 1000 * 1000) + t0.tv_usec;

   for (int i=0;i<n; i++)
   {
                // printf("\n Handling state in batch i = %d\n",i);

                json_object *msg=json_object_array_get_idx(batch, i);
                // str= json_object_get_string(msg);
                //  printf("The value at %i position is: %s\n", i, str);

                        // Get message id
                    json_object *id_field = json_object_object_get(msg, FIELD_ID);
                    if (NULL == id_field)
                    {
                        printf("JSON from controller has no id: %s", msg);
                        send_error(-1, -1, ERROR_MALFORMED);
                        // Free JSON object
                        json_object_put(msg);
                        continue;
                    }
                     id = json_object_get_int(id_field);

                // return 1;
                // Check if command is supported
                if (NULL == sdmbn_locals->put_perflow)
                {
                    printf("\nError sdmbn_locals->put_perflow \n");
                    send_error(id, -1, ERROR_UNSUPPORTED);
                    return -1;
                }



                if (first_receive == 0)
                {
                    struct timeval first_receive;
                    gettimeofday(&first_receive, NULL);
                    // printf("first_receive_time=%ld.%ld/1000us", first_receive.tv_sec, first_receive.tv_usec);
                }

            #ifdef SDMBN_STATS
                // Update statistics
                struct timeval start_put, end_put;
                gettimeofday(&start_put, NULL);
            #endif

                // Parse hashkey
                json_object *hashkey_field = json_object_object_get(msg, FIELD_HASHKEY);
                if (NULL == hashkey_field)
                {
                    ERROR_PRINT("Put perflow has no hashkey");
                    send_error(id, -1, ERROR_MALFORMED);
                    return -1;
                }
                hashkey = json_object_get_int(hashkey_field);

                // Parse key
                json_object *key_field = json_object_object_get(msg, FIELD_KEY);
                if (NULL == key_field)
                {
                    ERROR_PRINT("Put perflow has no key");
                    send_error(id, hashkey, ERROR_MALFORMED);
                    return -1;
                }
                PerflowKey key;
                json_parse_perflow_key(key_field, &key);

                // Parse state
                json_object *state_field = json_object_object_get(msg, FIELD_STATE);
                if (NULL == state_field)
                {
                    ERROR_PRINT("Put perflow has no state");
                    send_error(id, hashkey, ERROR_MALFORMED);
                    return -1;
                }
                char *state = (char *)json_object_get_string(state_field);

                // Call MB-specific function
                result = sdmbn_locals->put_perflow(hashkey, &key, state);
                if (result < 0)
                {
                    ERROR_PRINT("Local put perflow function failed");
                    send_error(id, hashkey, ERROR_INTERNAL);
                    return -1;
                }
                total_state_put++;
                // Increment number of active flows
                sdmbn_stats.flows_active++;

//                gettimeofday(&t5, NULL);
//                long t5_us=   (t5.tv_sec * 1000 * 1000) + t5.tv_usec;
                // printf("\nSTATE_TIMES: PUT (t5): %ld\n",t5_us);
                // Send ACK
                // send_put_perflow_ack(id, hashkey,&key);

                //This line will remove the filter attached to this state flow( Buffer / DROP) packets
                if (buffer_enabled_for_new_flows > 0 )
                {
                    // printf("\nAFTER state put, \nprocess and remove the flow filter for this state: action: %s \n",buffer_enabled_for_new_flows_action);
                    events_remove_filter(&key, 1);
                    // events_remove_first_filter(1);
                }
            #ifdef SDMBN_STATS
                // Update statistics
                gettimeofday(&end_put, NULL);
                long sec = end_put.tv_sec - start_put.tv_sec;
                long usec = end_put.tv_usec - start_put.tv_usec;
                long total = (sec * 1000 * 1000) + usec;
                sdmbn_stats.puts_per_time += total;
                sdmbn_stats.puts_per_count++;
                // STATS_PRINT("STATS: puts_per_count=%d, puts_per_time=%ldus",sdmbn_stats.puts_per_count, sdmbn_stats.puts_per_time);
                // STATS_PRINT("PUTPER,%ld.%ld,%ld.%ld", start_put.tv_sec,start_put.tv_usec, end_put.tv_sec, end_put.tv_usec);
            #endif


                // if(sdmbn_stats.puts_per_count==500){
                //     add_result_csv();
                //     write_results_csv(timestamps,"dest_ack_send_timestamps");
                // }else if(sdmbn_stats.puts_per_count<500){
                //     add_result_csv();
                // }
    }


    send_put_perflow_ack(id, hashkey,NULL);

    return result;
}
static int ack_count=0;
static int controller_acks_count=0;
static int handle_put_perflow_ack(json_object *msg, int id)
{

    // printf("\nNEW handle_put_perflow_ack, recived=%d , sent=%d\n",ack_count,state_sent_total);
    ack_count++;
    // add_timestamp_to_csv_content(&timestamps_recieve_put_perflow_ack);

    // Check if command is supported
    if (NULL != sdmbn_locals->handle_batch_Ack)
    {
        sdmbn_locals->handle_batch_Ack(id);
        // printf("\nsdmbn_locals->handle_batch_Ack is NOT NULL");

        // send_error(id, -1, ERROR_UNSUPPORTED);
        // return 0;
    }else{
        // printf("\nsdmbn_locals->handle_batch_Ack is NULL");
        if (NULL != sdmbn_locals->local_prepare_flows_for_transfer){
            // printf("\nsdmbn_locals->local_prepare_flows_for_transfer is NULL");

        }
    }
    if(sdmbn_locals->send_ack_to_controller==0 || controller_acks_count>1){
        return 0;
    }
    if(state_sent_total == ack_count){
        controller_acks_count++;
        printf("\nPROC: All ack is received, batches count=%d , acks count=%d",state_sent_total,ack_count);
        // send_COMMAND_TRANSFER_PREPARED_FLOWS_ack(id, ack_count);
         // Parse key
        // json_object *key_field = json_object_object_get(msg, FIELD_KEY);
        // if (NULL == key_field)
        // {
        //     ERROR_PRINT("Get perflow has no key");
        //     send_error(id, -1, ERROR_MALFORMED);
        //     return -1;
        // }
        // PerflowKey key;
        // json_parse_perflow_key(key_field, &key);

        // Parse hashkey
        json_object *hashkey_field = json_object_object_get(msg, FIELD_HASHKEY);
        if (NULL == hashkey_field)
            {
                ERROR_PRINT("Put perflow has no hashkey");
                send_error(id, -1, ERROR_MALFORMED);
                return -1;
            }
            int hashkey = json_object_get_int(hashkey_field);
        send_put_perflow_controller_ack(id,hashkey,NULL);

        // write_results_csv(&timestamps_recieve_put_perflow_ack,"src_ack_timestamps");
    }

}

//PROC: this function will store the current time stamp to a file
void add_result_csv(){


    if (first_receive == 0)
    {
        gettimeofday(&first_state_receive_at, NULL);
        first_receive=1;
        printf("first_receive_time=%ld.%ld/1000us", first_state_receive_at.tv_sec, first_state_receive_at.tv_usec);
    }
    struct timeval  current_time;
 // Update statistics
    gettimeofday(&current_time, NULL);
    long sec = current_time.tv_sec - first_state_receive_at.tv_sec;
    long usec = current_time.tv_usec - first_state_receive_at.tv_usec;
    long total = (sec * 1000 * 1000) + usec;
    total=round(total/1000); //milisecond
    long timestamp=(current_time.tv_sec * 1000 * 1000) + current_time.tv_usec;
        // Convert timestamp to string
    char current_time_str[20]; // Assuming 20 characters are enough to hold the timestamp
    sprintf(current_time_str, "%ld,%ld\n",(long)timestamp, (long)total);

        // Concatenate the timestamp to the timestamps variable
    strcat(timestamps, current_time_str);
    DEBUG_PRINT("ACK Timestamps saved\n");


}

void add_timestamp_to_csv_content(char *content){
    struct timeval  current_time;
    gettimeofday(&current_time, NULL);
    long timestamp=(current_time.tv_sec * 1000 * 1000) + current_time.tv_usec;
    char current_time_str[20]; // Assuming 20 characters are enough to hold the timestamp
    sprintf(current_time_str, "%ld\n", (long)timestamp);
    strcat(content, current_time_str);
}
void write_results_csv(char *content,char *file_prefix){
    char* output_folder = getenv("PROC_OUTPUT_DIR");
    char* experiance_id = getenv("PROC_EXP_ID");
    int current_time = (int)time(NULL);
    struct stat st;
    char folderename[100];
    sprintf(folderename, "%s/exp_%s_%s", output_folder,experiance_id,file_prefix);
    if (stat(folderename, &st) == -1) {
        mkdir(folderename, 0777);
    }
    char filename[100];
    sprintf(filename, "%s/res_%d.csv", folderename,current_time);
    FILE *csv_file = fopen(filename, "w");
    if (csv_file == NULL) {
        DEBUG_PRINT("Error opening file");
        return ;
    }
    fprintf(csv_file, "%s", content);
    fclose(csv_file);

    DEBUG_PRINT("\nsaved to: %s\n",filename);

}

static int handle_get_multiflow(json_object *msg, int id)
{
    // Check if command is supported
    if (NULL == sdmbn_locals->get_multiflow)
    {
        send_error(id, -1, ERROR_UNSUPPORTED);
        return -1;
    }

    // Parse key
    PerflowKey key;
    PerflowKey *keyPtr = NULL;
    json_object *key_field = json_object_object_get(msg, FIELD_KEY);
    if (NULL == key_field)
    {
        keyPtr = NULL;
    }
    else
    {
        json_parse_perflow_key(key_field, &key);
        keyPtr = &key;
    }

#ifdef SDMBN_STATS
    // Update statistics
    struct timeval start_get, end_get;
    gettimeofday(&start_get, NULL);
#endif

    int count = sdmbn_locals->get_multiflow(keyPtr, id);
    if (count < 0)
    {
        ERROR_PRINT("Local get multiflow function failed");
        send_error(id, -1, ERROR_INTERNAL);
        return -1;
    }

    // Send ACK
    send_get_multiflow_ack(id, count);

#ifdef SDMBN_STATS
    // Update statistics
    gettimeofday(&end_get, NULL);
    long sec = end_get.tv_sec - start_get.tv_sec;
    long usec = end_get.tv_usec - start_get.tv_usec;
    long total = (sec * 1000 * 1000) + usec;
    sdmbn_stats.gets_mul_time += total;
    sdmbn_stats.gets_mul_count++;
    STATS_PRINT("STATS: gets_mul_count=%d, gets_mul_time=%ldus",
                sdmbn_stats.gets_mul_count, sdmbn_stats.gets_mul_time);
    STATS_PRINT("STATS: num_multiflow_states_moved = %d", count);
    STATS_PRINT("GETMUL,%ld.%ld,%ld.%ld", start_get.tv_sec, start_get.tv_usec,
                end_get.tv_sec, end_get.tv_usec);
#endif

    return 1;
}

int sdmbn_send_multiflow(int id, PerflowKey *key, char *state, int hashkey,
                         int seq)
{
    if (NULL == key || NULL == state || seq < 0)
    {
        return -1;
    }

    // Send multiflow support state
    json_object *msg = json_compose_multiflow_state(id, key, state, hashkey,
                                                    seq);
    int result = json_send(msg, sdmbn_conn_state);

    // Free JSON object
    json_object_put(msg);

    return result;
}

static int handle_put_multiflow(json_object *msg, int id)
{
    // Check if command is supported
    if (NULL == sdmbn_locals->put_multiflow)
    {
        send_error(id, -1, ERROR_UNSUPPORTED);
        return -1;
    }

#ifdef SDMBN_STATS
    // Update statistics
    struct timeval start_put, end_put;
    gettimeofday(&start_put, NULL);
#endif

    // Parse hashkey
    json_object *hashkey_field = json_object_object_get(msg, FIELD_HASHKEY);
    if (NULL == hashkey_field)
    {
        ERROR_PRINT("Put multiflow has no hashkey");
        send_error(id, -1, ERROR_MALFORMED);
        return -1;
    }
    int hashkey = json_object_get_int(hashkey_field);

    // Parse key
    json_object *key_field = json_object_object_get(msg, FIELD_KEY);
    if (NULL == key_field)
    {
        ERROR_PRINT("Put multiflow has no key");
        send_error(id, hashkey, ERROR_MALFORMED);
        return -1;
    }
    PerflowKey key;
    json_parse_perflow_key(key_field, &key);

    // Parse state
    json_object *state_field = json_object_object_get(msg, FIELD_STATE);
    if (NULL == state_field)
    {
        ERROR_PRINT("Put multiflow has no state");
        send_error(id, hashkey, ERROR_MALFORMED);
        return -1;
    }
    char *state = (char *)json_object_get_string(state_field);

    // Call MB-specific function
    int result = sdmbn_locals->put_multiflow(hashkey, &key, state);
    if (result < 0)
    {
        ERROR_PRINT("Local put multiflow function failed");
        send_error(id, hashkey, ERROR_INTERNAL);
        return -1;
    }

    // Send ACK
    send_put_multiflow_ack(id, hashkey);

#ifdef SDMBN_STATS
    // Update statistics
    gettimeofday(&end_put, NULL);
    long sec = end_put.tv_sec - start_put.tv_sec;
    long usec = end_put.tv_usec - start_put.tv_usec;
    long total = (sec * 1000 * 1000) + usec;
    sdmbn_stats.puts_mul_time += total;
    sdmbn_stats.puts_mul_count++;
    STATS_PRINT("STATS: puts_mul_count=%d, puts_mul_time=%ldus",
                sdmbn_stats.puts_mul_count, sdmbn_stats.puts_mul_time);
    STATS_PRINT("PUTMUL,%ld.%ld,%ld.%ld", start_put.tv_sec, start_put.tv_usec,
                end_put.tv_sec, end_put.tv_usec);
#endif

    return result;
}

static int handle_get_allflows(json_object *msg, int id)
{
    // Check if command is supported
    if (NULL == sdmbn_locals->get_allflows)
    {
        send_error(id, -1, ERROR_UNSUPPORTED);
        return -1;
    }

    // Call MB-specific function
    int count = sdmbn_locals->get_allflows(id);
    if (count < 0)
    {
        ERROR_PRINT("Local get allflows function failed");
        send_error(id, -1, ERROR_INTERNAL);
        return -1;
    }

    // Send ACK
    send_get_allflows_ack(id, count);

    return 1;
}

int sdmbn_send_allflows(int id, char *state, int seq)
{
    if (NULL == state || seq < 0)
    {
        return -1;
    }

    // Send allflows support state
    json_object *msg = json_compose_allflows_state(id, state, seq);
    int result = json_send(msg, sdmbn_conn_state);

    // Free JSON object
    json_object_put(msg);

    return result;
}

static int handle_put_allflows(json_object *msg, int id)
{
    // Check if command is supported
    if (NULL == sdmbn_locals->put_allflows)
    {
        send_error(id, -1, ERROR_UNSUPPORTED);
        return -1;
    }

    // Parse hashkey
    json_object *hashkey_field = json_object_object_get(msg, FIELD_HASHKEY);
    if (NULL == hashkey_field)
    {
        ERROR_PRINT("Put allflows has no hashkey");
        send_error(id, -1, ERROR_MALFORMED);
        return -1;
    }
    int hashkey = json_object_get_int(hashkey_field);

    // Parse allflows state
    json_object *state_field = json_object_object_get(msg, FIELD_STATE);
    if (NULL == state_field)
    {
        ERROR_PRINT("Put allflows has no state");
        send_error(id, hashkey, ERROR_MALFORMED);
        return -1;
    }
    char *state = (char *)json_object_get_string(state_field);

    // Call MB-specific function
    int result = sdmbn_locals->put_allflows(hashkey, state);
    if (result < 0)
    {
        ERROR_PRINT("Local put allfows function failed");
        send_error(id, hashkey, ERROR_INTERNAL);
        return -1;
    }

    // Send ACK
    send_put_allflows_ack(id, hashkey);

    return result;
}

static int handle_get_config(json_object *msg, int id)
{
    // Check if command is supported
    if (NULL == sdmbn_locals->get_config)
    {
        send_error(id, -1, ERROR_UNSUPPORTED);
        return -1;
    }

    // Call MB-specific function
    int count = sdmbn_locals->get_config(id);
    if (count < 0)
    {
        ERROR_PRINT("Local get config function failed");
        send_error(id, -1, ERROR_INTERNAL);
        return -1;
    }

    // Send ACK
    send_get_config_ack(id, count);

    return 1;
}

int sdmbn_send_config(int id, char *state, int seq)
{
    if (NULL == state || seq < 0)
    {
        return -1;
    }

    // Send config state
    json_object *msg = json_compose_config_state(id, state, seq);
    int result = json_send(msg, sdmbn_conn_state);

    // Free JSON object
    json_object_put(msg);

    return result;
}

static int handle_put_config(json_object *msg, int id)
{
    // Check if command is supported
    if (NULL == sdmbn_locals->put_config)
    {
        send_error(id, -1, ERROR_UNSUPPORTED);
        return -1;
    }

    // Parse hashkey
    json_object *hashkey_field = json_object_object_get(msg, FIELD_HASHKEY);
    if (NULL == hashkey_field)
    {
        ERROR_PRINT("Put config has no hashkey");
        send_error(id, -1, ERROR_MALFORMED);
        return -1;
    }
    int hashkey = json_object_get_int(hashkey_field);

    // Parse config state
    json_object *state_field = json_object_object_get(msg, FIELD_STATE);
    if (NULL == state_field)
    {
        ERROR_PRINT("Put config has no state");
        send_error(id, hashkey, ERROR_MALFORMED);
        return -1;
    }
    char *state = (char *)json_object_get_string(state_field);

    // Call MB-specific function
    int result = sdmbn_locals->put_config(hashkey, state);
    if (result < 0)
    {
        ERROR_PRINT("Local put config function failed");
        send_error(id, hashkey, ERROR_INTERNAL);
        return -1;
    }

    // Send ACK
    send_put_config_ack(id, hashkey);

    return result;
}

static int handle_delete_perflow(json_object *msg, int id)
{
    // Check if command is supported
    if (NULL == sdmbn_locals->delete_perflow)
    {
        send_error(id, -1, ERROR_UNSUPPORTED);
        return -1;
    }

    // Parse key
    PerflowKey key;
    PerflowKey *keyPtr = NULL;
    json_object *key_field = json_object_object_get(msg, FIELD_KEY);
    if (NULL == key_field)
    {
        keyPtr = NULL;
    }
    else
    {
        json_parse_perflow_key(key_field, &key);
        keyPtr = &key;
    }

#ifdef SDMBN_STATS
    // Update statistics
    struct timeval start_del, end_del;
    gettimeofday(&start_del, NULL);
#endif

    // Call MB-specific function
    int count = sdmbn_locals->delete_perflow(keyPtr, id);
    if (count < 0)
    {
        ERROR_PRINT("Local delete per flow function failed");
        send_error(id, -1, ERROR_INTERNAL);
        return -1;
    }

    // Decrement number of active flows
    sdmbn_stats.flows_active--;

    // Send ACK
    send_delete_perflow_ack(id, count);

#ifdef SDMBN_STATS
    // Update statistics
    gettimeofday(&end_del, NULL);
    long sec = end_del.tv_sec - start_del.tv_sec;
    long usec = end_del.tv_usec - start_del.tv_usec;
    long total = (sec * 1000 * 1000) + usec;
    STATS_PRINT("STATS: delete_perflow_count=%d, get_time_sum=%ldus", count, total);
    STATS_PRINT("DELPER,%ld.%ld,%ld.%ld", start_del.tv_sec, start_del.tv_usec,
                end_del.tv_sec, end_del.tv_usec);
#endif

    return 1;
}

static int handle_delete_multiflow(json_object *msg, int id)
{
    // Check if command is supported
    if (NULL == sdmbn_locals->delete_multiflow)
    {
        send_error(id, -1, ERROR_UNSUPPORTED);
        return -1;
    }

    // Parse key
    PerflowKey key;
    PerflowKey *keyPtr = NULL;
    json_object *key_field = json_object_object_get(msg, FIELD_KEY);
    if (NULL == key_field)
    {
        keyPtr = NULL;
    }
    else
    {
        json_parse_perflow_key(key_field, &key);
        keyPtr = &key;
    }

    // Parse key
    json_object *deltype_field = json_object_object_get(msg, FIELD_DELTYPE);
    if (NULL == deltype_field)
    {
        ERROR_PRINT("Delete all has no delete_type");
        send_error(id, -1, ERROR_MALFORMED);
        return -1;
    }
    int deltype = json_object_get_int(deltype_field);

#ifdef SDMBN_STATS
    // Update statistics
    struct timeval start_del, end_del;
    gettimeofday(&start_del, NULL);
#endif

    int count = sdmbn_locals->delete_multiflow(keyPtr, id, deltype);
    if (count < 0)
    {
        ERROR_PRINT("Local delete multi flows function failed");
        send_error(id, -1, ERROR_INTERNAL);
        return -1;
    }

    // Send ACK
    send_delete_multiflow_ack(id, count);

#ifdef SDMBN_STATS
    // Update statistics
    gettimeofday(&end_del, NULL);
    long sec = end_del.tv_sec - start_del.tv_sec;
    long usec = end_del.tv_usec - start_del.tv_usec;
    long total = (sec * 1000 * 1000) + usec;
    STATS_PRINT("STATS: delete_multiflow_count=%d, get_time_sum=%ldus", count, total);
    STATS_PRINT("DELMUL,%ld.%ld,%ld.%ld", start_del.tv_sec, start_del.tv_usec,
                end_del.tv_sec, end_del.tv_usec);
#endif

    return 1;
}

/***
 * This function will run at the dst NF,
 * it handle all messages comming on the p2p socket ( from the src NF e.g. incoming states put_perflow)
*/
// This thread is only open at the destination
static void *p2p_state_handler(void *arg)
{
    // INFO_PRINT("FAST: State handling thread started");

    json_tokener_new();

    while (1)
    {
        // printf("------------------FAST: state_handler--------------------------------");
        char *buffer = NULL;
        // if(sdmbn_conn_second_state<0){
        //	printf("read sdmbn_conn_state");
        //	buffer =  conn_read(sdmbn_conn_state);

        //}
        // else{
        //	printf("read sdmbn_conn_listen_state");
        buffer = conn_read(sdmbn_conn_second_state);
        //}

        if (NULL == buffer)
        {
            ERROR_PRINT("p2p_state_handler: Failed to read from state socket");
            break;
        }
        else
        {
            // printf("recive something already");
        }

        // DEBUG_PRINT("recived msg: %s", buffer);
// printf("buffer\n %s\n\n",buffer);
        // Attempt to parse the JSON string
        struct json_object *msg;
        msg = json_tokener_parse(buffer);
        free(buffer);
        if (NULL == msg)
        {
            ERROR_PRINT("Failed to parse JSON from controller: %s", buffer);
            continue;
        }
        // DEBUG_PRINT("Parsed msg");


    // printf("\n ------ p2p_state_handler handle_put_perflow batch ----------\n");
    int n = json_object_array_length(msg);
    // printf("\n ------ p2p_state_handler number of elements = %d\n",n);

    const char *str;
   for (int i=0;i<n; i++)
   {
      str= json_object_get_string(json_object_array_get_idx(msg, i));
    //   printf("\n\nThe value at %i position is: %s\n", i, str);
   }





    struct timeval t0,t5;

        gettimeofday(&t0, NULL);
        long t0_us=   (t0.tv_sec * 1000 * 1000) + t0.tv_usec;

        handle_put_perflow_batch(msg);

        gettimeofday(&t5, NULL);
        long t5_us=   (t5.tv_sec * 1000 * 1000) + t5.tv_usec;

//        printf("\n STATE BATCH: states count: %d PUT start: %ld , end: %ld , duration=%ld \n",total_state_put,t0_us,t5_us,t5_us-t0_us);

//     printf("\n ------ handle_put_perflow ----------\n");
//     int n = json_object_array_length(msg);
//     printf("\n ------ number of elements = %d\n",n);

//     const char *str;
//    for (int i=0;i<n; i++)
//    {
//       str= json_object_get_string(json_object_array_get_idx(msg, i));
//       printf("\n\nThe value at %i position is: %s\n", i, str);
//    }
//     // return 1;











        // // Get message id
        // json_object *id_field = json_object_object_get(msg, FIELD_ID);
        // if (NULL == id_field)
        // {
        //     ERROR_PRINT("JSON from controller has no id: %s", buffer);
        //     send_error(-1, -1, ERROR_MALFORMED);
        //     // Free JSON object
        //     json_object_put(msg);
        //     continue;
        // }
        // int id = json_object_get_int(id_field);

        // // Get message type
        // json_object *type_field = json_object_object_get(msg, FIELD_TYPE);
        // if (NULL == type_field)
        // {
        //     ERROR_PRINT("JSON from controller has no type: %s", buffer);
        //     send_error(id, -1, ERROR_MALFORMED);
        //     // Free JSON object
        //     json_object_put(msg);
        //     continue;
        // }
        // char *type = (char *)json_object_get_string(type_field);

        // //        INFO_PRINT("\nMessage: id=%d, type=%s\n", id, type);

        // // Take appropriate action
        // // TODO: Check whether we support the action
        // if (0 == strcmp(type, COMMAND_GET_PERFLOW))
        // {
        //     handle_get_perflow(msg, id);
        // }
        // else if (0 == strcmp(type, COMMAND_PUT_PERFLOW))
        // {
        //     printf("\nReceive state from peer.\n");
        //     handle_put_perflow(msg, id);
        // }
        // else if (0 == strcmp(type, COMMAND_GET_MULTIFLOW))
        // {
        //     handle_get_multiflow(msg, id);
        // }
        // else if (0 == strcmp(type, COMMAND_PUT_MULTIFLOW))
        // {
        //     handle_put_multiflow(msg, id);
        // }
        // else if (0 == strcmp(type, COMMAND_GET_ALLFLOWS))
        // {
        //     handle_get_allflows(msg, id);
        // }
        // else if (0 == strcmp(type, COMMAND_PUT_ALLFLOWS))
        // {
        //     handle_put_allflows(msg, id);
        // }
        // else if (0 == strcmp(type, COMMAND_GET_CONFIG))
        // {
        //     handle_get_config(msg, id);
        // }
        // else if (0 == strcmp(type, COMMAND_PUT_CONFIG))
        // {
        //     handle_put_config(msg, id);
        // }
        // else if (0 == strcmp(type, COMMAND_DELETE_PERFLOW))
        // {
        //     handle_delete_perflow(msg, id);
        // }
        // else if (0 == strcmp(type, COMMAND_DELETE_MULTIFLOW))
        // {
        //     handle_delete_multiflow(msg, id);
        // }
        // else if (0 == strcmp(type, COMMAND_ENABLE_EVENTS))
        // {
        //     handle_enable_events(msg, id);
        // }
        // else if (0 == strcmp(type, COMMAND_DISABLE_EVENTS))
        // {
        //     handle_disable_events(msg, id);
        // }
        // else if (0 == strcmp(type, COMMAND_PUT_DESTINATION_INFO))
        // {
        //     get_destination_info(msg, id);
        // }
        // else
        // {
        //     ERROR_PRINT("Unknown type: %s", type);
        //     send_error(id, -1, ERROR_MALFORMED);
        // }

        // Free JSON objecta
        json_object_put(msg);
    }

    // INFO_PRINT("State handling thread finished");
    pthread_exit(NULL);
}

/***
 * This function will run at the src NF,
 * it handle all messages comming on the p2p socket ( from the dst NF e.g. put_perflow_ack)
*/
static void *p2p_srcNF_state_channel_handler(void *arg)
{
    // INFO_PRINT("FAST: State handling thread started");

    json_tokener_new();

    while (1)
    {
        char *buffer = NULL;
        buffer = conn_read(sdmbn_conn_listen_state);
        if (NULL == buffer)
        {
            ERROR_PRINT("\n p2p_srcNF_state_channel_handler: Failed to read from state socket\n");
            perror("error in socket");
            break;
        }
        else
        {
            // printf("recive something already");
        }

        // DEBUG_PRINT("MAHDI: sdmbn_conn_listen_state recived msg: %s", buffer);

        /*** FOR now we will ignore parsing the message, we assume all messages coming are put_perflow_ack message*/

        // handle_put_perflow_ack();



        // Attempt to parse the JSON string
        struct json_object *msg;
        msg = json_tokener_parse(buffer);
        free(buffer);
        if (NULL == msg)
        {
            ERROR_PRINT("Failed to parse JSON from controller: %s", buffer);
            continue;
        }
        // DEBUG_PRINT("Parsed msg");

        // Get message id
        json_object *id_field = json_object_object_get(msg, FIELD_ID);
        if (NULL == id_field)
        {
            ERROR_PRINT("JSON from controller has no id: %s", buffer);
            send_error(-1, -1, ERROR_MALFORMED);
            // Free JSON object
            json_object_put(msg);
            continue;
        }
        int id = json_object_get_int(id_field);

        // Get message type
        json_object *type_field = json_object_object_get(msg, FIELD_TYPE);
        if (NULL == type_field)
        {
            ERROR_PRINT("JSON from controller has no type: %s", buffer);
            send_error(id, -1, ERROR_MALFORMED);
            // Free JSON object
            json_object_put(msg);
            continue;
        }
        char *type = (char *)json_object_get_string(type_field);

        if (0 == strcmp(type, RESPONSE_PUT_PERFLOW_ACK))
        {
//            printf("\nReceive RESPONSE_PUT_PERFLOW_ACK.\n");
            handle_put_perflow_ack(msg, id);
        }

        else
        {
            ERROR_PRINT("Unknown type: %s", type);
            send_error(id, -1, ERROR_MALFORMED);
        }

        // Free JSON objecta
        json_object_put(msg);
    }

    // INFO_PRINT("State handling thread finished");
    pthread_exit(NULL);
}





void *client_handle_state(void *arg)
{

    // Create connection to the first application ------> FAST: change it for multimig
    if (!hostCount)
    {
        ERROR_PRINT("FAST: Destination not found");
    }
    //    int threadCount = 0;
    //    while (threadCount < hostCount)
    //    {
    //        // Create SDMBN state handling thread
    //        pthread_create(&state_thread_2, NULL, state_handler_2, NULL);
    //        threadCount++;
    //    }

    sdmbn_conn_second_state = conn_active_open(destHostList[0].hostIP,
                                               destHostList[0].hostPort);
    if (sdmbn_conn_second_state < 0)
    {
        ERROR_PRINT("Failed to open second state communication channel");
        // return sdmbn_conn_second_state;
    }
    printf("FAST: prepare for state comm.");
    pthread_create(&state_thread_2, NULL, p2p_state_handler, NULL);

    return 0;
}

/***
 * This function will handle all messages comming from the controller
*/
static void *central_state_handler(void *arg)
{
    INFO_PRINT("State handling thread started");

    json_tokener_new();

    while (1)
    {
        printf("------------------state_handler--------------------------------");
        char *buffer = NULL;
        // if(sdmbn_conn_second_state<0){
        //	printf("read sdmbn_conn_state");
        buffer = conn_read(sdmbn_conn_state);
        //	INFO_PRINT("Buffer status:%s", buffer);
        //}
        // else{
        //	printf("read sdmbn_conn_listen_state");
        //	buffer =  conn_read(sdmbn_conn_second_state);
        //}

        if (NULL == buffer)
        {
            ERROR_PRINT("central_state_handler: Failed to read from state socket");
            printf("What's problem????");
            break;
        }
        else
        {
            printf("\nreceive something already\n");
        }

        // Attempt to parse the JSON string
        struct json_object *msg;
        msg = json_tokener_parse(buffer);
        free(buffer);
        if (NULL == msg)
        {
            ERROR_PRINT("Failed to parse JSON from controller: %s", buffer);
            continue;
        }
        DEBUG_PRINT("Parsed msg");

        // Get message id
        json_object *id_field = json_object_object_get(msg, FIELD_ID);
        if (NULL == id_field)
        {
            ERROR_PRINT("JSON from controller has no id: %s", buffer);
            send_error(-1, -1, ERROR_MALFORMED);
            // Free JSON object
            json_object_put(msg);
            continue;
        }
        int id = json_object_get_int(id_field);

        // Get message type
        json_object *type_field = json_object_object_get(msg, FIELD_TYPE);
        if (NULL == type_field)
        {
            ERROR_PRINT("JSON from controller has no type: %s", buffer);
            send_error(id, -1, ERROR_MALFORMED);
            // Free JSON object
            json_object_put(msg);
            continue;
        }
        char *type = (char *)json_object_get_string(type_field);

        // printf("\nMessage: id=%d, type=%s\n", id, type);

        // Take appropriate action
        // TODO: Check whether we support the action
        if (0 == strcmp(type, COMMAND_GET_PERFLOW))
        {
            handle_get_perflow(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_PUT_PERFLOW))
        {
            printf("\nReceive state from controller.\n");
            handle_put_perflow(msg, id);
        }else if (0 == strcmp(type, RESPONSE_PUT_PERFLOW_ACK))
        {
            // printf("\nReceive state from peer.\n");
            handle_put_perflow_ack(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_GET_MULTIFLOW))
        {
            handle_get_multiflow(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_PUT_MULTIFLOW))
        {
            handle_put_multiflow(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_GET_ALLFLOWS))
        {
            handle_get_allflows(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_PUT_ALLFLOWS))
        {
            handle_put_allflows(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_GET_CONFIG))
        {
            handle_get_config(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_PUT_CONFIG))
        {
            handle_put_config(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_DELETE_PERFLOW))
        {
            handle_delete_perflow(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_DELETE_MULTIFLOW))
        {
            handle_delete_multiflow(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_ENABLE_EVENTS))
        {
            handle_enable_events(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_DISABLE_EVENTS))
        {
            handle_disable_events(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_PUT_DESTINATION_INFO))
        {
            get_destination_info(msg, id);
            INFO_PRINT("FAST: Current number of connection: %d", hostCount);
            INFO_PRINT("FAST: Src info: %s %d", destHostList[hostCount - 1].hostIP, destHostList[hostCount - 1].hostPort);
            // start the stateTransfer thread
            pthread_create(&client_thread, NULL, client_handle_state, NULL);
        }
        else
        {
            ERROR_PRINT("Unknown type: %s", type);
            send_error(id, -1, ERROR_MALFORMED);
        }

        // Free JSON object
        json_object_put(msg);
    }

    INFO_PRINT("State handling thread finished");
    pthread_exit(NULL);
}

int get_local_ip(char *ip_list)
{
    struct ifaddrs *ifAddrStruct;
    void *tmpAddrPtr;
    char ip[INET_ADDRSTRLEN];
    int n = 0;
    getifaddrs(&ifAddrStruct);
    while (ifAddrStruct != NULL)
    {
        if (ifAddrStruct->ifa_addr->sa_family == AF_INET)
        {
            tmpAddrPtr = &((struct sockaddr_in *)ifAddrStruct->ifa_addr)->sin_addr;
            inet_ntop(AF_INET, tmpAddrPtr, ip, INET_ADDRSTRLEN);
            if (strcmp(ip, "127.0.0.1") != 0)
            {
                 printf("[get_local_ip] %s IP Address:%s\n", ifAddrStruct->ifa_name, ip);
                if (n == 0)
                {
                    memcpy(ip_list, ip, INET_ADDRSTRLEN);
                }
                else
                {
                    memcpy(ip_list + INET_ADDRSTRLEN, ip, INET_ADDRSTRLEN);
                }
                n++;
            }
        }
        ifAddrStruct = ifAddrStruct->ifa_next;
    }
    // free ifaddrs
    freeifaddrs(ifAddrStruct);
    return n;
}

int test_ip_exist()
{
    struct ifaddrs *ifAddrStruct;
    void *tmpAddrPtr;
    char ip[INET_ADDRSTRLEN];
    getifaddrs(&ifAddrStruct);
    while (ifAddrStruct != NULL)
    {
        if (ifAddrStruct->ifa_addr->sa_family == AF_INET)
        {
            tmpAddrPtr = &((struct sockaddr_in *)ifAddrStruct->ifa_addr)->sin_addr;
            inet_ntop(AF_INET, tmpAddrPtr, ip, INET_ADDRSTRLEN);
            if (strcmp(ip, DEST_SRV_IP) == 0)
            {
                //                          printf("%s IP Address:%s\n", ifAddrStruct->ifa_name, ip);
                exist = 1;
                break;
            }
        }
        ifAddrStruct = ifAddrStruct->ifa_next;
    }
    // free ifaddrs
    //  freeifaddrs(ifAddrStruct);
    return exist;
}

// int test_ip_exist()
//{
//         char ip[3][INET_ADDRSTRLEN];
//         memset(ip, 0, sizeof(ip));
//         int n;
//         for (n=get_local_ip(*ip); n>0; n--) {
//                 if(strcmp(ip[n-1],DEST_SRV_IP)==0){
//		printf("IP:%s\n", ip[n-1]);
//		exist = 1;
//		}
//         }
//         return exist;
// }

// int isStateIPExisted(char* stateIP)
//{
//     int isExisted = -1;
//     char ip[3][INET_ADDRSTRLEN];
//     char* ip_pre = sdmbn_config.state_ip_pre;
//     memset(ip, 0, sizeof(ip));
//     int n;
//     for (n=get_local_ip(*ip); n>0; n--) {
//             if(strstr(ip[n-1],ip_pre)!= NULL){
//                 printf("IP:%s\n", ip[n-1]);
//                 isExisted = 1;
//                 strcpy(stateIP, ip[n-1]);
//                 break;
//             }
//     }
//     return isExisted;
// }

int isStateIPExisted(char *stateIP)
{
    int isExisted = -1;
    char *ip_pre = sdmbn_config.state_ip_pre;
    struct ifaddrs *ifAddrStruct;
    void *tmpAddrPtr;
    char ip[INET_ADDRSTRLEN];
    getifaddrs(&ifAddrStruct);
    while (ifAddrStruct != NULL)
    {
        if (ifAddrStruct->ifa_addr->sa_family == AF_INET)
        {
            tmpAddrPtr = &((struct sockaddr_in *)ifAddrStruct->ifa_addr)->sin_addr;
            inet_ntop(AF_INET, tmpAddrPtr, ip, INET_ADDRSTRLEN);
            if (strstr(ip, ip_pre) != NULL)
            {
                printf("[isStateIPExisted] %s IP Address:%s\n", ifAddrStruct->ifa_name, ip);
                strcpy(stateIP, ip);
                isExisted = 1;
                break;
            }
        }
        ifAddrStruct = ifAddrStruct->ifa_next;
    }
    // free ifaddrs
    //  freeifaddrs(ifAddrStruct);
    return isExisted;
}

void *client_server(void *arg)
{
    printf("\nsdmbn_conn_listen_state: Connn state before %d", sdmbn_conn_listen_state);
    sdmbn_conn_listen_state = conn_passive_open(DEST_SRV_PORT);
    printf("\nsdmbn_conn_listen_state: Connn state after %d", sdmbn_conn_listen_state);
    if (sdmbn_conn_listen_state < 0)
    {
        printf("listen a port failed");
    }
    printf("PROC:the src NF now is listening on the p2p channel to recive back the acks from dest NF ");
    pthread_create(&state_thread_2, NULL, p2p_srcNF_state_channel_handler, NULL);

    return 0;
}

// void* client_handle_state(void* arg){
//
//     //Create connection to the first application ------> FAST: change it for multimig
//     sdmbn_conn_second_state = conn_active_open(DEST_SRV_IP,
//             DEST_SRV_PORT);
//     if (sdmbn_conn_second_state < 0)
//     {
//         ERROR_PRINT("Failed to open second state communication channel");
//         //return sdmbn_conn_second_state;
//     }
//
//     // Create SDMBN state handling thread
//     pthread_create(&state_thread_2, NULL, state_handler_2, NULL);
//     return 0;
// }

int state_init()
{

    // Open state communication channel
    sdmbn_conn_state = conn_active_open(sdmbn_config.ctrl_ip,
                                        sdmbn_config.ctrl_port_state);
    if (sdmbn_conn_state < 0)
    {
        ERROR_PRINT("Failed to open state communication channel");
        return sdmbn_conn_state;
    }
    char stateIP[INET_ADDRSTRLEN] = "";
    // check the state ip existed
    if (isStateIPExisted(stateIP) < 0)
    {
        ERROR_PRINT("FAST: The state IP not existed");
    }
    else
    {
        INFO_PRINT("FAST: checked! The IP is %s", stateIP);
    }

    // Create SYN
    //    json_object *syn = json_compose_syn(stateIP, STATEPORT);

    // Send SYN
    //    json_send(syn, sdmbn_conn_state);

    // Free JSON object
    //    json_object_put(syn);

    set_local_host_info(stateIP, STATEPORT);

    // create SDMBN server to receive the coming state
    pthread_create(&listen_thread, NULL, client_server, NULL);

    // Create SDMBN state handling thread
    pthread_create(&state_thread_1, NULL, central_state_handler, NULL);

    // Create another state channel connecting to the destination host
    //    if(test_ip_exist()<0){
    //    	pthread_create(&client_thread,NULL,client_handle_state,NULL);
    //    }
    return 1;
}

int state_cleanup()
{
    // Close state communication channel
    if (conn_close(sdmbn_conn_state) >= 0)
    {
        sdmbn_conn_state = -1;
    }
    else
    {
        ERROR_PRINT("Failed to close state communication channel");
    }

    // Destroy state thread
    // pthread_kill(state_thread, SIGKILL);

    return 1;
}
