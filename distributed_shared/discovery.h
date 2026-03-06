#ifdef __cplusplus
extern "C" {
#endif

#ifndef _discovery_H_
#define _discovery_H_

///// DEFINES ////////////////////////////////////////////////////////////////
#define DISCOVERY_ETHERTYPE  0x88B5
#define STATE_ETHERNETYPE 0x88B6
#define DISCOVERY_FREQUENCY  30

///// FUNCTION PROTOTYPES ////////////////////////////////////////////////////
void *discovery_send(void *arg);

void *discovery_send_state_info(void *arg); // for FAST

#endif

#ifdef __cplusplus
}
#endif
