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
        log_file = fopen("server_log.txt", "w");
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
    
   
    if (conn->peer_len == 0) {
        conn->peer_addr = from_addr;
        conn->peer_len = from_len;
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

int sham_listen(struct sham_connection* conn, int port) {
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);
    
    if (bind(conn->sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        return -1;
    }
    
    conn->state = STATE_LISTEN;
    return 0;
}
//############## LLM Generated Code Begins ##############
struct sham_connection* sham_accept(struct sham_connection* listen_conn) {
    struct sham_packet pkt;
    
    
    if (recv_packet(listen_conn, &pkt) != 0) return NULL;
    
    if (!(pkt.header.flags & SHAM_SYN)) return NULL;
    
    log_event("RCV SYN SEQ=%u", pkt.header.seq_num);
    
    
    struct sham_connection* conn = create_connection(dup(listen_conn->sockfd), listen_conn->loss_rate);
    if (!conn) return NULL;
    
    conn->peer_addr = listen_conn->peer_addr;
    conn->peer_len = listen_conn->peer_len;
    conn->ack_num = pkt.header.seq_num + 1;
    conn->peer_window = pkt.header.window_size;
    
  
    struct sham_packet syn_ack;
    memset(&syn_ack, 0, sizeof(syn_ack));
    syn_ack.header.seq_num = conn->seq_num;
    syn_ack.header.ack_num = conn->ack_num;
    syn_ack.header.flags = SHAM_SYN | SHAM_ACK;
    syn_ack.header.window_size = conn->window_size;
    syn_ack.data_len = 0;
    
    log_event("SND SYN-ACK SEQ=%u ACK=%u", syn_ack.header.seq_num, syn_ack.header.ack_num);
    if (send_packet(conn, &syn_ack) != 0) {
        destroy_connection(conn);
        return NULL;
    }
    
    conn->seq_num++;
    conn->next_seq_num = conn->seq_num;
    conn->state = STATE_SYN_RECEIVED;
    
    
    if (recv_packet(conn, &pkt) != 0) {
        destroy_connection(conn);
        return NULL;
    }
    
    if (!(pkt.header.flags & SHAM_ACK) || pkt.header.ack_num != conn->seq_num) {
        destroy_connection(conn);
        return NULL;
    }
    
    log_event("RCV ACK FOR SYN");
    conn->state = STATE_ESTABLISHED;
    conn->expected_seq = pkt.header.seq_num;
    
    return conn;
}
//############## LLM Generated Code Ends ##############

int sham_recv_data(struct sham_connection* conn, char* buffer, size_t buffer_size) {
    if (conn->state != STATE_ESTABLISHED) return -1;
    
    struct sham_packet pkt;
    if (recv_packet(conn, &pkt) != 0) return -1;
    
    
    if (pkt.header.flags & SHAM_FIN) {
        log_event("RCV FIN SEQ=%u", pkt.header.seq_num);
        conn->ack_num = pkt.header.seq_num + 1;
        
      
        struct sham_packet ack_pkt;
        memset(&ack_pkt, 0, sizeof(ack_pkt));
        ack_pkt.header.seq_num = conn->next_seq_num;
        ack_pkt.header.ack_num = conn->ack_num;
        ack_pkt.header.flags = SHAM_ACK;
        ack_pkt.header.window_size = conn->window_size;
        ack_pkt.data_len = 0;
        
        log_event("SND ACK FOR FIN");
        send_packet(conn, &ack_pkt);
        
      
        memset(&ack_pkt, 0, sizeof(ack_pkt));
        ack_pkt.header.seq_num = conn->next_seq_num;
        ack_pkt.header.ack_num = conn->ack_num;
        ack_pkt.header.flags = SHAM_FIN | SHAM_ACK;
        ack_pkt.header.window_size = conn->window_size;
        ack_pkt.data_len = 0;
        
        log_event("SND FIN SEQ=%u", ack_pkt.header.seq_num);
        send_packet(conn, &ack_pkt);
        
        conn->state = STATE_LAST_ACK;
        
       
        if (recv_packet(conn, &pkt) == 0 && (pkt.header.flags & SHAM_ACK)) {
            log_event("RCV ACK=%u", pkt.header.ack_num);
            conn->state = STATE_CLOSED;
        }
        
        return 0; 
    }
    
    if (pkt.data_len > 0) {
        log_event("RCV DATA SEQ=%u LEN=%zu", pkt.header.seq_num, pkt.data_len);
        
        
        if (pkt.header.seq_num == conn->expected_seq) {
            size_t copy_len = (pkt.data_len < buffer_size - 1) ? pkt.data_len : buffer_size - 1;
            memcpy(buffer, pkt.data, copy_len);
            buffer[copy_len] = '\0';
            
            conn->expected_seq += pkt.data_len;
            conn->ack_num = conn->expected_seq;
            
          
            struct sham_packet ack_pkt;
            memset(&ack_pkt, 0, sizeof(ack_pkt));
            ack_pkt.header.seq_num = conn->next_seq_num;
            ack_pkt.header.ack_num = conn->ack_num;
            ack_pkt.header.flags = SHAM_ACK;
            ack_pkt.header.window_size = conn->window_size;
            ack_pkt.data_len = 0;
            
            log_event("SND ACK=%u WIN=%u", ack_pkt.header.ack_num, ack_pkt.header.window_size);
            send_packet(conn, &ack_pkt);
            
            return copy_len;
        } else {
           
            struct sham_packet ack_pkt;
            memset(&ack_pkt, 0, sizeof(ack_pkt));
            ack_pkt.header.seq_num = conn->next_seq_num;
            ack_pkt.header.ack_num = conn->ack_num;
            ack_pkt.header.flags = SHAM_ACK;
            ack_pkt.header.window_size = conn->window_size;
            ack_pkt.data_len = 0;
            
            log_event("SND ACK=%u WIN=%u", ack_pkt.header.ack_num, ack_pkt.header.window_size);
            send_packet(conn, &ack_pkt);
            
            return sham_recv_data(conn, buffer, buffer_size); 
        }
    }
    
    return 0;
}

int sham_send_data(struct sham_connection* conn, const char* data, size_t len) {
    if (conn->state != STATE_ESTABLISHED) return -1;
    
    struct sham_packet pkt;
    memset(&pkt, 0, sizeof(pkt));
    pkt.header.seq_num = conn->next_seq_num;
    pkt.header.ack_num = conn->ack_num;
    pkt.header.flags = SHAM_ACK;
    pkt.header.window_size = conn->window_size;
    
    size_t copy_len = (len < MAX_DATA_SIZE) ? len : MAX_DATA_SIZE;
    memcpy(pkt.data, data, copy_len);
    pkt.data_len = copy_len;
    
    log_event("SND DATA SEQ=%u LEN=%zu", pkt.header.seq_num, copy_len);
    if (send_packet(conn, &pkt) != 0) return -1;
    
    conn->next_seq_num += copy_len;
    
    
    struct sham_packet ack_pkt;
    if (recv_packet(conn, &ack_pkt) == 0) {
        if (ack_pkt.header.flags & SHAM_ACK) {
            log_event("RCV ACK=%u", ack_pkt.header.ack_num);
        }
    }
    
    return copy_len;
}

void calculate_md5(const char* data, size_t len, char* md5_string) {
    unsigned char digest[MD5_DIGEST_LENGTH];
    unsigned int digest_len = MD5_DIGEST_LENGTH;
    
    EVP_MD_CTX* context = EVP_MD_CTX_new();
    if (context == NULL) {
        strcpy(md5_string, "error_calculating_md5");
        return;
    }
    
    if (EVP_DigestInit_ex(context, EVP_md5(), NULL) != 1 ||
        EVP_DigestUpdate(context, data, len) != 1 ||
        EVP_DigestFinal_ex(context, digest, &digest_len) != 1) {
        strcpy(md5_string, "error_calculating_md5");
        EVP_MD_CTX_free(context);
        return;
    }
    
    EVP_MD_CTX_free(context);
    
    for (int i = 0; i < MD5_DIGEST_LENGTH; i++) {
        sprintf(&md5_string[i*2], "%02x", digest[i]);
    }
    md5_string[32] = '\0';
}

void print_usage(const char* program_name) {
    printf("Usage: %s <port> [--chat] [loss_rate]\n", program_name);
}

int file_transfer_mode(struct sham_connection* conn) {
    char filename[256];
    char* file_data = malloc(1024 * 1024); 
    size_t file_size = 0;
    size_t buffer_capacity = 1024 * 1024;
    
    if (!file_data) {
        perror("Memory allocation failed");
        return -1;
    }
    
   
    int filename_len = sham_recv_data(conn, filename, sizeof(filename));
    if (filename_len <= 0) {
        free(file_data);
        return -1;
    }
    
   
    char buffer[MAX_DATA_SIZE + 1];
    int bytes_received;
    
    while ((bytes_received = sham_recv_data(conn, buffer, sizeof(buffer))) > 0) {
        
        if (file_size + bytes_received > buffer_capacity) {
            buffer_capacity *= 2;
            file_data = realloc(file_data, buffer_capacity);
            if (!file_data) {
                perror("Memory reallocation failed");
                return -1;
            }
        }
        
        memcpy(file_data + file_size, buffer, bytes_received);
        file_size += bytes_received;
    }
    
    
    FILE* file = fopen(filename, "wb");
    if (file) {
        fwrite(file_data, 1, file_size, file);
        fclose(file);
        
        
        char md5_string[33];
        calculate_md5(file_data, file_size, md5_string);
        printf("MD5: %s\n", md5_string);
    }
    
    free(file_data);
    return 0;
}

int server_chat_mode(struct sham_connection* conn) {
    printf("Chat mode started. Type /quit to exit.\n");
    
    char input_buffer[1024];
    char recv_buffer[1024];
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
                
                if (sham_send_data(conn, input_buffer, strlen(input_buffer)) <= 0) {
                    printf("Failed to send message\n");
                    break;
                }
            }
        }
        
        if (FD_ISSET(conn->sockfd, &readfds)) {
            int bytes_received = sham_recv_data(conn, recv_buffer, sizeof(recv_buffer));
            if (bytes_received > 0) {
                printf("Received: %s\n", recv_buffer);
            } else if (bytes_received == 0 && conn->state == STATE_CLOSED) {
                break;
            }
        }
    }
    
    return 0;
}

int main(int argc, char* argv[]) {
    srand(time(NULL));
    init_logging("server");
    
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }
    
    int port = atoi(argv[1]);
    float loss_rate = 0.0;
    int is_chat_mode = 0;
    
    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--chat") == 0) {
            is_chat_mode = 1;
        } else {
            loss_rate = atof(argv[i]);
        }
    }
    
    
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket creation failed");
        return 1;
    }
    
    struct sham_connection* listen_conn = create_connection(sockfd, loss_rate);
    if (!listen_conn) {
        close(sockfd);
        return 1;
    }
    
    
    if (sham_listen(listen_conn, port) != 0) {
        destroy_connection(listen_conn);
        close_logging();
        return 1;
    }
    
    printf("Server listening on port %d\n", port);
    
    
    struct sham_connection* conn = sham_accept(listen_conn);
    if (!conn) {
        printf("Failed to accept connection\n");
        destroy_connection(listen_conn);
        close_logging();
        return 1;
    }
    
    printf("Connection established\n");
    
    
    if (is_chat_mode) {
        server_chat_mode(conn);
    } else {
        file_transfer_mode(conn);
    }
    
    destroy_connection(conn);
    destroy_connection(listen_conn);
    close_logging();
    return 0;
}