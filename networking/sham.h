#ifndef SHAM_H
#define SHAM_H

#include <stdint.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/select.h>
#include <signal.h>
#include <openssl/evp.h>
#include <openssl/md5.h>


#define MAX_DATA_SIZE 1024
#define MAX_PACKET_SIZE (sizeof(struct sham_header) + MAX_DATA_SIZE)
#define WINDOW_SIZE 10
#define TIMEOUT_MS 500
#define MAX_RETRIES 10

#define SHAM_SYN 0x1
#define SHAM_ACK 0x2
#define SHAM_FIN 0x4


struct sham_header {
    uint32_t seq_num;      
    uint32_t ack_num;     
    uint16_t flags;        
    uint16_t window_size;  
} __attribute__((packed));


struct sham_packet {
    struct sham_header header;
    char data[MAX_DATA_SIZE];
    size_t data_len;
} __attribute__((packed));


enum connection_state {
    STATE_CLOSED,
    STATE_LISTEN,
    STATE_SYN_SENT,
    STATE_SYN_RECEIVED,
    STATE_ESTABLISHED,
    STATE_FIN_WAIT_1,
    STATE_FIN_WAIT_2,
    STATE_CLOSE_WAIT,
    STATE_LAST_ACK,
    STATE_TIME_WAIT
};


struct window_entry {
    struct sham_packet packet;
    struct timeval sent_time;
    int retries;
    int acked;
};


struct sham_connection {
    int sockfd;
    struct sockaddr_in peer_addr;
    socklen_t peer_len;
    
    enum connection_state state;
    uint32_t seq_num;
    uint32_t ack_num;
    uint16_t window_size;
    
   
    struct window_entry send_window[WINDOW_SIZE];
    int window_base;
    int next_seq_num;
    
    
    char recv_buffer[65536];
    int recv_buffer_size;
    uint32_t expected_seq;
    
   
    uint16_t peer_window;
    
   
    int chat_mode;
    
    
    float loss_rate;
};


void log_event(const char* format, ...);
void init_logging(const char* program_name);
void close_logging(void);

struct sham_connection* create_connection(int sockfd, float loss_rate);
void destroy_connection(struct sham_connection* conn);

int sham_connect(struct sham_connection* conn, const char* host, int port);
int sham_listen(struct sham_connection* conn, int port);
struct sham_connection* sham_accept(struct sham_connection* listen_conn);

int sham_send_data(struct sham_connection* conn, const char* data, size_t len);
int sham_recv_data(struct sham_connection* conn, char* buffer, size_t buffer_size);

int sham_close(struct sham_connection* conn);

void handle_timeouts(struct sham_connection* conn);
int should_drop_packet(float loss_rate);
void calculate_md5(const char* data, size_t len, char* md5_string);


uint32_t get_timestamp_ms(void);
void print_packet_info(const char* direction, struct sham_packet* pkt);

#endif 