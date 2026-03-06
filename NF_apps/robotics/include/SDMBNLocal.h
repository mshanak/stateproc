#ifndef _SDMBNLocal_H_
#define _SDMBNLocal_H_

#include <SDMBN.h>

///// DEBUGGING MACROS ///////////////////////////////////////////////////////
//#define SDMBN_SERIALIZE

//#define SDMBN_INFO
//#define SDMBN_ERROR





///// STRUCTS ////////////////////////////////////////////////////////////////
typedef struct {
    int gets_per_count;
    long gets_per_time;
    int puts_per_count;
    long puts_per_time;

    int gets_mul_count;
    long gets_mul_time;
    int puts_mul_count;
    long puts_mul_time;

    int pkts_received;
    int flows_active;
    int reprocess_raised;

    int pkts_nofilter_count;
    int pkts_drop_count;
    int pkts_buffer_count;
    int pkts_nobuffer_count;
    int pkts_release_count;
    int pkts_process_count;
    int events_count;
} SDMBNStatistics;


typedef struct  PreparedState{
    int hashkey;
    PerflowKey *connkey;
    char *state;
    int seq;
} PreparedState;


extern SDMBNStatistics sdmbn_stats;















#ifdef SDMBN_SERIALIZE
    #define SERIALIZE_PRINT(...) printf(__VA_ARGS__); printf("\n");
#else
    #define SERIALIZE_PRINT(...)
#endif

#ifdef SDMBN_INFO
    #define INFO_PRINT(...) printf(__VA_ARGS__); printf("\n");
    #ifndef SDMBN_ERROR
        #define SDMBN_ERROR
    #endif
#else
    #define INFO_PRINT(...)
#endif

#ifdef SDMBN_ERROR
    #define ERROR_PRINT(...) printf(__VA_ARGS__); printf("\n");
#else
    #define ERROR_PRINT(...)
#endif

///// FUNCTION PROTOTYPES ////////////////////////////////////////////////////
int local_get_perflow(PerflowKey *key, int id, int raiseEvents);
int local_put_perflow(int hashkey, PerflowKey *key, char *state);
int local_get_shared(int id);
int local_put_shared(int hashkey, char *state);
int local_get_multiflow(PerflowKey *key, int id);
int local_put_multiflow(int hashkey, PerflowKey *key, char *state);
int local_del_multiflow(PerflowKey *key, int id, int force);
int local_del_perflow(PerflowKey *key, int id);
int local_get_perflow_keys_info(int id,int limit);
int local_prepare_flows_for_transfer(PerflowKey *key, int id, int items_count);
int local_send_prepared_states(int id);
int local_handle_batch_Ack(int id);
int prepare_and_send_states(int);

#endif
