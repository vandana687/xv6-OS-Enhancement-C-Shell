#include "sham.h"
#include <stdarg.h>


static FILE* log_file = NULL;
static int logging_enabled = 0;

void log_event(const char* format, ...) {
    if (!logging_enabled || !log_file) return;
    
    char time_buffer[30];
    struct timeval tv;
    time_t curtime;
    
    gettimeofday(&tv, NULL);
    curtime = tv.tv_sec;
    
    strftime(time_buffer, 30, "%Y-%m-%d %H:%M:%S", localtime(&curtime));
    
    fprintf(log_file, "[%s.%06ld] [LOG] ", time_buffer, tv.tv_usec);
    
    va_list args;
    va_start(args, format);
    vfprintf(log_file, format, args);
    va_end(args);
    
    fprintf(log_file, "\n");
    fflush(log_file);
}

void init_logging(const char* program_name) {
    char* env_log = getenv("RUDP_LOG");
    if (env_log && strcmp(env_log, "1") == 0) {
        logging_enabled = 1;
        log_file = fopen("client_log.txt", "w");
        if (!log_file) {
            perror("Failed to open log file");
            logging_enabled = 0;
        }
    }
    (void)program_name; 
}

void close_logging(void) {
    if (log_file) {
        fclose(log_file);
        log_file = NULL;
    }
}

int should_drop_packet(float loss_rate) {
    if (loss_rate <= 0.0) return 0;
    return (rand() / (float)RAND_MAX) < loss_rate;
}

struct sham_connection* create_connection(int sockfd, float loss_rate) {
    struct sham_connection* conn = malloc(sizeof(struct sham_connection));
    if (!conn) return NULL;
    
    memset(conn, 0, sizeof(struct sham_connection));
    conn->sockfd = sockfd;
    conn->state = STATE_CLOSED;
    conn->window_size = 8192;
    conn->peer_window = 8192;
    conn->loss_rate = loss_rate;
    conn->expected_seq = 1;
    conn->seq_num = rand() % 10000 + 1;
    conn->next_seq_num = conn->seq_num;
    
    return conn;
}

void destroy_connection(struct sham_connection* conn) {
    if (conn) {
        close(conn->sockfd);
        free(conn);
    }
}
//############## LLM Generated Code Begins ##############
int send_packet(struct sham_connection* conn, struct sham_packet* pkt) {
    size_t packet_size = sizeof(struct sham_header) + pkt->data_len;
    
    
    struct sham_packet net_pkt = *pkt;
    net_pkt.header.seq_num = htonl(pkt->header.seq_num);
    net_pkt.header.ack_num = htonl(pkt->header.ack_num);
    net_pkt.header.flags = htons(pkt->header.flags);
    net_pkt.header.window_size = htons(pkt->header.window_size);
    
    ssize_t sent = sendto(conn->sockfd, &net_pkt, packet_size, 0,
                         (struct sockaddr*)&conn->peer_addr, conn->peer_len);
    
    return (sent == (ssize_t)packet_size) ? 0 : -1;
}

int recv_packet(struct sham_connection* conn, struct sham_packet* pkt) {
    struct sockaddr_in from_addr;
    socklen_t from_len = sizeof(from_addr);
    
    ssize_t received = recvfrom(conn->sockfd, pkt, MAX_PACKET_SIZE, 0,
                               (struct sockaddr*)&from_addr, &from_len);
    
    if (received < (ssize_t)sizeof(struct sham_header)) {
        return -1;
    }
    
   
    if (should_drop_packet(conn->loss_rate)) {
        log_event("DROP DATA SEQ=%u", ntohl(pkt->header.seq_num));
        return recv_packet(conn, pkt); 
    }
    
    pkt->data_len = received - sizeof(struct sham_header);
    
    pkt->header.seq_num = ntohl(pkt->header.seq_num);
    pkt->header.ack_num = ntohl(pkt->header.ack_num);
    pkt->header.flags = ntohs(pkt->header.flags);
    pkt->header.window_size = ntohs(pkt->header.window_size);
    
    return 0;
}
//############## LLM Generated Code Ends ##############

int sham_connect(struct sham_connection* conn, const char* host, int port) {
    conn->peer_addr.sin_family = AF_INET;
    conn->peer_addr.sin_port = htons(port);
    conn->peer_len = sizeof(conn->peer_addr);
    
    if (inet_pton(AF_INET, host, &conn->peer_addr.sin_addr) <= 0) {
        return -1;
    }
    
   
    struct sham_packet pkt;
    memset(&pkt, 0, sizeof(pkt));
    
    
    pkt.header.seq_num = conn->seq_num;
    pkt.header.flags = SHAM_SYN;
    pkt.header.window_size = conn->window_size;
    pkt.data_len = 0;
    
    log_event("SND SYN SEQ=%u", pkt.header.seq_num);
    if (send_packet(conn, &pkt) != 0) return -1;
    
    conn->state = STATE_SYN_SENT;
    
    
    if (recv_packet(conn, &pkt) != 0) return -1;
    
    if (!(pkt.header.flags & SHAM_SYN) || !(pkt.header.flags & SHAM_ACK) ||
        pkt.header.ack_num != conn->seq_num + 1) {
        return -1;
    }
    
    log_event("RCV SYN-ACK SEQ=%u ACK=%u", pkt.header.seq_num, pkt.header.ack_num);
    
    conn->ack_num = pkt.header.seq_num + 1;
    conn->seq_num++;
    conn->peer_window = pkt.header.window_size;
    
   
    memset(&pkt, 0, sizeof(pkt));
    pkt.header.seq_num = conn->seq_num;
    pkt.header.ack_num = conn->ack_num;
    pkt.header.flags = SHAM_ACK;
    pkt.header.window_size = conn->window_size;
    pkt.data_len = 0;
    
    log_event("SND ACK SEQ=%u ACK=%u", pkt.header.seq_num, pkt.header.ack_num);
    if (send_packet(conn, &pkt) != 0) return -1;
    
    conn->state = STATE_ESTABLISHED;
    conn->next_seq_num = conn->seq_num;
    
    return 0;
}

int sham_send_data(struct sham_connection* conn, const char* data, size_t len) {
    if (conn->state != STATE_ESTABLISHED) return -1;
    
    size_t sent = 0;
    while (sent < len) {
       
        int unacked_bytes = conn->next_seq_num - conn->seq_num;
        if (unacked_bytes >= conn->peer_window) {
            
            fd_set readfs;
            struct timeval timeout = {0, 100000};
            
            FD_ZERO(&readfs);
            FD_SET(conn->sockfd, &readfs);
            
            if (select(conn->sockfd + 1, &readfs, NULL, NULL, &timeout) > 0) {
                struct sham_packet ack_pkt;
                if (recv_packet(conn, &ack_pkt) == 0) {
                    if (ack_pkt.header.flags & SHAM_ACK) {
                        log_event("RCV ACK=%u", ack_pkt.header.ack_num);
                        if (ack_pkt.header.ack_num > conn->seq_num) {
                            conn->seq_num = ack_pkt.header.ack_num;
                        }
                        conn->peer_window = ack_pkt.header.window_size;
                    }
                }
            }
            continue;
        }
        
        size_t chunk_size = (len - sent > MAX_DATA_SIZE) ? MAX_DATA_SIZE : (len - sent);
        
        struct sham_packet pkt;
        memset(&pkt, 0, sizeof(pkt));
        pkt.header.seq_num = conn->next_seq_num;
        pkt.header.ack_num = conn->ack_num;
        pkt.header.flags = SHAM_ACK;
        pkt.header.window_size = conn->window_size;
        memcpy(pkt.data, data + sent, chunk_size);
        pkt.data_len = chunk_size;
        
        log_event("SND DATA SEQ=%u LEN=%zu", pkt.header.seq_num, chunk_size);
        if (send_packet(conn, &pkt) != 0) return -1;
        
        conn->next_seq_num += chunk_size;
        sent += chunk_size;
        
        
        struct sham_packet ack_pkt;
        if (recv_packet(conn, &ack_pkt) == 0) {
            if (ack_pkt.header.flags & SHAM_ACK) {
                log_event("RCV ACK=%u", ack_pkt.header.ack_num);
                if (ack_pkt.header.ack_num > conn->seq_num) {
                    conn->seq_num = ack_pkt.header.ack_num;
                }
                conn->peer_window = ack_pkt.header.window_size;
            }
        }
    }
    
    return 0;
}

int sham_close(struct sham_connection* conn) {
    if (conn->state != STATE_ESTABLISHED) return -1;
    
    
    struct sham_packet pkt;
    memset(&pkt, 0, sizeof(pkt));
    pkt.header.seq_num = conn->next_seq_num;
    pkt.header.ack_num = conn->ack_num;
    pkt.header.flags = SHAM_FIN | SHAM_ACK;
    pkt.header.window_size = conn->window_size;
    pkt.data_len = 0;
    
    log_event("SND FIN SEQ=%u", pkt.header.seq_num);
    if (send_packet(conn, &pkt) != 0) return -1;
    
    conn->state = STATE_FIN_WAIT_1;
    
   
    if (recv_packet(conn, &pkt) != 0) return -1;
    if (pkt.header.flags & SHAM_ACK) {
        log_event("RCV ACK=%u", pkt.header.ack_num);
        conn->state = STATE_FIN_WAIT_2;
    }
    
    
    if (recv_packet(conn, &pkt) != 0) return -1;
    if (pkt.header.flags & SHAM_FIN) {
        log_event("RCV FIN SEQ=%u", pkt.header.seq_num);
        conn->ack_num = pkt.header.seq_num + 1;
        
        memset(&pkt, 0, sizeof(pkt));
        pkt.header.seq_num = conn->next_seq_num + 1;
        pkt.header.ack_num = conn->ack_num;
        pkt.header.flags = SHAM_ACK;
        pkt.header.window_size = conn->window_size;
        pkt.data_len = 0;
        
        log_event("SND ACK=%u", pkt.header.ack_num);
        send_packet(conn, &pkt);
    }
    
    conn->state = STATE_CLOSED;
    return 0;
}

void print_usage(const char* program_name) {
    printf("Usage:\n");
    printf("  File Transfer: %s <server_ip> <server_port> <input_file> <output_file_name> [loss_rate]\n", program_name);
    printf("  Chat Mode:     %s <server_ip> <server_port> --chat [loss_rate]\n", program_name);
}

int file_transfer_mode(struct sham_connection* conn, const char* input_file, const char* output_file) {
    FILE* file = fopen(input_file, "rb");
    if (!file) {
        perror("Failed to open input file");
        return -1;
    }
    
    
    if (sham_send_data(conn, output_file, strlen(output_file)) != 0) {
        fclose(file);
        return -1;
    }
    
   
    char buffer[MAX_DATA_SIZE];
    size_t bytes_read;
    
    while ((bytes_read = fread(buffer, 1, sizeof(buffer), file)) > 0) {
        if (sham_send_data(conn, buffer, bytes_read) != 0) {
            fclose(file);
            return -1;
        }
    }
    
    fclose(file);
    return 0;
}
//############## LLM Generated Code Begins ##############
int client_chat_mode(struct sham_connection* conn) {
    printf("Chat mode started. Type /quit to exit.\n");
    
    char input_buffer[1024];
    fd_set readfds;
    
    while (conn->state == STATE_ESTABLISHED) {
        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);
        FD_SET(conn->sockfd, &readfds);
        
        struct timeval timeout = {1, 0};
        int activity = select(conn->sockfd + 1, &readfds, NULL, NULL, &timeout);
        
        if (activity < 0) {
            perror("select error");
            break;
        }
        
        if (FD_ISSET(STDIN_FILENO, &readfds)) {
            if (fgets(input_buffer, sizeof(input_buffer), stdin)) {
                input_buffer[strcspn(input_buffer, "\n")] = 0; 
                
                if (strcmp(input_buffer, "/quit") == 0) {
                    break;
                }
                
                if (sham_send_data(conn, input_buffer, strlen(input_buffer)) != 0) {
                    printf("Failed to send message\n");
                    break;
                }
            }
        }
        
        if (FD_ISSET(conn->sockfd, &readfds)) {
            struct sham_packet pkt;
            if (recv_packet(conn, &pkt) == 0) {
                if (pkt.data_len > 0) {
                    pkt.data[pkt.data_len] = '\0';
                    printf("Received: %s\n", pkt.data);
                    
                    
                    struct sham_packet ack_pkt;
                    memset(&ack_pkt, 0, sizeof(ack_pkt));
                    ack_pkt.header.seq_num = conn->next_seq_num;
                    ack_pkt.header.ack_num = pkt.header.seq_num + pkt.data_len;
                    ack_pkt.header.flags = SHAM_ACK;
                    ack_pkt.header.window_size = conn->window_size;
                    ack_pkt.data_len = 0;
                    
                    send_packet(conn, &ack_pkt);
                    conn->ack_num = ack_pkt.header.ack_num;
                }
            }
        }
    }
    
    return 0;
}
//############## LLM Generated Code Ends ##############
int main(int argc, char* argv[]) {
    srand(time(NULL));
    init_logging("client");
    
    if (argc < 3) {
        print_usage(argv[0]);
        return 1;
    }
    
    const char* server_ip = argv[1];
    int server_port = atoi(argv[2]);
    float loss_rate = 0.0;
    int is_chat_mode = 0;
    
   
    if (argc >= 4 && strcmp(argv[3], "--chat") == 0) {
        is_chat_mode = 1;
        if (argc >= 5) {
            loss_rate = atof(argv[4]);
        }
    } else if (argc >= 5) {
        
        const char* input_file = argv[3];
        const char* output_file = argv[4];
        if (argc >= 6) {
            loss_rate = atof(argv[5]);
        }
        
        
        int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
        if (sockfd < 0) {
            perror("socket creation failed");
            return 1;
        }
        
        struct sham_connection* conn = create_connection(sockfd, loss_rate);
        if (!conn) {
            close(sockfd);
            return 1;
        }
        
        
        if (sham_connect(conn, server_ip, server_port) != 0) {
            printf("Connection failed\n");
            destroy_connection(conn);
            close_logging();
            return 1;
        }
        
        
        if (file_transfer_mode(conn, input_file, output_file) != 0) {
            printf("File transfer failed\n");
            sham_close(conn);
            destroy_connection(conn);
            close_logging();
            return 1;
        }
        
        
        sham_close(conn);
        destroy_connection(conn);
        close_logging();
        return 0;
    } else {
        print_usage(argv[0]);
        return 1;
    }
    
    if (is_chat_mode) {
        
        int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
        if (sockfd < 0) {
            perror("socket creation failed");
            return 1;
        }
        
        struct sham_connection* conn = create_connection(sockfd, loss_rate);
        if (!conn) {
            close(sockfd);
            return 1;
        }
        
        
        if (sham_connect(conn, server_ip, server_port) != 0) {
            printf("Connection failed\n");
            destroy_connection(conn);
            close_logging();
            return 1;
        }
        
      
        client_chat_mode(conn);
        
       
        sham_close(conn);
        destroy_connection(conn);
    }
    
    close_logging();
    return 0;
}