#ifdef __cplusplus
extern "C" {
#endif

#ifndef _proc_command_H_
#define _proc_command_H_

#include "SDMBN.h"
#include "SDMBNJson.h"
#include <pthread.h>
#include "event.h"



///// GLOBALS ///////////////////////////////////////////////////////////////
extern int sdmbn_conn_proc_command;
extern int buffer_enabled_for_new_flows;
extern char *buffer_enabled_for_new_flows_action;
extern int is_state_transfer_started;
extern int state_sent_total;

extern int PROC_enabled_deadbands;
extern double PROC_DB_threshold;
extern int PROC_send_feedback;
//This variable enable and set when to send the prediction feedback from the Follower to the Leader
extern int PROC_linear_prediction_feedback_ratio;

extern int PROC_enabled_linear_prediction;
extern int PROC_IS_DB_adaptive;
extern int PROC_enable_state_compression;
extern int PROC_enabled_sparse_representation;


///// DEFINES ////////////////////////////////////////////////////////////////
#define COMMAND_ENABLE_NEW_FLOWS_BUFFER             "cmd-enable-new-flows-buffer"
#define COMMAND_ENABLE_NEW_FLOWS_BUFFER_ACK         "cmd-enable-new-flows-buffer-ack"

#define COMMAND_PROCESS_FLOW_BUFFER                 "cmd-process-flows-buffer"
#define COMMAND_PROCESS_FLOW_BUFFER_ack   	        "cmd-process-flows-buffer-ack"

#define COMMAND_START_BUFFER_PROCESSING             "cmd-buffer-process-start"
#define COMMAND_START_BUFFER_PROCESSING_ACK   	    "cmd-buffer-process-ack"

#define COMMAND_DISABLE_NEW_FLOWS_BUFFER            "cmd-disable-new-flows-buffer"
#define COMMAND_DISABLE_NEW_FLOWS_BUFFER_ACK        "cmd-disable-new-flows-buffer-ack"

#define COMMAND_DROP_IN_PKTS                        "cmd-drop-in-pkts"

#define COMMAND_GET_FLOWS_INFO                      "cmd-get-flows-info"
#define COMMAND_GET_FLOWS_INFO_ACK                  "cmd-get-flows-info-ack"

#define COMMAND_PREPARE_FLOWS_FOR_TRANSFER          "cmd-prp-flows-trans"
#define COMMAND_PREPARE_FLOWS_FOR_TRANSFER_ACK      "cmd-prp-flows-trans-ack"

#define COMMAND_PREPARE_AND_TRANSFER_FLOWS          "cmd-prp-trans-flows" //this command will prepare and transfer the states

#define COMMAND_TRANSFER_PREPARED_FLOWS             "cmd-trans-prp-flows"
#define COMMAND_TRANSFER_PREPARED_FLOWS_ACK         "cmd-trans-prp-flows-ack"
// #define COMMAND_ENABLE_NEW_FLOWS_BUFFER                "buffer-process-start"

#define COMMAND_ENABLE_DEADBANDS                    "cmd-enable-deadbands"
#define COMMAND_ENABLE_DEADBANDS_ACK                "cmd-enable-deadbands-ack"

#define COMMAND_ENABLE_LINEAR_PREDICTION            "cmd-enable-linear-prediction"
#define COMMAND_ENABLE_LINEAR_PREDICTION_ACK        "cmd-enable-linear-prediction-ack"

#define COMMAND_ENABLE_RESPONSE_CACHING            "cmd-enable-response_caching"
#define COMMAND_ENABLE_RESPONSE_CACHING_ACK        "cmd-enable-response_caching-ack"

#define COMMAND_ENABLE_STATE_COMPRESSION            "cmd-enable-state-compression"

///// FUNCTION PROTOTYPES ///////////////////////////////////////////////////
// int handle_enable_proc_commands(json_object *msg, int id);
// int handle_disable_proc_commands(json_object *msg, int id);
int handle_COMMAND_DROP_IN_PKTS(json_object *msg, int id);
int proc_commands_init();
int proc_commands_cleanup();
void send_COMMAND_TRANSFER_PREPARED_FLOWS_ack(int id, int count);
#endif

#ifdef __cplusplus
}
#endif
