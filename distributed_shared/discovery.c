#include "SDMBN.h"
#include "SDMBNCore.h"
#include "discovery.h"
#include "SDMBNDebug.h"
#include "SDMBNJson.h"
#include <string.h>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <netinet/ether.h>
#include <linux/if_packet.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <ifaddrs.h>

//#define INTF_LEN 10

//void get_itf_name(char *itf_name) {
//        struct ifaddrs *ifAddrStruct;
//        void *tmpAddrPtr;
//        char ip[INET_ADDRSTRLEN];
//        getifaddrs(&ifAddrStruct);
//        while (ifAddrStruct != NULL) {
//                if (ifAddrStruct->ifa_addr->sa_family==AF_INET) {
//                        tmpAddrPtr=&((struct sockaddr_in *)ifAddrStruct->ifa_addr)->sin_addr;
//                        inet_ntop(AF_INET, tmpAddrPtr, ip, INET_ADDRSTRLEN);
//                        if(strstr(ip,sdmbn_config.state_ip_pre)!= NULL) {
//                            printf("\nFAST: State interface is %s\n", ifAddrStruct -> ifa_name);
//                            strcpy(itf_name, ifAddrStruct -> ifa_name);
//                            printf("FAST: here is still fine %s", itf_name);
//                            break;
//                        }
//                }
//                ifAddrStruct=ifAddrStruct->ifa_next;
//        }
//        printf("FAST: I am reaching here");
//        //free ifaddrs
////        freeifaddrs(ifAddrStruct);
//}


void *discovery_send(void *arg)
{
    printf("--------------discovery_send-----------------");
    INFO_PRINT("Discovery sending thread started");
//    printf("IP_Pre_is_here: %s", sdmbn_config.state_ip_pre);

    /*
     * Code for sending a raw packet was customized based on the code at
     * http://austinmarton.wordpress.com/2011/09/14/
     *  sending-raw-ethernet-packets-from-a-specific-interface-in-c-on-linux/
     */

    // Open RAW socket to send on
    int rawsock = socket(AF_PACKET, SOCK_RAW, htons(DISCOVERY_ETHERTYPE));
    if (rawsock < 0) 
    {
        ERROR_PRINT("Failed to open discovery socket");
        return NULL;
    }

    // Get the index of the interface to send on
    struct ifreq if_idx;
    memset(&if_idx, 0, sizeof(struct ifreq));
    strcpy(if_idx.ifr_name, sdmbn_locals->device);    // FAST: this will get the interface which NF handle the traffic (see prads.c line 1539)
    printf("if_idx.ifrname = %c",*if_idx.ifr_name );
    if (ioctl(rawsock, SIOCGIFINDEX, &if_idx) < 0)
    {
        ERROR_PRINT("Failed to set interface %s for discovery socket",
                sdmbn_locals->device);
        return NULL;
    }

    // Get the MAC address of the interface to send on
    struct ifreq if_mac;
    memset(&if_mac, 0, sizeof(struct ifreq));
    strcpy(if_mac.ifr_name, sdmbn_locals->device);
    printf("mac.ifrname = %c",*if_mac.ifr_name );
    if (ioctl(rawsock, SIOCGIFHWADDR, &if_mac) < 0)
    {
        ERROR_PRINT("Failed to set MAC address for discovery socket");
        return NULL;
    } 

    // Construct the Ethernet header 
    int tx_len = 0;
    char sendbuf[1500];
    struct ether_header *eh = (struct ether_header *) sendbuf;
    memset(sendbuf, 0, 1500);
    eh->ether_shost[0] = ((uint8_t *)&if_mac.ifr_hwaddr.sa_data)[0];
    eh->ether_shost[1] = ((uint8_t *)&if_mac.ifr_hwaddr.sa_data)[1];
    eh->ether_shost[2] = ((uint8_t *)&if_mac.ifr_hwaddr.sa_data)[2];
    eh->ether_shost[3] = ((uint8_t *)&if_mac.ifr_hwaddr.sa_data)[3];
    eh->ether_shost[4] = ((uint8_t *)&if_mac.ifr_hwaddr.sa_data)[4];
    eh->ether_shost[5] = ((uint8_t *)&if_mac.ifr_hwaddr.sa_data)[5];
    eh->ether_dhost[0] = 0xFF; 
    eh->ether_dhost[1] = 0xFF;
    eh->ether_dhost[2] = 0xFF;
    eh->ether_dhost[3] = 0xFF;
    eh->ether_dhost[4] = 0xFF;
    eh->ether_dhost[5] = 0xFF;
    // for fast. why 0-5: MAC adderess requires 6 bytes. Example: 00:50:56:c0:00:03
    eh->ether_type = htons(DISCOVERY_ETHERTYPE);
    tx_len += sizeof(struct ether_header);

    // Construct the discover message
    json_object *discover = json_compose_discover();
    char *jsonstr = (char*)json_object_to_json_string(discover);
    int jsonlen = strlen(jsonstr);
    strncpy(sendbuf + tx_len, jsonstr, jsonlen);
    tx_len += jsonlen;
    sendbuf[tx_len] = '\n';
    tx_len++;
    // Free JSON object
    json_object_put(discover);

    // Prepare to send the raw Ethernet packet
    // Destination address
    struct sockaddr_ll socket_address;
    // Index of the network device
    socket_address.sll_ifindex = if_idx.ifr_ifindex;
    // Address length
    socket_address.sll_halen = ETH_ALEN;
    // Destination MAC
    socket_address.sll_addr[0] = 0xFF;
    socket_address.sll_addr[1] = 0xFF;
    socket_address.sll_addr[2] = 0xFF;
    socket_address.sll_addr[3] = 0xFF;
    socket_address.sll_addr[4] = 0xFF;
    socket_address.sll_addr[5] = 0xFF;


    // TRY TO replicate this method for state port, get the interface from the sdmbn.conf

    while(1)
    {
        // Send packet
        if (sendto(rawsock, sendbuf, tx_len, 0, 
                    (struct sockaddr*)&socket_address, 
                    sizeof(struct sockaddr_ll)) < 0)
        {
            ERROR_PRINT("Failed to send discovery packet");
            return NULL;
        }
        DEBUG_PRINT("Sent discovery packet");
        sleep(DISCOVERY_FREQUENCY);
    }
}



void *discovery_send_state_info(void *arg)
{
    printf("--------------FAST: discovery_send-----------------");
    INFO_PRINT("FAST: Discovery sending thread started");
    printf("IP_Pre_is_here: %s", sdmbn_config.state_ip_pre);
    printf("Get the devide:%s", sdmbn_locals->ext_device);


//    char sintf[500];  // state interface
//    strcpy(sintf, "");
//    char * sintf;
//    sintf = (char*) malloc(INTF_LEN);
//    struct ifaddrs *ifAddrStruct;
//    void *tmpAddrPtr;
//    char ip[INET_ADDRSTRLEN];
//    getifaddrs(&ifAddrStruct);
//    while (ifAddrStruct != NULL) {
//            if (ifAddrStruct->ifa_addr->sa_family==AF_INET) {
//                    tmpAddrPtr=&((struct sockaddr_in *)ifAddrStruct->ifa_addr)->sin_addr;
//                    inet_ntop(AF_INET, tmpAddrPtr, ip, INET_ADDRSTRLEN);
//                    if(strstr(ip,sdmbn_config.state_ip_pre)!= NULL) {
//                        printf("\nFAST: State interface is %s\n", ifAddrStruct -> ifa_name);
//                        break;
//                    }
//            }
//            ifAddrStruct=ifAddrStruct->ifa_next;
//    }
//    printf("FAST: I am reaching here");
    //free ifaddrs
//    freeifaddrs(ifAddrStruct);


//    get_itf_name(sintf);
//    printf("State intf name %s", sinft);
//    free(sintf);
//
    /*
     * Code for sending a raw packet was customized based on the code at
     * http://austinmarton.wordpress.com/2011/09/14/
     *  sending-raw-ethernet-packets-from-a-specific-interface-in-c-on-linux/
     */

    // Open RAW socket to send on
//    printf("FAST: Check socket");
    int rawsock = socket(AF_PACKET, SOCK_RAW, htons(STATE_ETHERNETYPE));
    if (rawsock < 0)
    {
        ERROR_PRINT("Failed to open discovery socket");
        return NULL;
    }
    printf("FAST: Socket worked well");
    // Get the index of the interface to send on
    struct ifreq if_idx;
    printf("FAST: first check");
    memset(&if_idx, 0, sizeof(struct ifreq));
//    printf("FAST: check intf name");
    strcpy(if_idx.ifr_name, sdmbn_locals->ext_device);
    printf("FAST: intf worked well");
    printf("\n FAST: if_idx.ifrname = %s", if_idx.ifr_name );
//    printf("FAST: I am here");
    if (ioctl(rawsock, SIOCGIFINDEX, &if_idx) < 0)
    {
        ERROR_PRINT("Failed to set interface %s for discovery socket", sdmbn_locals->ext_device);
        return NULL;
    }
//
//
    // Get the MAC address of the interface to send on
    struct ifreq if_mac;
    memset(&if_mac, 0, sizeof(struct ifreq));
    strcpy(if_mac.ifr_name, sdmbn_locals->ext_device);
    printf("mac.ifrname = %s", if_mac.ifr_name );
    if (ioctl(rawsock, SIOCGIFHWADDR, &if_mac) < 0)
    {
        ERROR_PRINT("Failed to set MAC address for discovery socket");
        return NULL;
    }

    // Construct the Ethernet header
    int tx_len = 0;
    char sendbuf[1500];
    struct ether_header *eh = (struct ether_header *) sendbuf;
    memset(sendbuf, 0, 1500);
    eh->ether_shost[0] = ((uint8_t *)&if_mac.ifr_hwaddr.sa_data)[0];
    eh->ether_shost[1] = ((uint8_t *)&if_mac.ifr_hwaddr.sa_data)[1];
    eh->ether_shost[2] = ((uint8_t *)&if_mac.ifr_hwaddr.sa_data)[2];
    eh->ether_shost[3] = ((uint8_t *)&if_mac.ifr_hwaddr.sa_data)[3];
    eh->ether_shost[4] = ((uint8_t *)&if_mac.ifr_hwaddr.sa_data)[4];
    eh->ether_shost[5] = ((uint8_t *)&if_mac.ifr_hwaddr.sa_data)[5];
    eh->ether_dhost[0] = 0xFF;
    eh->ether_dhost[1] = 0xFF;
    eh->ether_dhost[2] = 0xFF;
    eh->ether_dhost[3] = 0xFF;
    eh->ether_dhost[4] = 0xFF;
    eh->ether_dhost[5] = 0xFF;
    // for fast. why 0-5: MAC adderess requires 6 bytes. Example: 00:50:56:c0:00:03
    eh->ether_type = htons(STATE_ETHERNETYPE);
    tx_len += sizeof(struct ether_header);

    // Construct the discover message
    json_object *discover = json_compose_discover();
    char *jsonstr = (char*)json_object_to_json_string(discover);
    int jsonlen = strlen(jsonstr);
    strncpy(sendbuf + tx_len, jsonstr, jsonlen);
    tx_len += jsonlen;
    sendbuf[tx_len] = '\n';
    tx_len++;
    // Free JSON object
    json_object_put(discover);

    // Prepare to send the raw Ethernet packet
    // Destination address
    struct sockaddr_ll socket_address;
    // Index of the network device
    socket_address.sll_ifindex = if_idx.ifr_ifindex;
    // Address length
    socket_address.sll_halen = ETH_ALEN;
    // Destination MAC
    socket_address.sll_addr[0] = 0xFF;
    socket_address.sll_addr[1] = 0xFF;
    socket_address.sll_addr[2] = 0xFF;
    socket_address.sll_addr[3] = 0xFF;
    socket_address.sll_addr[4] = 0xFF;
    socket_address.sll_addr[5] = 0xFF;
    while(1)
    {
        // Send packet
        if (sendto(rawsock, sendbuf, tx_len, 0,
                    (struct sockaddr*)&socket_address,
                    sizeof(struct sockaddr_ll)) < 0)
        {
            ERROR_PRINT("Failed to send discovery packet");
            return NULL;
        }
        DEBUG_PRINT("Sent discovery packet");
        sleep(DISCOVERY_FREQUENCY);
    }
}