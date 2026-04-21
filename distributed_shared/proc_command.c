#include "SDMBN.h"
#include "proc_command.h"
#include "SDMBNCore.h"
#include "SDMBNJson.h"
#include "SDMBNDebug.h"
#include "SDMBNConn.h"
#include "event.h"
#include <stdlib.h>
#include <string.h>
#include <net/ethernet.h>
#include <netinet/ip.h>
#include <netinet/tcp.h>
#include <netinet/udp.h>
#include <pthread.h>
#include <fcntl.h>
#include <unistd.h>
#include <pcap/pcap.h>
#include <errno.h>

// Thread for handling command messages
static pthread_t proc_command_thread;

// Connection for processing manager command messages
int sdmbn_conn_proc_command = -1;

static pthread_mutex_t lock_processing_pkt;
// static pthread_mutex_t lock_event_filters;

int buffer_enabled_for_new_flows = 0;
char *buffer_enabled_for_new_flows_action; // eg. "drop-permanently","buffer"
int is_state_transfer_started = 0;
int state_sent_total = 0;
int enabled_linear_prediction = 0;
int enabled_deadbands=0;
int PROC_enabled_response_caching = 0;
int PROC_enabled_deadbands = 0;
double PROC_DB_threshold = 0;
int PROC_send_feedback = 0;
int PROC_linear_prediction_feedback_ratio = 0;
int PROC_enabled_linear_prediction = 0;
int PROC_IS_DB_adaptive = 0;
int PROC_enable_state_compression = 0;
int PROC_enabled_sparse_representation = 0;

int handle_COMMAND_ENABLE_NEW_FLOWS_BUFFER(json_object *msg, int id);
void send_COMMAND_ENABLE_NEW_FLOWS_BUFFER_ack(int id);
int handle_COMMAND_START_BUFFER_PROCESSING(json_object *msg, int id);
void send_COMMAND_START_BUFFER_PROCESSING_ack(int id);
int handle_COMMAND_DISABLE_NEW_FLOWS_BUFFER(json_object *msg, int id);
void send_COMMAND_DISABLE_NEW_FLOWS_BUFFER_ack(int id);
int handle_COMMAND_DROP_IN_PKTS(json_object *msg, int id);
int handle_COMMAND_GET_FLOWS_INFO(json_object *msg, int id);
int handle_COMMAND_PREPARE_FLOWS_FOR_TRANSFER(json_object *msg, int id);
int handle_COMMAND_PREPARE_AND_TRANSFER_FLOWS(json_object *msg, int id);
int handle_COMMAND_TRANSFER_PREPARED_FLOWS(json_object *msg, int id);
int handle_COMMAND_ENABLE_DEADBANDS(json_object *msg, int id);
int handle_COMMAND_ENABLE_LINEAR_PREDICTION(json_object *msg, int id);
int handle_COMMAND_ENABLE_RESPONSE_CACHING(json_object *msg, int id);
int handle_COMMAND_ENABLE_STATE_COMPRESSION(json_object *msg, int id);

//// extern void events_remove_filter(PerflowKey *key);
////
////This variable enable and set when to send the prediction feedback from the Follower to the Leader
//int PROC_linear_prediction_feedback_ratio;
//double PROC_DB_threshold;



void send_error(int id, int hashkey, char *cause)
{
    json_object *error = json_compose_error(id, hashkey, cause);
    json_send(error, sdmbn_conn_proc_command);
    json_object_put(error);
}

static void *proc_commands_handler(void *arg)
{
    printf("\n ******  PROC: Command handling thread started");

    while (1)
    {
        // Attempt to read a JSON string
        char *buffer = conn_read(sdmbn_conn_proc_command);
        if (NULL == buffer)
        {
            ERROR_PRINT("Failed to read from event socket");
            break;
        }
        printf("\n \n*-*-*-* PROC: Parsed msg: %s", buffer);

        // Attempt to parse the JSON string
        struct json_object *msg;
        msg = json_tokener_parse(buffer);
        if (NULL == msg)
        {
            ERROR_PRINT("Failed to parse JSON from controller: %s", buffer);
            free(buffer);
            continue;
        }

        // Get message id
        json_object *id_field = json_object_object_get(msg, FIELD_ID);
        if (NULL == id_field)
        {
            ERROR_PRINT("JSON from controller has no id: %s", buffer);
            send_error(-1, -1, ERROR_MALFORMED);
            // Free JSON object
            free(buffer);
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
            free(buffer);
            json_object_put(msg);
            continue;
        }
        free(buffer);
        char *type = (char *)json_object_get_string(type_field);
        DEBUG_PRINT("Message: id=%d, type=%s", id, type);

        // Take appropriate action
        if (0 == strcmp(type, COMMAND_ENABLE_NEW_FLOWS_BUFFER))
        {
            handle_COMMAND_ENABLE_NEW_FLOWS_BUFFER(msg, id);
        }
        // else if (0 == strcmp(type, COMMAND_PROCESS_FLOW_BUFFER))
        // {
        //     handle_COMMAND_PROCESS_FLOW_BUFFER(msg, id);
        // }
        else if (0 == strcmp(type, COMMAND_START_BUFFER_PROCESSING))
        {
            handle_COMMAND_START_BUFFER_PROCESSING(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_DISABLE_NEW_FLOWS_BUFFER))
        {
            handle_COMMAND_DISABLE_NEW_FLOWS_BUFFER(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_DROP_IN_PKTS))
        {
            handle_COMMAND_DROP_IN_PKTS(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_GET_FLOWS_INFO))
        {
            handle_COMMAND_GET_FLOWS_INFO(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_PREPARE_FLOWS_FOR_TRANSFER))
        {
            handle_COMMAND_PREPARE_FLOWS_FOR_TRANSFER(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_PREPARE_AND_TRANSFER_FLOWS))
        {
            handle_COMMAND_PREPARE_AND_TRANSFER_FLOWS(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_TRANSFER_PREPARED_FLOWS))
        {
            handle_COMMAND_TRANSFER_PREPARED_FLOWS(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_ENABLE_DEADBANDS))
        {
            handle_COMMAND_ENABLE_DEADBANDS(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_ENABLE_LINEAR_PREDICTION))
        {
            handle_COMMAND_ENABLE_LINEAR_PREDICTION(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_ENABLE_RESPONSE_CACHING))
        {
            handle_COMMAND_ENABLE_RESPONSE_CACHING(msg, id);
        }
        else if (0 == strcmp(type, COMMAND_ENABLE_STATE_COMPRESSION))
        {
            handle_COMMAND_ENABLE_STATE_COMPRESSION(msg, id);
        }
        else
        {
            ERROR_PRINT("Unknown type: %s", type);
            printf("Unknown type: %s", type);
            send_error(id, -1, ERROR_MALFORMED);
        }

        // Free JSON object
        json_object_put(msg);
    }

    INFO_PRINT("Event handling thread finished");
    pthread_exit(NULL);
}

int handle_COMMAND_ENABLE_NEW_FLOWS_BUFFER(json_object *msg, int id)
{
    // Parse action
    json_object *action_field = json_object_object_get(msg, FIELD_ACTION);
    if (NULL == action_field)
    {
        ERROR_PRINT("Enable events has no action");
        send_error(id, -1, ERROR_MALFORMED);
        return -1;
    }
    char *action = (char *)json_object_get_string(action_field);

    printf("\n \n*-*-*-* PROC: handle_COMMAND_ENABLE_NEW_FLOWS_BUFFER, msg ID=%d action=%s", id, action);
    buffer_enabled_for_new_flows = id;
    buffer_enabled_for_new_flows_action = action;

    DEBUG_PRINT("PROC: AFTER, buffer_enabled_for_new_flows=%d, action= %s", buffer_enabled_for_new_flows, action);

    // send_COMMAND_ENABLE_NEW_FLOWS_BUFFER_ack(id);
    return 1;
}

void send_COMMAND_ENABLE_NEW_FLOWS_BUFFER_ack(int id)
{
    printf("\n \n*-*-*-* PROC: send_COMMAND_ENABLE_NEW_FLOWS_BUFFER_ack, msg ID=%d ", id);
    json_object *ack = json_compose_COMMAND_ENABLE_NEW_FLOWS_BUFFER_ack(id);
    json_send(ack, sdmbn_conn_proc_command);
    json_object_put(ack);
    STATS_PRINT("DONE");
}

// int handle_COMMAND_PROCESS_FLOW_BUFFER(json_object *msg, int id)
// {
//     printf("\n \n*-*-*-* PROC: handle_COMMAND_PROCESS_FLOW_BUFFER, msg ID=%d ", id);
// }

// void send_COMMAND_PROCESS_FLOW_BUFFER_ack(int id)
// {
//     printf("\n \n*-*-*-* PROC: send_COMMAND_PROCESS_FLOW_BUFFER_ack, msg ID=%d ", id);
// }

int handle_COMMAND_START_BUFFER_PROCESSING(json_object *msg, int id)
{

    // Parse key
    json_object *key_field = json_object_object_get(msg, FIELD_KEY);
    if (NULL == key_field)
    {
        ERROR_PRINT("Disable events has no key");
        send_error(id, -1, ERROR_MALFORMED);
        return -1;
    }
    PerflowKey key;
    json_parse_perflow_key(key_field, &key);

    events_remove_filter(&key, 1);
    // PROC todo: disable the buffer for this flow, stop creating buffer for this flow

    printf("\n \n*-*-*-* PROC: handle_COMMAND_START_BUFFER_PROCESSING, msg ID=%d ", id);
    send_COMMAND_START_BUFFER_PROCESSING_ack(id);
    return 1;
}

void send_COMMAND_START_BUFFER_PROCESSING_ack(int id)
{
    printf("\n \n*-*-*-* PROC: send_COMMAND_START_BUFFER_PROCESSING_ack, msg ID=%d ", id);
    json_object *ack = json_compose_COMMAND_START_BUFFER_PROCESSING_ack(id);
    json_send(ack, sdmbn_conn_proc_command);
    json_object_put(ack);
    STATS_PRINT("DONE");
}

int handle_COMMAND_DISABLE_NEW_FLOWS_BUFFER(json_object *msg, int id)
{
    printf("\n \n*-*-*-* PROC: handle_COMMAND_DISABLE_NEW_FLOWS_BUFFER, msg ID=%d ", id);
    buffer_enabled_for_new_flows = 0;

    send_COMMAND_DISABLE_NEW_FLOWS_BUFFER_ack(id);
    return 1;
}

void send_COMMAND_DISABLE_NEW_FLOWS_BUFFER_ack(int id)
{
    printf("\n \n*-*-*-* PROC: send_COMMAND_DISABLE_NEW_FLOWS_BUFFER_ack, msg ID=%d ", id);
    json_object *ack = json_compose_COMMAND_DISABLE_NEW_FLOWS_BUFFER_ack(id);
    json_send(ack, sdmbn_conn_proc_command);
    json_object_put(ack);
    STATS_PRINT("DONE");
}

int handle_COMMAND_DROP_IN_PKTS(json_object *msg, int id)
{
    printf("\n \n*-*-*-* PROC: handle_COMMAND_DROP_IN_PKTS, msg ID=%d ", id);
    json_object *key_field = json_object_object_get(msg, FIELD_KEY);
    if (NULL == key_field)
    {
        ERROR_PRINT("Disable events has no key");
        send_error(id, -1, ERROR_MALFORMED);
        return -1;
    }
    PerflowKey key;
    json_parse_perflow_key(key_field, &key);
    events_add_filter(&key, "drop-permanently", id);
    return 1;
}

int handle_COMMAND_GET_FLOWS_INFO(json_object *msg, int id)
{
    printf("\n \n*-*-*-* PROC: handle_COMMAND_GET_FLOWS_INFO, msg ID=%d ", id);

    // Check if command is supported
    if (NULL == sdmbn_locals->local_get_perflow_keys_info)
    {
        send_error(id, -1, ERROR_UNSUPPORTED);
        return -1;
    }

    // // Parse items count
    int items_count = 0;

    // Get message type
    json_object *count_field = json_object_object_get(msg, FIELD_COUNT);
    if (NULL == count_field)
    {
        ERROR_PRINT("JSON from controller has no count_field, default 0 is used: ");
        send_error(id, -1, ERROR_MALFORMED);
        json_object_put(msg);
    }
    items_count = (int)json_object_get_int(count_field);

    // // Wait for get lock to release
    // INFO_PRINT("Wait for get lock to release");
    // pthread_mutex_lock(&sdmbn_lock_get);
    // INFO_PRINT("Get lock released");

    int count = sdmbn_locals->local_get_perflow_keys_info(id, items_count);
    if (count < 0)
    {
        ERROR_PRINT("Local get perflow  INFO function failed");
        send_error(id, -1, ERROR_INTERNAL);
        return -1;
    }

    // Send ACK
    // send_get_perflow_ack(id, count);

    // // Release get lock
    // pthread_mutex_unlock(&sdmbn_lock_get);

    return 1;
}

int send_COMMAND_GET_FLOWS_INFO_ack(int id, PerflowKey selected_keys[], int items_count)
{
    printf("\n \n*-*-*-* PROC: send_COMMAND_GET_FLOWS_INFO_ack, msg ID=%d ", id);
    json_object *ack = json_compose_COMMAND_GET_FLOWS_INFO_ack(id, selected_keys, items_count);
    json_send(ack, sdmbn_conn_proc_command);
    json_object_put(ack);
    STATS_PRINT("DONE");
    return 1;
}



void send_COMMAND_PREPARE_FLOWS_FOR_TRANSFER_ack(int id, int count)
{
    printf("\n \n*-*-*-* PROC: send_COMMAND_PREPARE_FLOWS_FOR_TRANSFER_ack, msg ID=%d , count=%d", id, count);
    json_object *ack = json_compose_COMMAND_PREPARE_FLOWS_FOR_TRANSFER_ack(id, count);
    printf("\n \n*-*-*-* PROC: send_COMMAND_PREPARE_FLOWS_FOR_TRANSFER_ack, json done ");

    json_send(ack, sdmbn_conn_proc_command);
    json_object_put(ack);
    STATS_PRINT("DONE");
}



 PerflowKey prparation_key;
int handle_COMMAND_PREPARE_FLOWS_FOR_TRANSFER(json_object *msg, int id)
{
    printf("\n \n*-*-*-* PROC: handle_COMMAND_PREPARE_FLOWS_FOR_TRANSFER, msg ID=%d ", id);

    // Parse key
    json_object *key_field = json_object_object_get(msg, FIELD_KEY);
    if (NULL == key_field)
    {
        ERROR_PRINT("Disable events has no key");
        send_error(id, -1, ERROR_MALFORMED);
        return -1;
    }
    PerflowKey key;
    json_parse_perflow_key(key_field, &key);
    prparation_key=key;

    printf("\n track states modification\n");
    events_add_filter(&key, "track-flow-state", id);

    // Get items count
    int items_count = 0;

    json_object *count_field = json_object_object_get(msg, FIELD_COUNT);
    if (NULL == count_field)
    {
        ERROR_PRINT("JSON from controller has no count_field, default 0 is used: ");
        send_error(id, -1, ERROR_MALFORMED);
        json_object_put(msg);
    }
    items_count = (int)json_object_get_int(count_field);

    // // send_COMMAND_START_BUFFER_PROCESSING_ack(id);
    // // Wait for get lock to release
    // INFO_PRINT("Wait for get lock to release");
    // pthread_mutex_lock(&sdmbn_lock_get);
    // INFO_PRINT("Get lock released");

    int count = sdmbn_locals->local_prepare_flows_for_transfer(&key, id, items_count);
    if (count < 0)
    {
        ERROR_PRINT("Local get perflow  INFO function failed");
        send_error(id, -1, ERROR_INTERNAL);
        return -1;
    }
    printf("\n \n*-*-*-* PROC: finished preparing the states, count=%d ", count);

    // track the prepared state if it is modified, the modified states will be serialized one more time
    // when sending the states


    // Send ACK
    send_COMMAND_PREPARE_FLOWS_FOR_TRANSFER_ack(id, count);


    // // Release get lock
    // pthread_mutex_unlock(&sdmbn_lock_get);
    return 1;

}

int handle_COMMAND_TRANSFER_PREPARED_FLOWS(json_object *msg, int id)
{
    printf("\n \n*-*-*-* PROC: handle_COMMAND_TRANSFER_PREPARED_FLOWS, msg ID=%d ", id);
   //this will disable capturing pakets timestamps during state transfer
    is_state_transfer_started=1;
    events_remove_filter(&prparation_key,0);

    // // Get items count
    // int items_count = 0;

    struct timeval t0,t5;
    gettimeofday(&t0, NULL);
    long t0_us=   (t0.tv_sec * 1000 * 1000) + t0.tv_usec;
    printf("\nSTATE_TIMES: SEND (t0): %ld\n",t0_us);


    json_object *count_field = json_object_object_get(msg, FIELD_COUNT);
    if (NULL == count_field)
    {
        ERROR_PRINT("JSON from controller has no count_field, default 0 is used: ");
        send_error(id, -1, ERROR_MALFORMED);
        json_object_put(msg);
    }
    // items_count = (int)json_object_get_int(count_field);

    // send_COMMAND_START_BUFFER_PROCESSING_ack(id);
    // Wait for get lock to release
    INFO_PRINT("Wait for get lock to release");
    pthread_mutex_lock(&sdmbn_lock_get);
    INFO_PRINT("Get lock released");


    int count = sdmbn_locals->send_prepared_states(id);
    if (count < 0)
    {
        ERROR_PRINT("Local get perflow  INFO function failed");
        send_error(id, -1, ERROR_INTERNAL);
        return -1;
    }
    state_sent_total=count;
    printf("\n \n*-*-*-* PROC: finished preparing the states, count=%d ", count);

    // // Send ACK
    // this ack is now sent by statc.c when all put_perflow_ack recieved
    // send_COMMAND_TRANSFER_PREPARED_FLOWS_ack(id, count);

    // Release get lock
    pthread_mutex_unlock(&sdmbn_lock_get);

    gettimeofday(&t5, NULL);
    long t5_us=   (t5.tv_sec * 1000 * 1000) + t5.tv_usec;
    printf("\nSTATE_TIMES: SEND(t5): %ld\n",t5_us);
    // add_timestamps_csv(t0_us,0,0,0,0,t5_us);
    return 1;
}


int handle_COMMAND_PREPARE_AND_TRANSFER_FLOWS(json_object *msg, int id)
{
    printf("\n \n*-*-*-* PROC: COMMAND_PREPARE_AND_TRANSFER_FLOWS, msg ID=%d ", id);
   //this will disable capturing pakets timestamps during state transfer
    is_state_transfer_started=1;
    events_remove_filter(&prparation_key,0);

    json_object *count_field = json_object_object_get(msg, FIELD_COUNT);
    if (NULL == count_field)
    {
        ERROR_PRINT("JSON from controller has no count_field, default 0 is used: ");
        send_error(id, -1, ERROR_MALFORMED);
        json_object_put(msg);
    }
    // items_count = (int)json_object_get_int(count_field);

    // send_COMMAND_START_BUFFER_PROCESSING_ack(id);
    // Wait for get lock to release
    INFO_PRINT("Wait for get lock to release");
    pthread_mutex_lock(&sdmbn_lock_get);
    INFO_PRINT("Get lock released");


    int count = sdmbn_locals->prepare_and_send_states(id);
    if (count < 0)
    {
        ERROR_PRINT("Local get perflow  INFO function failed");
        send_error(id, -1, ERROR_INTERNAL);
        return -1;
    }
    state_sent_total=count;
    printf("\n \n*-*-*-* PROC: finished PREPARE_AND_TRANSFER_FLOWS count=%d ", count);

    // Release get lock
    pthread_mutex_unlock(&sdmbn_lock_get);


    return 1;
}

void send_COMMAND_TRANSFER_PREPARED_FLOWS_ack(int id, int count)
{
    printf("\n \n*-*-*-* PROC: send_COMMAND_TRANSFER_PREPARED_FLOWS_ack, msg ID=%d , count=%d", id, count);

    json_object *ack = json_compose_COMMAND_TRANSFER_PREPARED_FLOWS_ACK(id, count);
    printf("\n \n*-*-*-* PROC: send_COMMAND_TRANSFER_PREPARED_FLOWS_ack, json done ");

    json_send(ack, sdmbn_conn_proc_command);
    json_object_put(ack);
    STATS_PRINT("DONE");
}


int handle_COMMAND_ENABLE_DEADBANDS(json_object *msg, int id)
{

    printf("\n \n*-*-*-* PROC: handle_COMMAND_ENABLE_DEADBANDS, msg ID=%d ", id);
//    printf("\n \n*-*-*-* PROC: handle_COMMAND_ENABLE_DEADBANDS, msg %s ", msg);
    PROC_enabled_deadbands = id;

    // Get message type
    json_object *db_threshold_field = json_object_object_get(msg, FIELD_DB_THRESHOLD);
    if (NULL == db_threshold_field)
    {
        ERROR_PRINT("JSON from controller has no db_threshold_field, default 0 is used: ");
        send_error(id, -1, ERROR_MALFORMED);
        json_object_put(msg);
    }
    PROC_DB_threshold = (double)json_object_get_double(db_threshold_field);

    // Get message type
    json_object *is_adaptive_field = json_object_object_get(msg, FIELD_IS_ADAPTIVE);
    if (NULL == is_adaptive_field)
    {
        ERROR_PRINT("JSON from controller has no is_adaptive_field, default 0 is used: ");
        send_error(id, -1, ERROR_MALFORMED);
        json_object_put(msg);
    }
    PROC_IS_DB_adaptive = (int)json_object_get_int(is_adaptive_field);



    printf("\nPROC: AFTER, PROC_DB_threshold=%f , PROC_IS_DB_adaptive=%d", PROC_DB_threshold, PROC_IS_DB_adaptive);

    // send_COMMAND_ENABLE_NEW_FLOWS_BUFFER_ack(id);
    return 1;
}

// void send_COMMAND_ENABLE_DEADBANDS_ack(int id)
// {
//     printf("\n \n*-*-*-* PROC: send_COMMAND_ENABLE_NEW_FLOWS_BUFFER_ack, msg ID=%d ", id);
//     json_object *ack = json_compose_COMMAND_ENABLE_DEADBANDS_ack(id);
//     json_send(ack, sdmbn_conn_proc_command);
//     json_object_put(ack);
//     STATS_PRINT("DONE");
// }

int handle_COMMAND_ENABLE_LINEAR_PREDICTION(json_object *msg, int id)
{

    printf("\n \n*-*-*-* PROC: handle_COMMAND_ENABLE_LINEAR_PREDICTION, msg ID=%d", id);
    PROC_enabled_linear_prediction = id;

    // Get message type
    json_object *send_feedback_field = json_object_object_get(msg, FIELD_SEND_FEEDBACK);
    if (NULL == send_feedback_field)
    {
        ERROR_PRINT("JSON from controller has no count_field, default 0 is used: ");
        send_error(id, -1, ERROR_MALFORMED);
        json_object_put(msg);
    }
    PROC_send_feedback = (int)json_object_get_int(send_feedback_field);



    // Get message type
    json_object *selective_feedback_th_field = json_object_object_get(msg, FIELD_SELECTIVE_FEEDBACK_THRESHOLD);
    if (NULL == selective_feedback_th_field)
    {
        ERROR_PRINT("JSON from controller has no count_field, default 0 is used: ");
        send_error(id, -1, ERROR_MALFORMED);
        json_object_put(msg);
    }
    PROC_linear_prediction_feedback_ratio = (int)json_object_get_int(selective_feedback_th_field);


    DEBUG_PRINT("\nPROC: AFTER, PROC_send_feedback=%d enabled_linear_prediction=%d Feedback ratio=%d",PROC_send_feedback, PROC_enabled_linear_prediction, PROC_linear_prediction_feedback_ratio );

    // send_COMMAND_ENABLE_NEW_FLOWS_BUFFER_ack(id);
    return 1;
}


int handle_COMMAND_ENABLE_RESPONSE_CACHING(json_object *msg, int id)
{

    printf("\n \n*-*-*-* PROC: handle_COMMAND_ENABLE_RESPONSE_CACHING, msg ID=%d", id);
    PROC_enabled_response_caching = id;

    DEBUG_PRINT("PROC: AFTER, enabled_response_caching=%d", PROC_enabled_response_caching);

    // send_COMMAND_ENABLE_NEW_FLOWS_BUFFER_ack(id);
    return 1;
}



int handle_COMMAND_ENABLE_STATE_COMPRESSION(json_object *msg, int id)
{

    printf("\n \n*-*-*-* PROC: handle_COMMAND_ENABLE_STATE_COMPRESSION, msg ID=%d", id);
    PROC_enable_state_compression = id;

    // Get message type
    json_object *sparse_representation_field = json_object_object_get(msg, FIELD_SPARSE_REPRESENTATION);
    if (NULL == sparse_representation_field)
    {
        ERROR_PRINT("JSON from controller has no count_field, default 0 is used: ");
        send_error(id, -1, ERROR_MALFORMED);
        json_object_put(msg);
    }
    PROC_enabled_sparse_representation = (int)json_object_get_int(sparse_representation_field);

    DEBUG_PRINT("\nPROC: AFTER, PROC_enable_state_compression=%d PROC_enabled_sparse_representation=%d",PROC_enable_state_compression, PROC_enabled_sparse_representation );

    // send_COMMAND_ENABLE_NEW_FLOWS_BUFFER_ack(id);
    return 1;
}



int proc_commands_init()
{
    STATS_PRINT("\n\n ***  (3) PROC: Connecting to commands channel ip=%s port=%d", sdmbn_config.ctrl_ip, sdmbn_config.ctrl_port_proc_command);
    // Open events communication channel
    sdmbn_conn_proc_command = conn_active_open(sdmbn_config.ctrl_ip, sdmbn_config.ctrl_port_proc_command);
    if (sdmbn_conn_proc_command < 0)
    {
        ERROR_PRINT("PROC:  Failed to open commands communication channel");
        return sdmbn_conn_proc_command;
    }

    STATS_PRINT("\n PROC: connected to commands channel succesfully\n");
    STATS_PRINT("\n PROC: Sending SYN msg \n");

    // Create SYN
    json_object *syn = json_compose_syn();

    // Send SYN
    json_send(syn, sdmbn_conn_proc_command);

    // Free JSON object
    json_object_put(syn);

    int result = pthread_mutex_init(&lock_processing_pkt, NULL);
    if (result != 0)
    {
        ERROR_PRINT("Failed to initialize processing packet lock");
        return result;
    }

    // Create SDMBN event handling thread
    result = pthread_create(&proc_command_thread, NULL, proc_commands_handler, NULL);
    if (result != 0)
    {
        ERROR_PRINT("\nPROC: Failed to initialize event handling thread");
        proc_commands_cleanup();
        return result;
    }

    if (sdmbn_locals->init != NULL)
    {
        sdmbn_locals->init();
    }

    return 1;
}

int proc_commands_cleanup()
{
    // Close event communication channel
    if (conn_close(sdmbn_conn_proc_command) >= 0)
    {
        sdmbn_conn_proc_command = -1;
    }
    else
    {
        ERROR_PRINT("Failed to close proc_commands communication channel");
    }

    return 1;
}
