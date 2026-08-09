#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/tcp.h>
#include <netinet/in.h>
#include <sys/epoll.h>
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/sha.h>
#include <openssl/evp.h>
#include "database.h"

#define MAX_EVENTS 10
#define BUFFER_SIZE 8192
#define MAX_CLIENTS 1024

// Simple mapping from File Descriptor to SSL Object
SSL *client_ssl[MAX_CLIENTS] = {NULL};

// Helper: Make a socket non-blocking
void set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) return;
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

// Helper: Load TLS Certificates
void configure_context(SSL_CTX *ctx, const char *cert_file, const char *key_file) {
    if (SSL_CTX_use_certificate_file(ctx, cert_file, SSL_FILETYPE_PEM) <= 0) {
        ERR_print_errors_fp(stderr);
        exit(EXIT_FAILURE);
    }
    if (SSL_CTX_use_PrivateKey_file(ctx, key_file, SSL_FILETYPE_PEM) <= 0) {
        ERR_print_errors_fp(stderr);
        exit(EXIT_FAILURE);
    }
}

// Helper: Send correctly framed WebSocket messages from Server to Client
void send_ws_string(SSL *ssl, const char *msg) {
    size_t len = strlen(msg);
    unsigned char header[10];
    int header_len = 0;
    
    header[0] = 0x81; // FIN bit + Text frame
    if (len <= 125) {
        header[1] = len;
        header_len = 2;
    } else if (len <= 65535) {
        header[1] = 126;
        header[2] = (len >> 8) & 0xFF;
        header[3] = len & 0xFF;
        header_len = 4;
    }
    
    SSL_write(ssl, header, header_len);
    SSL_write(ssl, msg, len);
}

// Function to process the WebSocket Handshake
int handle_ws_handshake(SSL *ssl, const char *http_request) {
    char *key_start = strstr(http_request, "Sec-WebSocket-Key: ");
    if (!key_start) return 0; 
    
    key_start += 19; 
    char *key_end = strchr(key_start, '\r');
    if (!key_end) return 0;

    char ws_key[256] = {0};
    strncpy(ws_key, key_start, key_end - key_start);

    const char *magic = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    char combined[512];
    snprintf(combined, sizeof(combined), "%s%s", ws_key, magic);

    unsigned char hash[SHA_DIGEST_LENGTH];
    SHA1((const unsigned char *)combined, strlen(combined), hash);

    char b64_hash[128];
    EVP_EncodeBlock((unsigned char *)b64_hash, hash, SHA_DIGEST_LENGTH);

    char response[512];
    snprintf(response, sizeof(response),
             "HTTP/1.1 101 Switching Protocols\r\n"
             "Upgrade: websocket\r\n"
             "Connection: Upgrade\r\n"
             "Sec-WebSocket-Accept: %s\r\n\r\n", b64_hash);

    SSL_write(ssl, response, strlen(response));
    printf("\n[SUCCESS] WebSocket Handshake Complete!\n");
    return 1;
}

// Function to Unmask incoming WebSocket Frames
void handle_ws_frame(unsigned char *buffer, int bytes_read, char *output) {
    if (bytes_read < 6) {
        output[0] = '\0';
        return; 
    }

    int opcode = buffer[0] & 0x0F; 
    int is_masked = (buffer[1] & 0x80); 
    int payload_len = buffer[1] & 0x7F; 

    if (!is_masked) {
        printf("[WARNING] Received unmasked frame from client. Dropping.\n");
        strcpy(output, "UNMASKED_FRAME_DROPPED");
        return;
    }

    int mask_offset = 2;
    if (payload_len == 126) {
        payload_len = (buffer[2] << 8) | buffer[3];
        mask_offset = 4;
    } else if (payload_len == 127) {
        mask_offset = 10;
    }

    unsigned char masking_key[4];
    for (int i = 0; i < 4; i++) {
        masking_key[i] = buffer[mask_offset + i];
    }

    int data_offset = mask_offset + 4;
    for (int i = 0; i < payload_len; i++) {
        output[i] = buffer[data_offset + i] ^ masking_key[i % 4];
    }
    output[payload_len] = '\0'; 
    
    if (opcode == 0x8) {
        printf("[INFO] Received WebSocket Close Frame.\n");
        strcpy(output, "CLIENT_DISCONNECT");
    }
}

int main(int argc, char *argv[]) {
    if (argc < 5) {
        printf("Usage: %s <Port> <DB_Path> <Cert_Path> <Key_Path>\n", argv[0]);
        return 1;
    }

    int port = atoi(argv[1]);
    char *db_path = argv[2];
    char *cert_path = argv[3];
    char *key_path = argv[4];

    if (!init_db(db_path)) exit(1);
    log_event("SYSTEM", "SECURE_SERVER_STARTUP");

    SSL_library_init();
    OpenSSL_add_all_algorithms();
    SSL_load_error_strings();
    const SSL_METHOD *method = TLS_server_method();
    SSL_CTX *ctx = SSL_CTX_new(method);
    if (!ctx) {
        ERR_print_errors_fp(stderr);
        exit(EXIT_FAILURE);
    }
    configure_context(ctx, cert_path, key_path);
    printf("TLS Context initialized securely.\n");

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    setsockopt(server_fd, SOL_SOCKET, SO_KEEPALIVE, &opt, sizeof(opt));
    setsockopt(server_fd, IPPROTO_TCP, TCP_NODELAY, &opt, sizeof(opt));

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        exit(1);
    }
    if (listen(server_fd, 10) < 0) {
        perror("Listen failed");
        exit(1);
    }

    int epoll_fd = epoll_create1(0);
    struct epoll_event event, events[MAX_EVENTS];
    event.events = EPOLLIN; 
    event.data.fd = server_fd;
    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &event);

    printf("Secure Server listening on port %d...\n", port);

    while (1) {
        int n_fds = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);
        for (int i = 0; i < n_fds; i++) {
            
            if (events[i].data.fd == server_fd) {
                struct sockaddr_in client_addr;
                socklen_t client_len = sizeof(client_addr);
                int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
                
                if (client_fd < 0 || client_fd >= MAX_CLIENTS) {
                    if (client_fd >= 0) close(client_fd);
                    continue; 
                }

                char *ip = inet_ntoa(client_addr.sin_addr);
                printf("\n--- New TCP Connection from %s ---\n", ip);

                SSL *ssl = SSL_new(ctx);
                SSL_set_fd(ssl, client_fd);

                printf("Performing TLS Handshake...\n");
                int accept_status = SSL_accept(ssl);
                
                if (accept_status <= 0) {
                    printf("[ERROR] TLS Handshake Failed (Code: %d)\n", accept_status);
                    ERR_print_errors_fp(stderr);
                    log_event(ip, "TLS_HANDSHAKE_FAILED");
                    SSL_free(ssl);
                    close(client_fd);
                } else {
                    printf("[SUCCESS] Secure peer connected!\n");
                    log_event(ip, "SECURE_PEER_CONNECTED");

                    client_ssl[client_fd] = ssl; 
                    set_nonblocking(client_fd);
                    
                    event.events = EPOLLIN | EPOLLET; 
                    event.data.fd = client_fd;
                    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &event);
                }
            } else {
                int fd = events[i].data.fd;
                SSL *ssl = client_ssl[fd];
                char buffer[BUFFER_SIZE];
                
                int bytes_read = SSL_read(ssl, buffer, sizeof(buffer) - 1);
                
                if (bytes_read <= 0) {
                    int err = SSL_get_error(ssl, bytes_read);
                    if (err == SSL_ERROR_WANT_READ || err == SSL_ERROR_WANT_WRITE) continue;
                    
                    printf("\n[DISCONNECT] Secure client on FD %d disconnected.\n", fd);
                    log_event("PEER", "SECURE_DISCONNECT");
                    epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, NULL);
                    SSL_free(ssl);
                    close(fd);
                    client_ssl[fd] = NULL;
                } else {
                    if (strncmp(buffer, "GET", 3) == 0 && strstr(buffer, "Upgrade: websocket")) {
                        printf("\n[INFO] Received WebSocket Upgrade Request\n");
                        if (handle_ws_handshake(ssl, buffer)) {
                            log_event("PEER", "WEBSOCKET_UPGRADED");
                        }
                    } else {
                        char unmasked_data[BUFFER_SIZE];
                        handle_ws_frame((unsigned char*)buffer, bytes_read, unmasked_data);
                        
                        if (strcmp(unmasked_data, "CLIENT_DISCONNECT") == 0) {
                            printf("\n[INFO] Client politely closed the WebSocket.\n");
                            log_event("PEER", "WS_CLOSED_POLITELY");
                            epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, NULL);
                            SSL_free(ssl);
                            close(fd);
                            client_ssl[fd] = NULL;
                        } else if (strcmp(unmasked_data, "UNMASKED_FRAME_DROPPED") != 0 && unmasked_data[0] != '\0') {
                            printf("\n[WEBSOCKET] -> Broadcasting WebRTC data to other peers...\n");
                            log_event("PEER", "SIGNALING_DATA_BROADCAST");
                            
                            // Broadcast the data to all OTHER connected clients
                            for (int j = 0; j < MAX_CLIENTS; j++) {
                                if (client_ssl[j] != NULL && j != fd) {
                                    send_ws_string(client_ssl[j], unmasked_data);
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    SSL_CTX_free(ctx);
    close(server_fd);
    return 0;
}
