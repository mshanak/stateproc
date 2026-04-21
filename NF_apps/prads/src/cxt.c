#include <assert.h>
#include <sys/time.h>
#include <string.h>
#include "common.h"
#include "prads.h"
#include "cxt.h"
#include "sys_func.h"
#include "config.h"
#include "output-plugins/log.h"
#include <SDMBN.h>
#include "SDMBNLocal.h"
#include "serialize.h"
#include "assets.h"
// #include <json/json_types.h>
#include <json/json.h>
#define MAX_BATCH_SIZE 65536  // 64KB - tcp packet size, this variable is used for batching the state transfer

static void local_raise_reprocess(connection *cxt, packetinfo *pi);

extern globalconfig config;


uint64_t cxtrackerid;
connection *bucket[BUCKET_SIZE];
PreparedState bucket_tmp[BUCKET_SIZE];//MAHDI:
connection *bucket_dry[BUCKET_SIZE];//MAHDI: the modified states during the preparation phase
long overall_pserz_time = 0;
long overall_pdeserz_time = 0;
long overall_pstate_size = 0;

void cxt_init()
{
    cxtrackerid = 0;
}

/* freshly smelling connection :d */
connection *cxt_new(packetinfo *pi)
{
    struct in6_addr ips;
    struct in6_addr ipd;
    connection *cxt;
    cxtrackerid++;
    cxt = (connection *) calloc(1, sizeof(connection));
    assert(cxt);
    cxt->cxid = cxtrackerid;

    sdmbn_notify_flow_created();

    cxt->af = pi->af;
    if(pi->tcph) cxt->s_tcpFlags = pi->tcph->t_flags;
    //cxt->s_tcpFlags |= (pi->tcph ? pi->tcph->t_flags : 0x00);//why??
    //cxt->d_tcpFlags = 0x00;
    cxt->s_total_bytes = pi->packet_bytes;
    cxt->s_total_pkts = 1;
    cxt->start_time = pi->pheader->ts.tv_sec;
    cxt->last_pkt_time = pi->pheader->ts.tv_sec;

    if(pi-> af== AF_INET6){
        cxt->s_ip = PI_IP6SRC(pi);
        cxt->d_ip = PI_IP6DST(pi);
    }else {
        ips.s6_addr32[0] = pi->ip4->ip_src;
        ipd.s6_addr32[0] = pi->ip4->ip_dst;
        cxt->s_ip = ips;
        cxt->d_ip = ipd;
    }

    cxt->s_port = pi->s_port;
    cxt->d_port = pi->d_port;
    cxt->proto = pi->proto;
    cxt->hw_proto = ntohs(pi->eth_type);

    cxt->check = 0x00;
    cxt->c_asset = NULL;
    cxt->s_asset = NULL;
    cxt->reversed = 0;

    return cxt;
}

int connection_tracking(packetinfo *pi)
{
    static char ip_addr_s[INET6_ADDRSTRLEN];
    static char ip_addr_d[INET6_ADDRSTRLEN];
    cx_track(pi);

    if(config.cflags & CONFIG_CONNECT){
        log_connection(pi->cxt, CX_EXCESSIVE);
    }
    return 0;
}

int cxt_update_client(connection *cxt, packetinfo *pi)
{
    if(cxt->gotten <= 0) {
      /* process as normal packet, update everything in context */
      cxt->last_pkt_time = pi->pheader->ts.tv_sec;
  
      if(pi->tcph) cxt->s_tcpFlags |= pi->tcph->t_flags;
      cxt->s_total_bytes += pi->packet_bytes;
      cxt->s_total_pkts += 1;
      
      if(!cxt->c_asset)
          cxt->c_asset = pi->asset; // connection client asset
    }
    else {
      /* touched state that has been moved and hence set to be dropped */
      pi->drop_flag = true;
    }

    pi->cxt = cxt;
    pi->sc = SC_CLIENT;

    if (cxt->s_total_bytes > MAX_BYTE_CHECK
        || cxt->s_total_pkts > MAX_PKT_CHECK) {
        return 0;   // Dont Check!
    }
    return SC_CLIENT;
}

int cxt_update_server(connection *cxt, packetinfo *pi)
{
    if(cxt->gotten <= 0) {
      /* state untouched; process as normal packet, update everything in context */
      cxt->last_pkt_time = pi->pheader->ts.tv_sec;
  
      if(pi->tcph) cxt->d_tcpFlags |= pi->tcph->t_flags;
      cxt->d_total_bytes += pi->packet_bytes;
      cxt->d_total_pkts += 1;
      
      if(!cxt->s_asset)
          cxt->s_asset = pi->asset; // server asset
    }
    else {
    	/* touched state that has been moved and hence set to be dropped */
    	pi->drop_flag = true;
    }

    pi->cxt = cxt;
    pi->sc = SC_SERVER;

    if (cxt->d_total_bytes > MAX_BYTE_CHECK
        || cxt->d_total_pkts > MAX_PKT_CHECK) {
        return 0;   // Dont check!
    }
    return SC_SERVER;
}

/* return value: client or server?
 *** USED TO BE: 0 = dont check, 1 = client, 2 = server
 * now returns 0, SC_CLIENT(=1), SC_SERVER(=2)
 */

int cx_track(packetinfo *pi) {
    struct in6_addr *ip_src;
    struct in6_addr *ip_dst;
    struct in6_addr ips;
    struct in6_addr ipd;
    uint16_t src_port = pi->s_port;
    uint16_t dst_port = pi->d_port;
    int af = pi->af;
    connection *cxt = NULL;
    connection *head = NULL;
    uint32_t hash;
    int result = 0;

    if(af== AF_INET6){
        ip_src = &PI_IP6SRC(pi);
        ip_dst = &PI_IP6DST(pi);
    }else {
        // ugly hack :(
        // the way we do ip4/6 is DIRTY
        ips.s6_addr32[0] = pi->ip4->ip_src;
        ipd.s6_addr32[0] = pi->ip4->ip_dst;
        ip_src = &ips;
        ip_dst = &ipd;
    }

    // find the right connection bucket
    if (af == AF_INET) {
        hash = CXT_HASH4(IP4ADDR(ip_src),IP4ADDR(ip_dst),src_port,dst_port,pi->proto);
    } else if (af == AF_INET6) {
        hash = CXT_HASH6(ip_src,ip_dst,src_port,dst_port,pi->proto);
    }

    pthread_mutex_lock(&ConnEntryLock);
    cxt = bucket[hash];
    head = cxt;

    // search through the bucket
    while (cxt != NULL) {
        // Two-way compare of given connection against connection table
        if (af == AF_INET) {
            if (CMP_CXT4(cxt,IP4ADDR(ip_src),src_port,IP4ADDR(ip_dst),dst_port)){
                // Client sends first packet (TCP/SYN - UDP?) hence this is a client
                local_raise_reprocess(cxt, pi);
                result = cxt_update_client(cxt, pi);
                pthread_mutex_unlock(&ConnEntryLock);
                return result;

            } else if (CMP_CXT4(cxt,IP4ADDR(ip_dst),dst_port,IP4ADDR(ip_src),src_port)) {
                // This is a server (Maybe not when we start up but in the long run)
                local_raise_reprocess(cxt, pi);
                result = cxt_update_server(cxt, pi);
                pthread_mutex_unlock(&ConnEntryLock);
                return result;
            }
        } else if (af == AF_INET6) {
            if (CMP_CXT6(cxt,ip_src,src_port,ip_dst,dst_port)){
                result = cxt_update_client(cxt, pi);
                pthread_mutex_unlock(&ConnEntryLock);
                return result;
            } else if (CMP_CXT6(cxt,ip_dst,dst_port,ip_src,src_port)){
                result = cxt_update_server(cxt, pi);
                pthread_mutex_unlock(&ConnEntryLock);
                return result;
            }
        }
        cxt = cxt->next;
    }
    // bucket turned upside down didn't yeild anything. new connection
    cxt = cxt_new(pi);
    log_connection(cxt, CX_NEW);

    /* * New connections are pushed on to the head of bucket[s_hash] */
    cxt->next = head;
    if (head != NULL) {
        // are we doubly linked?
        head->prev = cxt;
    }
    bucket[hash] = cxt;
    pi->cxt = cxt;

    pthread_mutex_unlock(&ConnEntryLock);
    /* * Return value should be 1, telling to do client service fingerprinting */
    return 1;
}

void reverse_pi_cxt(packetinfo *pi)
{
    uint8_t tmpFlags;
    uint64_t tmp_pkts;
    uint64_t tmp_bytes;
    struct in6_addr tmp_ip;
    uint16_t tmp_port;
    connection *cxt;

    cxt = pi->cxt;

    /* First we chang the cxt */
    /* cp src to tmp */
    tmpFlags = cxt->s_tcpFlags;
    tmp_pkts = cxt->s_total_pkts;
    tmp_bytes = cxt->s_total_bytes;
    tmp_ip = cxt->s_ip;
    tmp_port = cxt->s_port;

    /* cp dst to src */
    cxt->s_tcpFlags = cxt->d_tcpFlags;
    cxt->s_total_pkts = cxt->d_total_pkts;
    cxt->s_total_bytes = cxt->d_total_bytes;
    cxt->s_ip = cxt->d_ip;
    cxt->s_port = cxt->d_port;

    /* cp tmp to dst */
    cxt->d_tcpFlags = tmpFlags; 
    cxt->d_total_pkts = tmp_pkts;
    cxt->d_total_bytes = tmp_bytes;
    cxt->d_ip = tmp_ip;
    cxt->d_port = tmp_port;

    /* Not taking any chances :P */
    cxt->c_asset = cxt->s_asset = NULL;
    cxt->check = 0x00;

    /* Then we change pi */
    if (pi->sc == SC_CLIENT)
       pi->sc = SC_SERVER;
    else
       pi->sc = SC_CLIENT;
}

/*
 This sub marks sessions as ENDED on different criterias:

 XXX: May be the fugliest code in PRADS :-(
*/

void end_sessions()
{

    connection *cxt;
    int iter;
    int cxstatus = CX_NONE;
    int ended, expired = 0;
    uint32_t curcxt = 0;
    time_t check_time = time(NULL);

    log_rotate(check_time);
    for (iter = 0; iter < BUCKET_SIZE; iter++) {
        cxt = bucket[iter];
        while (cxt != NULL) {
            curcxt++;
            /* TCP */
            if (cxt->proto == IP_PROTO_TCP) {
                /* * FIN from both sides */
                if (cxt->s_tcpFlags & TF_FIN && cxt->d_tcpFlags & TF_FIN
                    && (check_time - cxt->last_pkt_time) > 5) {
                    cxstatus = CX_ENDED;
                } /* * RST from either side */
                else if ((cxt->s_tcpFlags & TF_RST
                          || cxt->d_tcpFlags & TF_RST)
                          && (check_time - cxt->last_pkt_time) > 5) {
                    cxstatus = CX_ENDED;
                }
                else if ((check_time - cxt->last_pkt_time) > TCP_TIMEOUT) {
                    cxstatus = CX_EXPIRE;
                }
            }
            /* UDP */
            else if (cxt->proto == IP_PROTO_UDP
                     && (check_time - cxt->last_pkt_time) > 6000) {
                cxstatus = CX_EXPIRE;
            }
            /* ICMP */
            else if (cxt->proto == IP_PROTO_ICMP
                     || cxt->proto == IP6_PROTO_ICMP) {
                if ((check_time - cxt->last_pkt_time) > 6000) {
                    cxstatus = CX_EXPIRE;
                }
            }
            /* All Other protocols */
            else if ((check_time - cxt->last_pkt_time) > TCP_TIMEOUT) {
                cxstatus = CX_EXPIRE;
            }

            if (cxstatus == CX_ENDED || cxstatus == CX_EXPIRE) {
                /* remove from the hash */
                if (cxt->prev)
                    cxt->prev->next = cxt->next;
                if (cxt->next)
                    cxt->next->prev = cxt->prev;
                connection *tmp = cxt;

                log_connection(cxt, cxstatus);
                cxstatus = CX_NONE;

                cxt = cxt->prev;

                del_connection(tmp, &bucket[iter]);
                if (cxt == NULL) {
                    bucket[iter] = NULL;
                }
            } else {
                cxt = cxt->prev;
            }
        } // end while cxt
    } // end for buckets
}

void log_connection_all()
{
    int i;
    connection *cxt;
    if(! (config.cflags & CONFIG_CXWRITE))
        return;
    for(i = 0; i < BUCKET_SIZE; i++) {
        cxt = bucket[i];
        while(cxt) {
            log_connection(cxt, CX_HUMAN);
            cxt = cxt->next;
        }
    }
}

void del_connection(connection * cxt, connection ** bucket_ptr)
{
    connection *prev = cxt->prev;       /* OLDER connections */
    connection *next = cxt->next;       /* NEWER connections */

    if (prev == NULL) {
        // beginning of list
        *bucket_ptr = next;
        // not only entry
        if (next)
            next->prev = NULL;
    } else if (next == NULL) {
        // at end of list!
        prev->next = NULL;
    } else {
        // a node.
        prev->next = next;
        next->prev = prev;
    }

    cxt->c_asset = NULL;
    cxt->s_asset = NULL;
    
    /*
     * Free and set to NULL 
     */
    free(cxt);
    cxt = NULL;

    sdmbn_notify_flow_destroyed();
}

void end_all_sessions()
{
    connection *cxt;
    int cxkey;
    FILE *cxtFile = NULL;

    log_rotate(time(NULL));
    for (cxkey = 0; cxkey < BUCKET_SIZE; cxkey++) {
        cxt = bucket[cxkey];
        while (cxt != NULL) {
            connection *tmp = cxt;

            log_connection(cxt, CX_ENDED);
            cxt = cxt->next;
            del_connection(tmp, &bucket[cxkey]);
            if (cxt == NULL) {
                bucket[cxkey] = NULL;
            }
        }
    }
    if (cxtFile != NULL) {
        fclose(cxtFile);
    }
}

void cxt_log_buckets(int dummy)
{
    connection *cxt = NULL;
    FILE *logfile = NULL;
    int i;
    int len;

    logfile = fopen("/tmp/prads-buckets.log", "w");
    if (!logfile)
        return;

    dlog("Recieved SIGUSR1 - Dumping bucketlist to logfile\n");
    for (i = 0; i < BUCKET_SIZE; i++) {
        len = 0;
        for (cxt = bucket[i]; cxt; cxt = cxt->next)
            len++;
        if (len > 0)
            fprintf(logfile, "%d in bucket[%5d]\n", len, i);
    }

    fflush(logfile);
    fclose(logfile);
}



/* vector comparisons to speed up cx tracking.
 * meaning, compare source:port and dest:port at the same time.
 *
 * about vectors and potential improvements:
 * * all 64bit machines have at least SSE2 instructions * *BUT* there is no guarantee we won't loose time on
 * copying the vectors around.
 * ... indeed, a quick objdump shows us that
 * there is a shitton of mov instructions to align the addresses.
 *
 * Needs support to give improvements: 
 * the addresses should already be aligned as a 128-bit word
 * in the connection tracking bucket.
 *
 * note, we can employ the same technique for ipv6 addresses, but
 * one address at a time.
 */
#ifdef VECTOR_CXTRACKER
// vector fill: srcprt,dstprt,srcip,dstip = 96 bytes. rest is 0
#define VEC_FILL(vec, _ipsrc,_ipdst,_portsrc,_portdst) do {\
    vec.s[0] = (_portsrc); \
    vec.s[1] = (_portdst); \
    vec.w[1] = (_ipsrc); \
    vec.w[2] = (_ipdst); \
    vec.w[3] = 0; \
} while (0)

inline void cx_track_simd_ipv4(packetinfo *pi)
{
    connection *cxt = NULL;
    connection *head = NULL;
    uint32_t hash;

    // add to packetinfo ? dont through int32 around :)
    hash = make_hash(pi);
    pthread_mutex_lock(&ConnEntryLock);
    cxt = bucket[hash];
    head = cxt;

    ip6v incoming;
    ip6v compare;
    VEC_FILL(incoming,
        pi->ip_src.__u6_addr.__u6_addr32[0],
        pi->ip_dst.__u6_addr.__u6_addr32[0],
        pi->s_port,
        pi->d_port);
    while (cxt != NULL) {
        VEC_FILL(compare,
        cxt->s_ip.__u6_addr.__u6_addr32[0],
        cxt->d_ip.__u6_addr.__u6_addr32[0],
        cxt->s_port,
        cxt->d_port);

        // single-instruction compare -msse2
        compare.v = __builtin_ia32_pcmpeqd128(incoming.v,compare.v);
        // same thing, really. c == v iff c ^ v == 0
        //compare.v = compare.v ^ incoming.v;

        // 64-bit compare reduce
        if(!(compare.i[0] & compare.i[1])){
            //ok
            dlog("[*] Updating src connection: %lu\n",cxt->cxid);
            cxt_update_src(cxt,pi);
            pthread_mutex_unlock(&ConnEntryLock);
            return;
        }

        // compare the other direction
        VEC_FILL(compare,
        cxt->d_ip.__u6_addr.__u6_addr32[0],
        cxt->s_ip.__u6_addr.__u6_addr32[0],
        cxt->d_port,
        cxt->s_port);

        compare.v = __builtin_ia32_pcmpeqd128(incoming.v,compare.v);
        if(!(compare.i[0] & compare.i[1])){
            dlog("[*] Updating dst connection: %lu\n",cxt->cxid);
            cxt_update_dst(cxt,pi);
            pthread_mutex_unlock(&ConnEntryLock);
            return;
        }
        cxt = cxt->next;
    }
    if (cxt == NULL) {
        cxt = (connection *) connection_alloc();
        //cxt = (connection *) calloc(1, sizeof(connection));
        if (head != NULL) {
            head->prev = cxt;
        }
        cxt = cxt_new(pi);
        dlog("[*] New connection: %lu\n",cxt->cxid);
        cxt->next = head;
        bucket[hash] = cxt;
        pthread_mutex_unlock(&ConnEntryLock);
        return;
    }
    pthread_mutex_unlock(&ConnEntryLock);
    printf("[*] Error in session tracking...\n");
    exit (1);
}

#endif

int drop_counter = 0;
///// SDMBN Local Event Raisers //////////////////////////////////////////////
static void local_raise_reprocess(connection *cxt, packetinfo *pi)
{
	/*
	 * gotten = 0 => state is not moved; don't raise events and don't increment drop counter
	 * gotten = -1 => state is moved but get was called with raiseEvents=0; so don't raise events but update drop counter
	 * gotten > 0 => state is moved and get was called with raiseEvents=1; so raise events and update drop counter
	 */
    if (!(cxt->gotten))
    {
        return; 
    }
    // event needs to raise or the packet dropped
    drop_counter++;
    printf("[SIGMOVE] Drops/Events counter = %d\n", drop_counter);

    if (cxt->gotten == -1)
	{
		return;
	}
   	else
    {
		sdmbn_raise_reprocess(cxt->gotten, cxt->cxid,
				(struct pcap_pkthdr *)(pi->pheader),
				(unsigned char *)(pi->packet));
    }

    return;
}



///// SDMBN Local Perflow State Handlers /////////////////////////////////////
int local_get_perflow(PerflowKey *key, int id, int raiseEvents, SDMBNExt *ext)
{
    (void)ext;
        // MAHDI test
    INFO_PRINT("MAHDI: local_get_perflow");
    // test_serializing();
    // local_get_perflow_keys_info(10,10);

    if (NULL == key)
    { return -1; }

    int count = 0;
    int h = 0;
    for (h = 0; h < BUCKET_SIZE; h++)
    {
        pthread_mutex_lock(&ConnEntryLock);
        connection *curr = bucket[h];
        while (curr != NULL)
        {
            // Check dl_type
            if (!(key->wildcards & WILDCARD_DL_TYPE) &&
                    ntohs(curr->hw_proto) != key->dl_type)
            {
                curr = curr->next;
                continue;
            }

            // Check nw_proto
            if (!(key->wildcards & WILDCARD_NW_PROTO) &&
                    curr->proto != key->nw_proto)
            {
                curr = curr->next;
                continue;
            }

            // Check tp_src
            if (!(key->wildcards & WILDCARD_TP_SRC) &&
                !(curr->s_port == key->tp_src ||
                    (key->tp_flip && curr->d_port == key->tp_src)))
            {
                curr = curr->next;
                continue;
            }

            // Check tp_dst
            if (!(key->wildcards & WILDCARD_TP_DST) &&
                !(curr->d_port == key->tp_dst ||
                    (key->tp_flip && curr->s_port == key->tp_dst)))
            {
                curr = curr->next;
                continue;
            }

            int nw_src_mask = 0xFFFFFFFF;
            if (!(key->wildcards & WILDCARD_NW_SRC_MASK))
            { nw_src_mask = nw_src_mask << (32 - key->nw_src_mask); }

            // Check nw_src
            // ugly hack :(
            // the way we do ip4/6 is DIRTY
            if (!(key->wildcards & WILDCARD_NW_SRC) &&
                    (nw_src_mask & curr->s_ip.s6_addr32[0]) != key->nw_src)
            {
                curr = curr->next;
                continue;
            }

            int nw_dst_mask = 0xFFFFFFFF;
            if (!(key->wildcards & WILDCARD_NW_DST_MASK))
            { nw_dst_mask = nw_dst_mask << (32 - key->nw_dst_mask); }

            // Check nw_dst
            // ugly hack :(
            // the way we do ip4/6 is DIRTY
            if (!(key->wildcards & WILDCARD_NW_DST) &&
                    (nw_dst_mask & curr->d_ip.s6_addr32[0]) != key->nw_dst)
            {
                curr = curr->next;
                continue;
            }

            // Mark connection as returned with this get call 
            if (raiseEvents)
            	curr->gotten = id;
            else
            	curr->gotten = -1;

      
            // Prepare to send perflow state
            int hashkey = curr->cxid;
                     
            // Serialize conn and asset structure into a single character 
            // stream.
			struct timeval start_serialize, end_serialize;
   			gettimeofday(&start_serialize, NULL);
            
			char *state = (char *)serialize_conn_asset(curr, id); 
   			
			gettimeofday(&end_serialize, NULL);
			long sec = end_serialize.tv_sec - start_serialize.tv_sec;
			long usec = end_serialize.tv_usec - start_serialize.tv_usec;
			long total = (sec * 1000 * 1000) + usec;
			overall_pserz_time += total;
			overall_pstate_size	+= strlen(state);
			// printf("STATS: PERFLOW STATE SIZE CURRENT = %zu\n", strlen(state));
			// printf("STATS: PERFLOW STATE SIZE OVERALL = %zu\n", overall_pstate_size);
			// printf("STATS: PERFLOW: TIME TO SERIALIZE CURRENT = %ldus\n", total);
			// printf("STATS: PERFLOW: TIME TO SERIALIZE OVERALL = %ldus\n", overall_pserz_time);
            SERIALIZE_PRINT("serializing connection struct with multi flow %s",state);
 
            if (NULL == state)
            { continue; }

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
            { /* FIXME: Handle IPv6 */ }
            connkey.tp_src = curr->s_port;
            connkey.tp_dst = curr->d_port;
            connkey.dl_type = curr->hw_proto;
            connkey.nw_proto = curr->proto;
            connkey.wildcards = WILDCARD_NONE;

            // Send perflow state
            int result = sdmbn_send_perflow(id, &connkey, state, hashkey, 
                    count);
            if (result < 0)
            { }

            // Increment count
            count++;

            // Clean-up
            free(state);

            // Move on to next connection
            curr = curr->next;
        }
        pthread_mutex_unlock(&ConnEntryLock);
    }

    return count;
}

int local_put_perflow(int hashkey, PerflowKey *key, char *state)
{
    if (NULL == key || NULL == state)
    { return -1; }

    struct timeval t1,t2,t3,t4;

    connection *cxt = NULL;
    SERIALIZE_PRINT("deserializing connection struct with multi flow state \n%s", state);

	struct timeval start_deserialize, end_deserialize;
   	gettimeofday(&start_deserialize, NULL);

    gettimeofday(&t1, NULL); //serilazation time
    long t1_us=   (t1.tv_sec * 1000 * 1000) + t1.tv_usec;			
    
    // cxt = ser_parse(head_tra, "connection", state, NULL);
	
    // gettimeofday(&t2, NULL); //end of serilazation time and the begining of sending time
    // long t2_us=   (t2.tv_sec * 1000 * 1000) + t2.tv_usec;

	// gettimeofday(&end_deserialize, NULL);
	// long sec = end_deserialize.tv_sec - start_deserialize.tv_sec;
	// long usec = end_deserialize.tv_usec - start_deserialize.tv_usec;
	// long total = (sec * 1000 * 1000) + usec;
	// overall_pdeserz_time += total;
	// // printf("STATS: PERFLOW: TIME TO DESERIALIZE CURRENT = %ldus\n", total);
	// // printf("STATS: PERFLOW: TIME TO DESERIALIZE OVERALL = %ldus\n", overall_pdeserz_time);


    
    // // Clear any mark of connection being gotten
    // cxt->gotten = 0;

    // struct in6_addr ips;
    // struct in6_addr ipd;

    // int af = AF_INET; //TODO Add support for IPv6
    // connection *head = NULL;
    // uint32_t hash;

    // if (AF_INET == af)
    // {
    //     // ugly hack :(
    //     // the way we do ip4/6 is DIRTY
    //     ips.s6_addr32[0] = key->nw_src;
    //     ipd.s6_addr32[0] = key->nw_dst;
    // }
    // else
    // { return -1; }

    // // find the right connection bucket
    // if (af == AF_INET)
    // {
    //     hash = CXT_HASH4(IP4ADDR(&ips), IP4ADDR(&ipd), key->tp_src,  key->tp_dst, key->nw_proto);
    // }
    // /*else if (af == AF_INET6) 
    // { hash = CXT_HASH6(ip_src,ip_dst,src_port,dst_port,pi->proto); }*/
    // else
    // { return -1; }

    // pthread_mutex_lock(&ConnEntryLock);
    // head = bucket[hash];

    // // allocating a new connection ID
    // // TODO add locks
    // cxtrackerid++;
    // cxt->cxid = cxtrackerid;

    // // Add to linked list
    // cxt->prev = NULL;
    // if (head != NULL)
    // {
    //     head->prev = cxt;
    //     cxt->next = head;
    // }
    // else
    // { cxt->next = NULL; }
    // bucket[hash] = cxt;
    // pthread_mutex_unlock(&ConnEntryLock);

    // // If asset structure is present push it into the asset list.
    // if (cxt->c_asset || cxt->s_asset)
    // {
    //     SERIALIZE_PRINT("Asset structure is present. Putting it");
    //     put_asset_per_sip(key->nw_src, cxt->c_asset, cxt);     
    //     put_asset_per_sip(key->nw_dst, cxt->s_asset, cxt);
    //     cxt->c_asset = NULL; 
    //     cxt->s_asset = NULL; // Let this get updated in the lookup
    //                          // so that ref is incremented properly. 
    // }

    // gettimeofday(&t3, NULL); 
    // long t3_us=   (t3.tv_sec * 1000 * 1000) + t3.tv_usec;

    // printf("\nSTATE_TIMES: PUT (t1,t2,t3): %ld, %ld, %ld\n",t1_us,t2_us,t3_us);
    return 1;
}

int local_del_perflow(PerflowKey *key, int id)
{
    INFO_PRINT("Deleting Perflow State");
    if (NULL == key)
    { return -1; }

    int count = 0;
    int h = 0;
    for (h = 0; h < BUCKET_SIZE; h++)
    {
        pthread_mutex_lock(&ConnEntryLock);
        connection *curr = bucket[h];
        while (curr != NULL)
        {
            // Check dl_type
            if (!(key->wildcards & WILDCARD_DL_TYPE) &&
                    ntohs(curr->hw_proto) != key->dl_type)
            {
                curr = curr->next;
                continue;
            }

            // Check nw_proto
            if (!(key->wildcards & WILDCARD_NW_PROTO) &&
                    curr->proto != key->nw_proto)
            {
                curr = curr->next;
                continue;
            }

            // Check tp_src
            if (!(key->wildcards & WILDCARD_TP_SRC) &&
                    curr->s_port != key->tp_src && curr->d_port != key->tp_src)
            {
                curr = curr->next;
                continue;
            }

            // Check nw_src
            // ugly hack :(
            // the way we do ip4/6 is DIRTY
            if (!(key->wildcards & WILDCARD_NW_SRC) &&
                    curr->s_ip.s6_addr32[0] != key->nw_src)
            {
                curr = curr->next;
                continue;
            }

            // Check nw_dst
            // ugly hack :(
            // the way we do ip4/6 is DIRTY
            if (!(key->wildcards & WILDCARD_NW_DST) &&
                    curr->d_ip.s6_addr32[0] != key->nw_dst)
            {
                curr = curr->next;
                continue;
            }

            // Mark connection as returned with this get call
            curr->gotten = id;

            int hashkey = curr->cxid;
            char *state = NULL;
            

            // Increment count
            count++;


            // TODO: Delete state the right way
            // HACK: DELETE THE CONNECTION WE SENT
            if (curr->prev)
            { curr->prev->next = curr->next; }
            else
            { bucket[h]=curr->next; }

            if (curr->next)
            { curr->next->prev = curr->prev; }

            connection *delete = curr;
            
            // Move on to next connection
            curr = curr->next;
            
            // TODO: Delete state the right way
            // HACK: DELETE THE CONNECTION WE SENT
            del_connection(delete, &bucket[h]);
        }
        pthread_mutex_unlock(&ConnEntryLock);
    }

    return count;
}

int local_del_multiflow(PerflowKey *key, int id, int force)
{
    // If key is NULL attempt to delete all multiflows
    //INFO_PRINT("Deleting Multi Flow States");
    if (NULL == key)
    { return del_all_multiflows(); }

    // Key is present
    // Search for the assetd pertaining to the key
    int count = 0;
    int h = 0;
    for (h = 0; h < BUCKET_SIZE; h++)
    {
        pthread_mutex_lock(&ConnEntryLock);
        connection *curr = bucket[h];
        while (curr != NULL)
        {
            // Check dl_type
            if (!(key->wildcards & WILDCARD_DL_TYPE) &&
                    ntohs(curr->hw_proto) != key->dl_type)
            {
                curr = curr->next;
                continue;
            }

            // Check nw_proto
            if (!(key->wildcards & WILDCARD_NW_PROTO) &&
                    curr->proto != key->nw_proto)
            {
                curr = curr->next;
                continue;
            }

            // Check tp_src
            if (!(key->wildcards & WILDCARD_TP_SRC) &&
                    curr->s_port != key->tp_src && curr->d_port!=key->tp_src)
            {
                curr = curr->next;
                continue;
            }

            // Check nw_src
            // ugly hack :(
            // the way we do ip4/6 is DIRTY
            if (!(key->wildcards & WILDCARD_NW_SRC) &&
                    curr->s_ip.s6_addr32[0] != key->nw_src)
            {
                curr = curr->next;
                continue;
            }

            // Check nw_dst
            // ugly hack :(
            // the way we do ip4/6 is DIRTY
            if (!(key->wildcards & WILDCARD_NW_DST) &&
                    curr->d_ip.s6_addr32[0] != key->nw_dst)
            {
                curr = curr->next;
                continue;
            }

            // Mark connection as returned with this get call 
            curr->gotten = id;

            int hashkey = curr->cxid;
            char *state = NULL;

            // Del asset and Increment count
            count += find_del_asset(curr->c_asset);
            count += find_del_asset(curr->s_asset);

            // Move on to next connection
            curr = curr->next;

        }
        pthread_mutex_unlock(&ConnEntryLock);
    }

    return count;
}









// search for a connection by key, then copy the connection to the bucket_tmp
// MAHDI: this function for testing only, it should be improved
int serialize_connection_by_key(PerflowKey *key, int id)
{
    struct timeval start_serialize, end_serialize;
    gettimeofday(&start_serialize, NULL);
    int states_found_count=0;
    if (NULL == key)
    {
        return -1;
    }

    int count = 0;
    int h = 0;
    for (h = 0; h < BUCKET_SIZE; h++)
    {
        pthread_mutex_lock(&ConnEntryLock);
        connection *curr = bucket[h];
        while (curr != NULL)
        {
            // add_state_csv3("\n[serialize_connection_by_key: begining]");

            // Check dl_type
            if (!(key->wildcards & WILDCARD_DL_TYPE) &&
                ntohs(curr->hw_proto) != key->dl_type)
            {
                curr = curr->next;
                continue;
            }

            // Check nw_proto
            if (!(key->wildcards & WILDCARD_NW_PROTO) &&
                curr->proto != key->nw_proto)
            {
                curr = curr->next;
                continue;
            }

            // Check tp_src
            if (!(key->wildcards & WILDCARD_TP_SRC) &&
                !(curr->s_port == key->tp_src ||
                  (key->tp_flip && curr->d_port == key->tp_src)))
            {
                curr = curr->next;
                continue;
            }

            // Check tp_dst
            if (!(key->wildcards & WILDCARD_TP_DST) &&
                !(curr->d_port == key->tp_dst ||
                  (key->tp_flip && curr->s_port == key->tp_dst)))
            {
                curr = curr->next;
                continue;
            }

            int nw_src_mask = 0xFFFFFFFF;
            if (!(key->wildcards & WILDCARD_NW_SRC_MASK))
            {
                nw_src_mask = nw_src_mask << (32 - key->nw_src_mask);
            }

            // Check nw_src
            // ugly hack :(
            // the way we do ip4/6 is DIRTY
            if (!(key->wildcards & WILDCARD_NW_SRC) &&
                (nw_src_mask & curr->s_ip.s6_addr32[0]) != key->nw_src)
            {
                curr = curr->next;
                continue;
            }

            int nw_dst_mask = 0xFFFFFFFF;
            if (!(key->wildcards & WILDCARD_NW_DST_MASK))
            {
                nw_dst_mask = nw_dst_mask << (32 - key->nw_dst_mask);
            }

            // Check nw_dst
            // ugly hack :(
            // the way we do ip4/6 is DIRTY
            if (!(key->wildcards & WILDCARD_NW_DST) &&
                (nw_dst_mask & curr->d_ip.s6_addr32[0]) != key->nw_dst)
            {
                curr = curr->next;
                continue;
            }

            // Serialize conn and asset structure into a single character
            // stream.

            char *state = (char *)serialize_conn_asset(curr, id);
            states_found_count++;
            // add_state_csv3("\n[serialize_connection_by_key: state is found and serlized]");

            // add_state_csv3(state);

            SERIALIZE_PRINT("serializing connection struct with multi flow %s", state);

            if (NULL == state)
            {
                continue;
            }

            // Clean-up
            free(state);

            // Move on to next connection
            curr = curr->next;
        }
        pthread_mutex_unlock(&ConnEntryLock);
    }
    gettimeofday(&end_serialize, NULL);
    long sec = end_serialize.tv_sec - start_serialize.tv_sec;
    long usec = end_serialize.tv_usec - start_serialize.tv_usec;
    long total = (sec * 1000 * 1000) + usec;
    if(states_found_count==0){
        total =0;
    }
    return total;
}




// // search for a connection by key, then copy the connection to the bucket_tmp
// // MAHDI: this function for testing only, it should be improved
// int serialize_tmp_bucket( int id)
// {
//     struct timeval start_serialize, end_serialize;
//     gettimeofday(&start_serialize, NULL);
//     int states_found_count=0;

//     int count = 0;
//     int h = 0;
//     for (h = 0; h < 1; h++)
//     {
//         // pthread_mutex_lock(&ConnEntryLock);
//         connection *curr = bucket_tmp[h];
//         while (curr != NULL)
//         {
//             char *state = (char *)serialize_conn_asset(curr, id);
//             states_found_count++;

//             SERIALIZE_PRINT("serializing connection struct with multi flow %s", state);

//             if (NULL == state)
//             {
//                 continue;
//             }

//             // Clean-up
//             free(state);

//             // Move on to next connection
//             curr = curr->next;
//         }
//         // pthread_mutex_unlock(&ConnEntryLock);
//     }
//     gettimeofday(&end_serialize, NULL);
//     long sec = end_serialize.tv_sec - start_serialize.tv_sec;
//     long usec = end_serialize.tv_usec - start_serialize.tv_usec;
//     long total = (sec * 1000 * 1000) + usec;
//     if(states_found_count==0){
//         total =0;
//     }
//     return total;
// }


// long serialize_tmp_bucket00()
// {
//     struct timeval start_serialize, end_serialize;
//     gettimeofday(&start_serialize, NULL);

//     pthread_mutex_lock(&ConnEntryLock);
//     connection *curr = bucket_tmp[0];
//     char *state = (char *)serialize_conn_asset(curr, 1);
//     // add_state_csv3("[serialize_tmp_bucket]");
//     // add_state_csv3(state);
//     pthread_mutex_unlock(&ConnEntryLock);
//     free(state);

//     gettimeofday(&end_serialize, NULL);
//     long sec = end_serialize.tv_sec - start_serialize.tv_sec;
//     long usec = end_serialize.tv_usec - start_serialize.tv_usec;
//     long total = (sec * 1000 * 1000) + usec;
//     return total;
// }
// #include <stdlib.h>

// int get_random_number()
// {
//     int random_number = rand() % BUCKET_SIZE;
//     return random_number;
// }

// connection *get_random_connection_key(int rand)
// {
//     // we used this loop to seaech for the first item it found after the random posistion in the hash table
//     // pthread_mutex_lock(&ConnEntryLock);
    
//     for (int h = rand; h < BUCKET_SIZE; h++)
//     {
//         connection *curr = bucket[h];
//         if (curr != NULL)
//         {
//             add_state_csv3("[RANDOM KEY: FOUND]");
//             return curr;
//         }
//     }
// //  pthread_mutex_unlock(&ConnEntryLock);
//         add_state_csv3("[RANDOM KEY: NOT FOUND]");

//     return NULL;
// }

// PerflowKey get_connection_key(connection *curr)
// {

//     // Construct key
//     PerflowKey key;
//     key.wildcards = WILDCARD_ALL;
//     if (AF_INET == curr->af)
//     {
//         key.nw_src = curr->s_ip.s6_addr32[0];
//         key.nw_src_mask = 32;
//         key.nw_dst = curr->d_ip.s6_addr32[0];
//         key.nw_dst_mask = 32;
//     }
//     // else
//     // { /* FIXME: Handle IPv6 */
//     // }

//     key.nw_proto = curr->proto;


//     key.dl_type = curr->hw_proto;
//     // key.wildcards &= ~WILDCARD_DL_TYPE;

//     key.wildcards &= ~(WILDCARD_NW_SRC | WILDCARD_NW_DST | WILDCARD_NW_PROTO);
//     key.tp_src = curr->s_port;
//     key.tp_dst = curr->d_port;
//     key.wildcards &= ~(WILDCARD_TP_SRC | WILDCARD_TP_DST);
    
//     // key.wildcards = WILDCARD_NONE;
//     // key.wildcards = WILDCARD_ALL;

//     return key;
    
// }

// static char csv_content3[10000000] = "state-index-random,tmp_buffer-serialize,orignal_buffer-serialize\n";
// static char csv_content_states[10000000] = "";
// void add_result_csv3(long rand ,long start, long end)
// {
//     char csv_line[50];
//     sprintf(csv_line, "%ld,%ld,%ld\n",rand, start, end);
//     // print(csv_line);
//     // // Concatenate the timestamp to the timestamps variable
//     strcat(csv_content3, csv_line);
// }
// void add_state_csv3(char *state)
// {
//     // char csv_line[50];
//     // sprintf(csv_line, "%ld,%ld\n", start, end);
//     // print(csv_line);
//     // // Concatenate the timestamp to the timestamps variable
//     strcat(csv_content_states, state);
// }
// void test_serializing()
// {
//     srand(time(NULL));

//     // add_result_csv3(0, 0,0);

//     for (int a = 0; a < 20; a++)
//     {
//         int rand = get_random_number();
//         connection *conn = get_random_connection_key(rand);

//         // If not connection found try one more time
//         if (conn == NULL)
//         {
//             int rand = get_random_number();
//             connection *conn = get_random_connection_key(rand);
//         }
//         PerflowKey key = get_connection_key(conn);
//         bucket_tmp[0] = conn;

//         long serialize_time =serialize_connection_by_key(&key,200);
//         long serialize_tmp_time = serialize_tmp_bucket(200);

//         //  add_result_csv3(serialize_tmp_time,serialize_time);
//         add_result_csv3(rand,serialize_tmp_time, serialize_time);


//     }
//     write_results_csv(csv_content3, "selializing_times");
//     // write_results_csv(csv_content_states, "selializing_states");
// }
// //**MAHDI: END serialize exp




///MAHDI: PROC: implement the new workflow
//PROC: this function will return the keys (PerflowKey) for current flows connections
int local_get_perflow_keys_info(int id,int items_count)
{
        // MAHDI test
    printf("\nMAHDI:PROC: cxt.c -> local_get_perflow_keys_info\n");

  

    int count = 0;
    int h = 0;
    PerflowKey selected_keys[BUCKET_SIZE];

    for (h = 0; h < BUCKET_SIZE; h++)
    {
        pthread_mutex_lock(&ConnEntryLock);
        connection *curr = bucket[h];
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
            { /* FIXME: Handle IPv6 */ }
            connkey.tp_src = curr->s_port;
            connkey.tp_dst = curr->d_port;
            connkey.dl_type = curr->hw_proto;
            connkey.nw_proto = curr->proto;
            connkey.wildcards = WILDCARD_NONE;

            // 1. serilize the key
            // 2. add the serilization resutts in an array
            if(count >= items_count && items_count!=0){
               break;
            }else{
                selected_keys[count]=connkey;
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
    //3. send the array of keys to the controller
    if(items_count==0){
        items_count=count;
    }
    send_COMMAND_GET_FLOWS_INFO_ack(id, selected_keys, items_count);

    return count;
}



// int local_prepare_flows_for_transfer(PerflowKey *key, int id, int items_count)
// {
//         // MAHDI test
//     printf("\nPROC:MAHDI: local_prepare_flows_for_transfer, required items count=%d\n",items_count);
// // return 0;

//     //TODO: PROC: reset the bucket_tmp to make it empty
//     if (NULL == key)
//     { return -1; }

//     int count = 0;
//     int h = 0;
//     for (h = 0; h < BUCKET_SIZE; h++)
//     {
//         // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- for \n");

//         pthread_mutex_lock(&ConnEntryLock);
//         connection *curr = bucket[h];
//         while (curr != NULL)
//         {
//             // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- WHILE \n");

//             if(count >= items_count && items_count!=0){
//             //    printf("\nPROC:MAHDI:  -- reached items_count limit, stop the loop \n");
//                break;
//             }
//             // Check dl_type
//             if (!(key->wildcards & WILDCARD_DL_TYPE) &&
//                     ntohs(curr->hw_proto) != key->dl_type)
//             {
//             // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 0 \n");

//                 curr = curr->next;
//                 continue;
//             }
//             // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 1 \n");

//             // Check nw_proto
//             if (!(key->wildcards & WILDCARD_NW_PROTO) &&
//                     curr->proto != key->nw_proto)
//             {
//                 curr = curr->next;
//                 continue;
//             }
//             // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 2 \n");

//             // Check tp_src
//             if (!(key->wildcards & WILDCARD_TP_SRC) &&
//                 !(curr->s_port == key->tp_src ||
//                     (key->tp_flip && curr->d_port == key->tp_src)))
//             {
//                 curr = curr->next;
//                 continue;
//             }
//             // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 3 \n");

//             // Check tp_dst
//             if (!(key->wildcards & WILDCARD_TP_DST) &&
//                 !(curr->d_port == key->tp_dst ||
//                     (key->tp_flip && curr->s_port == key->tp_dst)))
//             {
//                 curr = curr->next;
//                 continue;
//             }
//             // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 4 \n");

//             int nw_src_mask = 0xFFFFFFFF;
//             if (!(key->wildcards & WILDCARD_NW_SRC_MASK))
//             { nw_src_mask = nw_src_mask << (32 - key->nw_src_mask); }
//             // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 5 \n");

//             // Check nw_src
//             // ugly hack :(
//             // the way we do ip4/6 is DIRTY
//             if (!(key->wildcards & WILDCARD_NW_SRC) &&
//                     (nw_src_mask & curr->s_ip.s6_addr32[0]) != key->nw_src)
//             {
//                 curr = curr->next;
//                 continue;
//             }
//             // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 6 \n");

//             int nw_dst_mask = 0xFFFFFFFF;
//             if (!(key->wildcards & WILDCARD_NW_DST_MASK))
//             { nw_dst_mask = nw_dst_mask << (32 - key->nw_dst_mask); }
//             // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 7 \n");

//             // Check nw_dst
//             // ugly hack :(
//             // the way we do ip4/6 is DIRTY
//             if (!(key->wildcards & WILDCARD_NW_DST) &&
//                     (nw_dst_mask & curr->d_ip.s6_addr32[0]) != key->nw_dst)
//             {
//                 curr = curr->next;
//                 continue;
//             }
//             // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 8\n");

//             // Add the current state to the tmp bucket            
//             bucket_tmp[count] = curr;       
//             printf("\n state added to bucket_tmp, count=%d \n",count);

//             // Increment count
//             count++;

//             // Move on to next connection
//             curr = curr->next;
//         }
//         pthread_mutex_unlock(&ConnEntryLock);
//     }
//     printf("\n PROC: finish preparing states for transfer, prepared count=%d \n",count);
//     return count;
// }
char* joinString(char* s1, char* s2) {
 size_t len = strlen(s1) + strlen(s2) + 1;
 char *s = calloc(len, sizeof(char));
 if (s == NULL) {
     return NULL;
 }
 strcat(s, s1);
 strcat(s, s2);
 return s;
}
char **batches = NULL;

int local_prepare_flows_for_transfer(PerflowKey *key, int id, int items_count)
{
        // MAHDI test
    printf("\nPROC:MAHDI: local_prepare_flows_for_transfer, required items count=%d\n",items_count);
// return 0;
    batches = malloc(sizeof(char) * 10000000);
    if (batches == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    int numBatches = 0;

    char *currentBatch = NULL;
    int batchSize = 0;
    int currentBatchSize = 0;
    int statesCountInBatch=0;
    char* state_msg_string=NULL;
    //TODO: PROC: reset the bucket_tmp to make it empty
    if (NULL == key)
    { return -1; }

    int count = 0;
    int h = 0;
    for (h = 0; h < BUCKET_SIZE; h++)
    {
        // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- for \n");

        // pthread_mutex_lock(&ConnEntryLock);
        connection *curr = bucket[h];
        while (curr != NULL)
        {
            // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- WHILE \n");

            if(count >= items_count && items_count!=0){
            //    printf("\nPROC:MAHDI:  -- reached items_count limit, stop the loop \n");
               break;
            }
            // Check dl_type
            if (!(key->wildcards & WILDCARD_DL_TYPE) &&
                    ntohs(curr->hw_proto) != key->dl_type)
            {
            // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 0 \n");

                curr = curr->next;
                continue;
            }
            // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 1 \n");

            // Check nw_proto
            if (!(key->wildcards & WILDCARD_NW_PROTO) &&
                    curr->proto != key->nw_proto)
            {
                curr = curr->next;
                continue;
            }
            // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 2 \n");

            // Check tp_src
            if (!(key->wildcards & WILDCARD_TP_SRC) &&
                !(curr->s_port == key->tp_src ||
                    (key->tp_flip && curr->d_port == key->tp_src)))
            {
                curr = curr->next;
                continue;
            }
            // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 3 \n");

            // Check tp_dst
            if (!(key->wildcards & WILDCARD_TP_DST) &&
                !(curr->d_port == key->tp_dst ||
                    (key->tp_flip && curr->s_port == key->tp_dst)))
            {
                curr = curr->next;
                continue;
            }
            // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 4 \n");

            int nw_src_mask = 0xFFFFFFFF;
            if (!(key->wildcards & WILDCARD_NW_SRC_MASK))
            { nw_src_mask = nw_src_mask << (32 - key->nw_src_mask); }
            // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 5 \n");

            // Check nw_src
            // ugly hack :(
            // the way we do ip4/6 is DIRTY
            if (!(key->wildcards & WILDCARD_NW_SRC) &&
                    (nw_src_mask & curr->s_ip.s6_addr32[0]) != key->nw_src)
            {
                curr = curr->next;
                continue;
            }
            // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 6 \n");

            int nw_dst_mask = 0xFFFFFFFF;
            if (!(key->wildcards & WILDCARD_NW_DST_MASK))
            { nw_dst_mask = nw_dst_mask << (32 - key->nw_dst_mask); }
            // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 7 \n");

            // Check nw_dst
            // ugly hack :(
            // the way we do ip4/6 is DIRTY
            if (!(key->wildcards & WILDCARD_NW_DST) &&
                    (nw_dst_mask & curr->d_ip.s6_addr32[0]) != key->nw_dst)
            {
                curr = curr->next;
                continue;
            }
            // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 8\n");
            // printf("\n tt8\n");

            // Add the current state to the tmp bucket 
            PreparedState preparedState ;
			// char *state = (char *)serialize_conn_asset(curr, id);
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
            { /* FIXME: Handle IPv6 */ }
            connkey.tp_src = curr->s_port;
            connkey.tp_dst = curr->d_port;
            connkey.dl_type = curr->hw_proto;
            connkey.nw_proto = curr->proto;
            connkey.wildcards = WILDCARD_NONE;

            int hashkey = curr->cxid;


            // printf("\n tt2\n");

            preparedState.state=(char *)serialize_conn_asset(curr, id);
            // printf("\n tt24\n");

            preparedState.connkey=&connkey;
            preparedState.hashkey=hashkey;
            preparedState.seq=count;
            bucket_tmp[count] = preparedState;                   

            // printf("\n tt0\n");
            /// save the json string
            state_msg_string = PreparedState_to_string(id, preparedState.connkey, preparedState.state, preparedState.hashkey, preparedState.seq);
            int state_size=strlen(state_msg_string);
            if (state_msg_string != NULL )
            { 
                currentBatchSize = batchSize + state_size + 1; 
     
                if (currentBatchSize > MAX_BATCH_SIZE || batchSize == 0) {                 
                    // Start a new batch
                    printf("\n- t-0 creating new batch, count=%d\n",numBatches);
                    int b_size=MAX_BATCH_SIZE;
                    if(state_size >= MAX_BATCH_SIZE){
                        b_size=state_size;
                        printf("\n state size is bigger than MAX_BATCH_SIZE, state size= %d\n",state_size);
                    }
                    currentBatch = malloc(sizeof(char) * b_size + 2);
                    if (currentBatch == NULL) {
                        perror("malloc");
                        exit(EXIT_FAILURE);
                    }
                    // *currentBatch = '[';
                    *currentBatch = '\0';
                    // strcat(currentBatch, "["); 
                    batches[numBatches] = currentBatch;
                    numBatches++;
                    batchSize = 0;
                    statesCountInBatch=0;
                    // currentBatchSize = batchSize + strlen(state_msg_string) + 1; 

                }
                // Add JSON string to the current batch
                if(statesCountInBatch == 0){
                        strcat(currentBatch, "["); // end of the batch states array
                    }
                else {
                    strcat(currentBatch, ","); // Add newline
                }
                strcat(currentBatch, state_msg_string);
                statesCountInBatch++;
                batchSize = strlen(currentBatch) + 1;
                // printf("\n preparedState to string added to batch, batchSize=%d,currentBatchSize= %d\n",batchSize,currentBatchSize);
                
                // if(currentBatchSize > MAX_BATCH_SIZE){
                //         strcat(currentBatch, "]"); // end of the states batch array
                //     }
                free(state_msg_string);
                // free(currentBatch);
            }
    
            // // overall_pstate_size	+= strlen(preparedState.state);
            // overall_pstate_size	+= strlen(state_msg_string);
			// printf("STATS: PERFLOW STATE SIZE CURRENT = %zu\n", strlen(state));
			// printf("STATS: PERFLOW STATE SIZE OVERALL = %zu\n", overall_pstate_size);
            // printf("\n state added to bucket_tmp, count=%d \n",count);
            // printf("STATS: PERFLOW STATE SIZE CURRENT = %zu , MESSAGE SIZE= %zu, OVERALL MESSAGES= %zu\n", strlen(preparedState.state),strlen(state_msg_string),overall_pstate_size);
            // Increment count
            count++;
            // Move on to next connection
            curr = curr->next;
            // printf("\n Moving to the next state\n");

        }

       


        // pthread_mutex_unlock(&ConnEntryLock);
    }
     //fix json array ending
        for (int i = 0; i < numBatches; i++)
        {
            int str_len=strlen(batches[i]);
            char last_char=batches[i][str_len-1];
            // printf("\n\nLAST CHAR: %c",last_char);

            if(last_char != ']'){
                 strcat(batches[i], "]") ;  
            }
           
            // if()
        }
        
            printf("\nNumber of batches %d\n",numBatches);

            // printf("\n %s\n",batches[numBatches-2]);
            // printf("\n %s\n",batches[numBatches-1]);

        printf("\n PROC: finish preparing states for transfer, prepared count=%d \n",count);
   
    return count;
}

// This function will loop over the bucket_dry and prepare thch batches.
int local_prepare_modified_states_for_transfer( int id, int items_count)
{
        // MAHDI test
    printf("\nPROC:MAHDI: local_prepare_modified_states_for_transfer, required items count=%d\n",items_count);
// return 0;
    batches = malloc(sizeof(char) * 10000000);
    if (batches == NULL) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    int numBatches = 0;

    char *currentBatch = NULL;
    int batchSize = 0;
    int currentBatchSize = 0;
    int statesCountInBatch=0;
    char* state_msg_string=NULL;
 

    int count = 0;
    int h = 0;
    for (h = 0; h < BUCKET_SIZE; h++)
    {
        // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- for \n");

        pthread_mutex_lock(&ConnEntryLock);
        connection *curr = bucket_dry[h];
        while (curr != NULL)
        {
            // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- WHILE \n");

            if(count >= items_count && items_count!=0){
            //    printf("\nPROC:MAHDI:  -- reached items_count limit, stop the loop \n");
               break;
            }
           
            // printf("\nPROC:MAHDI: local_prepare_flows_for_transfer -- 8\n");
            // printf("\n tt8\n");

            // Add the current state to the tmp bucket 
            PreparedState preparedState ;
			// char *state = (char *)serialize_conn_asset(curr, id);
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
            { /* FIXME: Handle IPv6 */ }
            connkey.tp_src = curr->s_port;
            connkey.tp_dst = curr->d_port;
            connkey.dl_type = curr->hw_proto;
            connkey.nw_proto = curr->proto;
            connkey.wildcards = WILDCARD_NONE;

            int hashkey = curr->cxid;


            // printf("\n tt2\n");

            preparedState.state=(char *)serialize_conn_asset(curr, id);
            // printf("\n tt24\n");

            preparedState.connkey=&connkey;
            preparedState.hashkey=hashkey;
            preparedState.seq=count;
            bucket_tmp[count] = preparedState;                   

            // printf("\n tt0\n");
            /// save the json string
            state_msg_string = PreparedState_to_string(id, preparedState.connkey, preparedState.state, preparedState.hashkey, preparedState.seq);
            int state_size=strlen(state_msg_string);
            if (state_msg_string != NULL )
            { 
                currentBatchSize = batchSize + state_size + 1; 
     
                if (currentBatchSize > MAX_BATCH_SIZE || batchSize == 0) {                 
                    // Start a new batch
                    printf("\n- t-0 creating new batch, count=%d\n",numBatches);
                    int b_size=MAX_BATCH_SIZE;
                    if(state_size >= MAX_BATCH_SIZE){
                        b_size=state_size;
                        printf("\n state size is bigger than MAX_BATCH_SIZE, state size= %d\n",state_size);
                    }
                    currentBatch = malloc(sizeof(char) * b_size + 2);
                    if (currentBatch == NULL) {
                        perror("malloc");
                        exit(EXIT_FAILURE);
                    }
                    // *currentBatch = '[';
                    *currentBatch = '\0';
                    // strcat(currentBatch, "["); 
                    batches[numBatches] = currentBatch;
                    numBatches++;
                    batchSize = 0;
                    statesCountInBatch=0;
                    // currentBatchSize = batchSize + strlen(state_msg_string) + 1; 

                }
                // Add JSON string to the current batch
                if(statesCountInBatch == 0){
                        strcat(currentBatch, "["); // end of the batch states array
                    }
                else {
                    strcat(currentBatch, ","); // Add newline
                }
                strcat(currentBatch, state_msg_string);
                statesCountInBatch++;
                batchSize = strlen(currentBatch) + 1;
                // printf("\n preparedState to string added to batch, batchSize=%d,currentBatchSize= %d\n",batchSize,currentBatchSize);
                
                // if(currentBatchSize > MAX_BATCH_SIZE){
                //         strcat(currentBatch, "]"); // end of the states batch array
                //     }
                free(state_msg_string);
                // free(currentBatch);
            }
    
            // // overall_pstate_size	+= strlen(preparedState.state);
            // overall_pstate_size	+= strlen(state_msg_string);
			// printf("STATS: PERFLOW STATE SIZE CURRENT = %zu\n", strlen(state));
			// printf("STATS: PERFLOW STATE SIZE OVERALL = %zu\n", overall_pstate_size);
            // printf("\n state added to bucket_tmp, count=%d \n",count);
            // printf("STATS: PERFLOW STATE SIZE CURRENT = %zu , MESSAGE SIZE= %zu, OVERALL MESSAGES= %zu\n", strlen(preparedState.state),strlen(state_msg_string),overall_pstate_size);
            // Increment count
            count++;
            // Move on to next connection
            curr = curr->next;
            // printf("\n Moving to the next state\n");

        }

       


        pthread_mutex_unlock(&ConnEntryLock);
    }
     //fix json array ending
        for (int i = 0; i < numBatches; i++)
        {
            int str_len=strlen(batches[i]);
            char last_char=batches[i][str_len-1];
            // printf("\n\nLAST CHAR: %c",last_char);

            if(last_char != ']'){
                 strcat(batches[i], "]") ;  
            }
           
            // if()
        }
        
            printf("\nNumber of batches %d\n",numBatches);

            // printf("\n %s\n",batches[numBatches-2]);
            // printf("\n %s\n",batches[numBatches-1]);

        printf("\n PROC: finish preparing states for transfer, prepared count=%d \n",count);
   
    return count;
}


//PROC
// This function will send the states buffered in the bucket_tmp, 
//In this funciton there is no need to search for the states that matches the key since the filtering is already done during the preparing phase
// int local_send_prepared_states(int id)
// {
//         INFO_PRINT("PROC: MAHDI: local_send_prepared_states");
//         int count = 0;

        
//         struct timeval start_export, end_export;
//    		gettimeofday(&start_export, NULL);

//         pthread_mutex_lock(&ConnEntryLock);
//         connection *curr = bucket_tmp[0];
//         while (curr != NULL)
//         {
      
//             // Prepare to send perflow state
//             int hashkey = curr->cxid;
                     
//             // Serialize conn and asset structure into a single character 
//             // stream.
// 			struct timeval start_serialize, end_serialize;
//    			gettimeofday(&start_serialize, NULL);
            
// 			char *state = (char *)serialize_conn_asset(curr, id); 
   			
// 			gettimeofday(&end_serialize, NULL);
// 			long sec = end_serialize.tv_sec - start_serialize.tv_sec;
// 			long usec = end_serialize.tv_usec - start_serialize.tv_usec;
// 			long total = (sec * 1000 * 1000) + usec;
// 			overall_pserz_time += total;
// 			overall_pstate_size	+= strlen(state);
 
//             if (NULL == state)
//             { continue; }

//             // Construct key
//             PerflowKey connkey;
//             if (AF_INET == curr->af)
//             {
//                 connkey.nw_src = curr->s_ip.s6_addr32[0];
//                 connkey.nw_src_mask = 32;
//                 connkey.nw_dst = curr->d_ip.s6_addr32[0];
//                 connkey.nw_dst_mask = 32;
//             }
//             else
//             { /* FIXME: Handle IPv6 */ }
//             connkey.tp_src = curr->s_port;
//             connkey.tp_dst = curr->d_port;
//             connkey.dl_type = curr->hw_proto;
//             connkey.nw_proto = curr->proto;
//             connkey.wildcards = WILDCARD_NONE;

//             // Send perflow state
//             // int result = sdmbn_send_perflow(id, &connkey, state, hashkey, 
//             //         count);
//             // if (result < 0)
//             // { }

//             // Increment count
//             count++;

//             // Clean-up
//             free(state);

//             // Move on to next connection            
//             curr = bucket_tmp[count];
//         }
//         pthread_mutex_unlock(&ConnEntryLock);
//         printf("\n PROC: finished Sending the prepared states, count=%d \n",count);
		
        
//         gettimeofday(&end_export, NULL);
// 		long sec = end_export.tv_sec - start_export.tv_sec;
// 		long usec = end_export.tv_usec - start_export.tv_usec;
// 		long total_export_time = (sec * 1000 * 1000) + usec;
//       long difference= total_export_time- overall_pserz_time;
//         printf("STATS: TIME TO SERIALIZE OVERALL = %ldus , TIME EXPORT = %ldus, difference= %ldus\n", overall_pserz_time,total_export_time,difference);

//     return count;
// }

// int pkt_count=0;
static char csv_content2[10000000] = "";
// struct timeval first_pkt_time;
// bool pkt_processing_statestic_saved=false;
void add_timestamps_csv(long t0,long t1,long t2,long t3,long t4,long t5){
    char csv_line[100];
    sprintf(csv_line, "%ld,%ld,%ld,%ld,%ld,%ld\n",t0,t1,t2,t3,t4,t5);
    // print(csv_line);
        // // Concatenate the timestamp to the timestamps variable
    strcat(csv_content2, csv_line); 
}



// int local_send_prepared_states(int id)
// {
  
//     struct timeval t1,t2,t3,t4,finish_time,start_time;
//             gettimeofday(&start_time, NULL); //serilazation time
//             long start_time_us=   (start_time.tv_sec * 1000 * 1000) + start_time.tv_usec;
        
    
//         INFO_PRINT("PROC: MAHDI: local_send_prepared_states");
//         int count = 0;

//         pthread_mutex_lock(&ConnEntryLock);
//         PreparedState curr_prepared_state = bucket_tmp[0];
//         while (curr_prepared_state.state != NULL)
//         {   

//             gettimeofday(&t1, NULL); //serilazation time
//             long t1_us=   (t1.tv_sec * 1000 * 1000) + t1.tv_usec;

//             gettimeofday(&t2, NULL); //end of serilazation time and the begining of sending time
//             long t2_us=   (t2.tv_sec * 1000 * 1000) + t2.tv_usec;

//             // Send perflow state
//             int result = sdmbn_send_perflow(id, curr_prepared_state.connkey, curr_prepared_state.state, curr_prepared_state.hashkey, curr_prepared_state.seq);
//             if (result < 0)
//             { }
//             gettimeofday(&t3, NULL); 
//             long t3_us=   (t3.tv_sec * 1000 * 1000) + t3.tv_usec;

//             // Increment count
//             count++;

//             // Move on to next connection            
//             curr_prepared_state = bucket_tmp[count];
//             gettimeofday(&t4, NULL); 
//             long t4_us=   (t4.tv_sec * 1000 * 1000) + t4.tv_usec;

//             // add_timestamps_csv(t0_us,t1_us,t2_us,t3_us,t4_us,0);
//             printf("\nSTATE_TIMES: SEND state:%d, times (t1,t2,t3,t4): %ld, %ld, %ld, %ld\n",count,t1_us,t2_us,t3_us,t4_us);


//         }
//         pthread_mutex_unlock(&ConnEntryLock);

//         gettimeofday(&finish_time, NULL); 
//         long finish_time_us=   (finish_time.tv_sec * 1000 * 1000) + finish_time.tv_usec;
//         long duration=finish_time_us - start_time_us;
//         printf("\n PROC: finished Sending the prepared states, count=%d, start time=%ld , end time=%ld , duration=%d \n",count,start_time_us,finish_time_us,duration);
		
//         // gettimeofday(&t5, NULL); 
//         // long t5_us=   (t5.tv_sec * 1000 * 1000) + t5.tv_usec;
//         // add_timestamps_csv(t0_us,0,0,0,0,t5_us);
            
//         // printf("\n ---  ---- \n saving the state_processing_components_timestamp csv file \n");
//         // write_results_csv(csv_content2,"send_state_time_components");


         
// 		//  long sec = t1.tv_sec - t1.tv_sec;
// 		//  long usec = t1.tv_usec - t1.tv_usec;
// 		//  long total_export_time = (sec * 1000 * 1000) + usec;
//         // long difference= total_export_time- overall_pserz_time;
//         // printf("STATS: TIME TO SERIALIZE OVERALL = %ldus , TIME EXPORT = %ldus, difference= %ldus\n", overall_pserz_time,total_export_time,difference);

//     return count;
// }

int do_send_prepared_states(){
        struct timeval t1,t2,t3,t4,finish_time,start_time;
        gettimeofday(&start_time, NULL); //serilazation time
        long start_time_us=   (start_time.tv_sec * 1000 * 1000) + start_time.tv_usec;
        
        int count = 0;
        pthread_mutex_lock(&ConnEntryLock);
        char* curr_prepared_state = batches[0];
        while (curr_prepared_state != NULL)
        {   

            gettimeofday(&t1, NULL); //serilazation time
            long t1_us=   (t1.tv_sec * 1000 * 1000) + t1.tv_usec;

            gettimeofday(&t2, NULL); //end of serilazation time and the begining of sending time
            long t2_us=   (t2.tv_sec * 1000 * 1000) + t2.tv_usec;

            // printf("\nsendig batch:\n%s\n\n",curr_prepared_state);
            // Send perflow state
            int result = sdmbn_send_perflow_batch(curr_prepared_state);
            if (result < 0)
            { }
            gettimeofday(&t3, NULL); 
            long t3_us=   (t3.tv_sec * 1000 * 1000) + t3.tv_usec;

            // Increment count
            count++;

            // Move on to next connection            
            curr_prepared_state = batches[count];
            gettimeofday(&t4, NULL); 
            long t4_us=   (t4.tv_sec * 1000 * 1000) + t4.tv_usec;

            // add_timestamps_csv(t0_us,t1_us,t2_us,t3_us,t4_us,0);
            printf("\nSTATE_TIMES: SEND state:%d, times (t1,t2,t3,t4): %ld, %ld, %ld, %ld\n",count,t1_us,t2_us,t3_us,t4_us);


        }
        pthread_mutex_unlock(&ConnEntryLock);

        gettimeofday(&finish_time, NULL); 
        long finish_time_us= (finish_time.tv_sec * 1000 * 1000) + finish_time.tv_usec;
        long duration=finish_time_us - start_time_us;
        printf("\n PROC: finished Sending the prepared states batches, count=%d, start time=%ld , end time=%ld , duration=%ld \n",count,start_time_us,finish_time_us,duration);
		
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
}
int modified_states_count=0;

int local_send_prepared_states(int id)
{
    struct timeval phase_1_start,phase_1_end,phase_2_start,phase_2_end;
        
    gettimeofday(&phase_1_start, NULL); 
    long phase_1_start_us=   (phase_1_start.tv_sec * 1000 * 1000) + phase_1_start.tv_usec;
        
    printf("PROC: MAHDI: local_send_prepared_states");
    int count=  do_send_prepared_states();
    printf("PROC: MAHDI: local_send_prepared_states phase-1 FINISH, batch count=%d\n ",count);
    gettimeofday(&phase_1_end, NULL); 
    long phase_1_end_us=   (phase_1_end.tv_sec * 1000 * 1000) + phase_1_end.tv_usec;


    gettimeofday(&phase_2_start, NULL); 
    long phase_2_start_us=   (phase_2_start.tv_sec * 1000 * 1000) + phase_2_start.tv_usec;
    int count2=0;
    if(modified_states_count>0){
        printf("PROC: MAHDI: local_send_prepared_states phase-2 START ");

        printf("\nPROC: MAHDI: found modified states, count=%d\n",modified_states_count);
        local_prepare_modified_states_for_transfer(id,modified_states_count);
        printf("\nPROC: MAHDI: finish preparing modified states, batches count=%d\n",count2);

        count2=  do_send_prepared_states();
        printf("\nPROC: MAHDI: finish sending modified states, count=%d\n",count2);
        printf("PROC: MAHDI: local_send_prepared_states phase-2 FINISH ");

    }else{
        printf("\nPROC: MAHDI: no state modified during the preparation  phase , count=%d\n ",modified_states_count);
    }
    gettimeofday(&phase_2_end, NULL); 
    long phase_2_end_us=   (phase_2_end.tv_sec * 1000 * 1000) + phase_2_end.tv_usec;

    printf("\n Phase-1 batch count=%d , Phase-2 batch count=%d ,STATE_TIMES: SEND batches, phase_1_start_us: %ld, phase_1_end_us: %ld, phase_2_start_us: %ld, phase_2_end_us: %ld\n",count,count2,phase_1_start_us,phase_1_end_us,phase_2_start_us,phase_2_end_us);


    return count+count2;
}

// This function will check if the state is modified after the preparation phase finished
// which is usefull to know which states need to be serialized and send again during the 
// state sending phase
int local_track_prepared_states(uint32_t hash){
    printf("\n ** local_track_prepared_states %d \n",hash);
            // pthread_mutex_lock(&ConnEntryLock);
    connection *curr = bucket_dry[hash];
    
    if(curr == NULL){
       bucket_dry[hash]=bucket[hash]; 
       modified_states_count++;
        printf("\n ** state is modified, NEW tracked states count=%d , hash=%d\n",modified_states_count,hash);
    }
    // else{
    //     printf("\n ** state is modified, ALREADY tracked states\n");
    // }

    return 0;
}
