#include "wifi_utils.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include <stdint.h>
#include "lwip/udp.h"
#include "lwip/pbuf.h"
#include "lwip/ip_addr.h"
#include "hardware/watchdog.h"
#include "lwip/tcp.h"
#include "pico/util/queue.h"
#include "flash_utils.h"
#include "planta.h"
#include "pico/flash.h"
#include "pico/multicore.h"
#include <string.h>

typedef struct {
    char payload[128];
} net_msg_t;


int init_status = -1;
static volatile bool should_reset = false;
static volatile bool credentials_received = false;
static char received_ssid[64];
static char received_pswd[64];
static login_packet credentials;
static queue_t net_to_work_queue;
static queue_t work_to_net_queue;
static struct tcp_pcb *volatile active_client = NULL;


//Clear credentials and reboot
void board_should_reset()
{
    if(should_reset)
    {
        printf("[INFO]wifi_utils: Clearing credentials...\r\n");
        clear_nfdt_safe();
        printf("[INFO]wifi_utils: Main core initiated reset...\r\n");
        sleep_ms(200);
        watchdog_reboot(0,0,0);
    }
}



// Wait for only one packet respecting "ssid|pswd" template then stop
/** 
*@note This is a callback function. 
*@param arg used by cyw43_arch tcp functions.
*@param tpcb transport packet control block. a buffer for the unpacket tcp packet
*@param p packet buffer. here the packet is meant to be stored
*@param err error stack. the cyw43 api uses this variable to announce if an error has occured
*@returns error code
*/
static err_t on_ap_tcp_recv(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err)
{
    //Check if buffer valid
    if (p == NULL)
    {
        tcp_close(tpcb);
        return ERR_OK;
    }

    //Check if we got no errors from cyw43
    if (err != ERR_OK)
    {
        pbuf_free(p);
        return err;
    }

    char buf[130];
    uint16_t len = p->tot_len < (sizeof(buf) - 1) ? p->tot_len : (sizeof(buf) - 1); // Small check to pick the length of the buffer
    pbuf_copy_partial(p, buf, len, 0);
    buf[len] = '\0';


    tcp_recved(tpcb, p->tot_len); // Tell how much we've read so the buffer could empty itself and wait for new data
    pbuf_free(p);

    //Identify end of buf
    char *newline = strpbrk(buf, "\r\n");
    if (newline != NULL)
    {
        *newline = '\0';
    }
    
    printf("[DEBUG] AP TCP recv (%u bytes): [%s]\r\n", len, buf);
    //Identify credentials
    char *sep = strchr(buf, '|');
    if (sep != NULL)
    {
        *sep = '\0';
        strncpy(received_ssid, buf, sizeof(received_ssid) - 1);
        received_ssid[sizeof(received_ssid) - 1] = '\0';

        strncpy(received_pswd, sep + 1, sizeof(received_pswd) - 1);
        received_pswd[sizeof(received_pswd) - 1] = '\0';

        const char *ack = "OK\n";
        tcp_write(tpcb, ack, strlen(ack), TCP_WRITE_FLAG_COPY);
        tcp_output(tpcb);

        credentials_received = true;
    }

    return ERR_OK;
}
/**
 * @note: callback for when a connection is formed. hooks the tcp_recv callback
 * @param arg reserved
 * @param newpcb new protocol control block
 * @param err used by the function caller(cyw43 related)
 */
static err_t on_ap_tcp_accept(void *arg, struct tcp_pcb *newpcb, err_t err)
{
    printf("[DEBUG] AP TCP client connected\r\n");
    if (err != ERR_OK || newpcb == NULL)
    {
        return ERR_VAL;
    }

    tcp_recv(newpcb, on_ap_tcp_recv);
    return ERR_OK;
}
/**
 * @note starts and ap tcp server
 * @param port the server's desired port
 */
bool start_ap_tcp_server(uint16_t port)
{
    cyw43_arch_lwip_begin(); 

    struct tcp_pcb *pcb = tcp_new();
    if (pcb == NULL)
    {
        cyw43_arch_lwip_end();
        return false;
    }

    if (tcp_bind(pcb, IP_ADDR_ANY, port) != ERR_OK)
    {
        tcp_close(pcb);
        cyw43_arch_lwip_end();
        return false;
    }

    struct tcp_pcb *listen_pcb = tcp_listen(pcb);
    if (listen_pcb == NULL)
    {
        tcp_close(pcb);
        cyw43_arch_lwip_end();
        return false;
    }

    tcp_accept(listen_pcb, on_ap_tcp_accept);
    cyw43_arch_lwip_end();
    return true;
}

/**
 * @note Initializes two buffers in a AXI_MAILBOX maner.
 */
void init_dual_buffers(void)
{
    queue_init(&net_to_work_queue, sizeof(net_msg_t), 8);
    queue_init(&work_to_net_queue, sizeof(net_msg_t), 8);
}

/**
 * @note callback function called whenever an error occurs. the function marks the active_client as null meaning there are no clients connected
 * @param arg reserved
 * @param err reserved
 */
static void on_sta_tcp_err(void *arg, err_t err)
{
    active_client = NULL;
}

/**
 * @note callback function. specifically for sta mode
 */
static err_t on_sta_tcp_recv(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err)
{
    if (p == NULL)
    {
        if (active_client == tpcb) active_client = NULL;
        tcp_close(tpcb);
        return ERR_OK;
    }

    if (err != ERR_OK)
    {
        pbuf_free(p);
        return err;
    }

    net_msg_t msg;
    uint16_t len = p->tot_len < (sizeof(msg.payload) - 1) ? p->tot_len : (sizeof(msg.payload) - 1);
    pbuf_copy_partial(p, msg.payload, len, 0);
    msg.payload[len] = '\0';
    printf("[DEBUG] STA recv: [%s]\r\n", msg.payload);

    tcp_recved(tpcb, p->tot_len);
    pbuf_free(p);

    queue_try_add(&net_to_work_queue, &msg);
    return ERR_OK;
}
/**
 * @note callback function. specifically for sta mode
 */
static err_t on_sta_tcp_accept(void *arg, struct tcp_pcb *newpcb, err_t err)
{
    if (err != ERR_OK || newpcb == NULL)
    {
        return ERR_VAL;
    }

    if (active_client != NULL)
    {
        tcp_close(active_client);
    }

    active_client = newpcb;
    tcp_recv(newpcb, on_sta_tcp_recv);
    tcp_err(newpcb, on_sta_tcp_err);
    return ERR_OK;
}
/**
 * @note starts a tcp server
 */
bool start_sta_tcp_server(uint16_t port)
{
    cyw43_arch_lwip_begin();

    struct tcp_pcb *pcb = tcp_new();
    if (pcb == NULL)
    {
        cyw43_arch_lwip_end();
        return false;
    }

    if (tcp_bind(pcb, IP_ADDR_ANY, port) != ERR_OK)
    {
        tcp_close(pcb);
        cyw43_arch_lwip_end();
        return false;
    }

    struct tcp_pcb *listen_pcb = tcp_listen(pcb);
    if (listen_pcb == NULL)
    {
        tcp_close(pcb);
        cyw43_arch_lwip_end();
        return false;
    }

    tcp_accept(listen_pcb, on_sta_tcp_accept);
    cyw43_arch_lwip_end();
    return true;
}

void send_to_active_client(const char *data)
{
    if (active_client == NULL)
    {
        return;
    }

    cyw43_arch_lwip_begin();
    if (active_client != NULL)
    {
        if (tcp_write(active_client, data, strlen(data), TCP_WRITE_FLAG_COPY) == ERR_OK)
        {
            tcp_output(active_client);
        }
    }
    cyw43_arch_lwip_end();
}
/**
 * @note sends udp packets in a broadcast maner. used to find the ip of the board
 */
void send_udp_discovery_beacon(struct udp_pcb *upcb, uint16_t port)
{
    const char *beacon = "SELFY_WATER_ONLINE";
    uint16_t len = strlen(beacon);

    cyw43_arch_lwip_begin();
    struct pbuf *p = pbuf_alloc(PBUF_TRANSPORT, len, PBUF_RAM);
    if (p != NULL)
    {
        memcpy(p->payload, beacon, len);
        udp_sendto(upcb, p, IP_ADDR_BROADCAST, port);
        pbuf_free(p);
    }
    cyw43_arch_lwip_end();
}

/**
 * @note Initializes network mode. Network mode has 2 phases: ap phase when the board asks for the credentials of the bigger network and
 *  sta phase where the board connects to the main network and then interacts with requests.
 */
int initialize_network_mode()
{

    if(watchdog_caused_reboot())
    {
        printf("[WARNING]wifi_utils: if you tried to connect to a network recently and see this, then the credentials might've been wrong\r\n");
    }
    uint8_t ssid[64],pswd[64];
    int flash_nfdt_status;
    
    flash_nfdt_status = get_nfdt(ssid, pswd);

    if(flash_nfdt_status == -1)
    {
        printf("[ERROR]wifi_utils: invalid location for ssid or pswd\r\n");
        return -1;
    }

    init_status = cyw43_arch_init();
    if(init_status != 0)
    {
        printf("[ERROR]wifi_utils: Cannot initialize cyw43_arch. Errno:[%d]\r\n", init_status);
        return -2;
    }

    if(flash_nfdt_status == -2) // Empty Sector we go AP mode
    {
        printf("[INFO]wifi_utils: No credentials found.\r\n");
        cyw43_arch_enable_ap_mode("Selfy-Water-Setup", "12345678", CYW43_AUTH_WPA2_AES_PSK);
        printf("[INFO]wifi_utils: Starting tcp server...\r\n");
        start_ap_tcp_server(6769);
        printf("[INFO]wifi_utils: TCP server started successfuly.\r\n");
        while(!credentials_received)
        {
            // Read Packets till special packet comes
            //printf("[INFO]wifi_utils: Waiting for credential package.\r\n");
            //sleep_ms(5000);
        }
        printf("[INFO]wifi_utils: Credentials packet received.\r\n");
        sleep_ms(300);
        
        credentials.ssid = (unsigned char*)received_ssid;
        credentials.pswd = (unsigned char*)received_pswd;
        
        printf("[INFO]wifi_utils: Saving credential to flash memory.\r\n");
        save_nfdt_th_safe(&credentials);

        printf("[INFO]wifi_utils: Deinitializing cyw43_arch...\r\n");
        cyw43_arch_deinit();

        printf("[INFO]wifi_utils: Restarting board...\r\n");
        watchdog_reboot(0,0,0); 
        while(1);
    }
    else // Found credentials trying to login
    { 
        printf("[INFO]wifi_utils: Found credentials.\r\n");
        printf("[INFO]wifi_utils: Credentials: [%s|%s].\r\n",ssid,pswd);

        printf("[INFO]wifi_utils: Entering station mode...\r\n");
        cyw43_arch_enable_sta_mode();
        int connection_status = cyw43_arch_wifi_connect_timeout_ms((char*)ssid, (char*)pswd, CYW43_AUTH_WPA2_AES_PSK, 30000);
        
        if (connection_status != 0)
        {
            printf("[ERROR]wifi_utils: could not connect to the network. errno:[%d]\r\n", connection_status);
            cyw43_arch_deinit();
            clear_nfdt_safe();
            watchdog_reboot(0, 0, 0);
            while (1)
            {
                tight_loop_contents();
            }
        }
        printf("IP: %s:5005\r\n", ip4addr_ntoa(netif_ip4_addr(netif_default)));
        printf("[INFO]wifi_utils: Connection status: Good\r\n");

        printf("[INFO]wifi_utils: Initializing buffers...\r\n");
        init_dual_buffers();
        printf("[INFO]wifi_utils: Launching worker on core1...\r\n");
        multicore_launch_core1(core1_worker);
        printf("[INFO]wifi_utils: Strating TCP server...\r\n");
        start_sta_tcp_server(5005);

        cyw43_arch_lwip_begin();
        struct udp_pcb *beacon_pcb = udp_new();
        cyw43_arch_lwip_end();

        uint32_t last_beacon_ms = 0;
        net_msg_t outgoing_msg;
        volatile bool stop_condition = false;

        while (!stop_condition)
        {       
            

            if (active_client == NULL && beacon_pcb != NULL)
            {
                uint32_t now = to_ms_since_boot(get_absolute_time());
                if (now - last_beacon_ms >= 3000)
                {
                    send_udp_discovery_beacon(beacon_pcb, 5006);
                    last_beacon_ms = now;
                }
            }

            while (queue_try_remove(&work_to_net_queue, &outgoing_msg))
            {
                send_to_active_client(outgoing_msg.payload);
            }

            board_should_reset();
            sleep_ms(10);
        }
    }
    return 0;
}

/**
 * @note Dummy worker, used to interact with the queues. Oughta e used in the future
 */
void core1_worker(void)
{
    net_msg_t incoming_cmd;
    net_msg_t reply_msg;

    flash_safe_execute_core_init(); //Lets core0 clear Flash

    while (1)
    {
        if (queue_try_remove(&net_to_work_queue, &incoming_cmd))
        {
            memset(&reply_msg, 0, sizeof(reply_msg));

            switch (incoming_cmd.payload[0])
            {
                case '1': //PING
                    planta_set_auto(true);
                    snprintf(reply_msg.payload, sizeof(reply_msg.payload), "OK\n");
                    queue_try_add(&work_to_net_queue, &reply_msg);
                    break;

                case '2': // WATER
                    snprintf(reply_msg.payload, sizeof(reply_msg.payload), "OK\n");
                    planta_set_auto(false);
                    planta_manual_water();//Watering ON 
                    sleep_ms(5000);
                    planta_manual_water();//Watering OFF
                    planta_set_auto(true);
                    queue_try_add(&work_to_net_queue, &reply_msg);
                    break;

                case '3': //READ
                    snprintf(reply_msg.payload, sizeof(reply_msg.payload), "hum: %u \r lum: %u \r  water_lvl: %u \r\n OK", planta_umiditate(), planta_lumen(), planta_water_level());
                    queue_try_add(&work_to_net_queue, &reply_msg);
                    break;

                case '4': // Disconnect from network
                    snprintf(reply_msg.payload, sizeof(reply_msg.payload), "OK\n");
                    queue_try_add(&work_to_net_queue, &reply_msg);
                    should_reset = true;
                    break;
            }
        }

        planta_tick();
        sleep_ms(10);
    }
}