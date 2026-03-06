#ifdef __cplusplus
extern "C" {
#endif

#ifndef _state_H_
#define _state_H_

#include "SDMBN.h"
#include <pthread.h>
//#include <netinet/in.h>
#include <arpa/inet.h>

///////STRUCT//////////////
typedef struct {
    char hostIP[INET_ADDRSTRLEN];
    int hostPort;
} DestHostList;



///// GLOBALS ///////////////////////////////////////////////////////////////
extern int sdmbn_conn_state;

///// FUNCTION PROTOTYPES ///////////////////////////////////////////////////
int state_init();
int state_cleanup();

#endif

#ifdef __cplusplus
}
#endif
