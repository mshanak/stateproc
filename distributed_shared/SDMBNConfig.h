#ifdef __cplusplus
extern "C" {
#endif

#ifndef _SDMBNConfig_H_
#define _SDMBNConfig_H_

#include <stdint.h>
#include <sys/time.h>
#include <pcap.h>
#include <arpa/inet.h>


///// DEFINES ////////////////////////////////////////////////////////////////
#define CONFIG_FILE "sdmbn.conf"
#define CONF_KEY_LEN    32
#define CONF_VALUE_LEN  32

#define CONF_CTRL_IP_DEFAULT            "127.0.0.1"
#define CONF_CTRL_PORT_STATE_DEFAULT    7790
#define CONF_CTRL_PORT_EVENT_DEFAULT    7791
#define CONF_RELEASE_GET_PKTS_DEFAULT   -1
#define CONF_RELEASE_GET_FLOWS_DEFAULT  -1
#define CONF_MAX_GET_FLOWS_DEFAULT      -1
#define STATE_IP_PRE__DEFAULT  "192.168.0"
//#define MAX_DEST_HOSTS_DEFAULT      10
#define CONF_CTRL_PORT_PROC_COMMAND_DEFAULT    7796


#define CONF_CTRL_IP_LEN  16

#define CONF_CTRL_IP            "ctrl_ip"
#define CONF_CTRL_PORT_STATE    "ctrl_port_state"
#define CONF_CTRL_PORT_EVENT    "ctrl_port_event"
#define CONF_CTRL_PORT_PROC_COMMAND    "ctrl_port_proc_command" //PROC:
#define CONF_RELEASE_GET_PKTS   "release_get_pkts"
#define CONF_RELEASE_GET_FLOWS  "release_get_flows"
#define CONF_MAX_GET_FLOWS      "max_get_flows"
#define STATE_IP_PRE      "state_ip_pre"
//#define MAX_DEST_HOSTS      "max_dest_hosts"


///// STRUCTURES /////////////////////////////////////////////////////////////
typedef struct {
    char ctrl_ip[CONF_CTRL_IP_LEN];
	uint16_t ctrl_port_state;
	uint16_t ctrl_port_event;
	uint16_t ctrl_port_proc_command; //PROC: Commands port
    int release_get_pkts;
    int release_get_flows;
    int max_get_flows;
    char state_ip_pre[INET_ADDRSTRLEN];
//    int max_dest_hosts;
} SDMBNConfig;

///// FUNCTION PROTOTYPES ////////////////////////////////////////////////////
int sdmbn_parse_config();

#endif

#ifdef __cplusplus
}
#endif
