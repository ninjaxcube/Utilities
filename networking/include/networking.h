#ifndef NETWORKING_H
#define NETWORKING_H
#include <stdbool.h>
#include <stdint.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define ERR_MSG_LEN 256
#define INVALID_SOCKET (-1)

typedef int sockfd_t;

typedef enum net_socktype_t
{
    NET_TCP = SOCK_STREAM,
    NET_UDP = SOCK_DGRAM
} net_socktype_t;

typedef enum net_ipversion_t
{
    NET_IPv4 = AF_INET,
    NET_IPv6 = AF_INET6
} net_ipver;

typedef enum net_status_t
{
    NET_STATUS_OK = 0,
    NET_STATUS_INVALID_ARGS = 1,
    NET_STATUS_SYSTEM = 3,
    NET_STATUS_GAI = 4,
    NET_STATUS_UNRESOLVED = 5,
    NET_STATUS_WOULDBLOCK = 6,
} net_status_t;

typedef struct net_error
{
    int sys_code;
    int auxiliary_code;
    net_status_t status;
    char msg[ERR_MSG_LEN];
} net_err_msg_t;

typedef struct net_addr_t
{
    net_ipver version;
    uint16_t port;
    socklen_t addr_len;
    struct sockaddr_storage addr;
    char ip_str[INET6_ADDRSTRLEN];
} net_addr_t;

typedef struct net_sock_t
{
    net_addr_t addr;
    net_socktype_t sock_type;
    sockfd_t fd_sock;
    bool local;
} net_sock_t;

net_status_t net_resolve_host(const char * host, uint16_t port,
net_socktype_t sock_type, net_ipver ip_version, net_sock_t * p_sock,
net_err_msg_t * p_err);

net_status_t net_listen(const char * host, uint16_t port,
net_socktype_t sock_type, net_ipver ip_version, net_sock_t * p_sock,
uint32_t max_connections, net_err_msg_t * p_err);

net_status_t net_accept(net_sock_t * p_listener, net_sock_t * p_sock,
net_err_msg_t * p_err);

net_status_t net_connect(net_sock_t * p_sock, net_addr_t * p_addr,
net_err_msg_t * p_err);

net_status_t net_send(net_sock_t * p_sock, void * p_payload, uint32_t len,
uint32_t * bytes_sent, net_err_msg_t * p_err);

net_status_t net_recv(net_sock_t * p_sock, void * p_buffer, uint32_t bufflen,
uint32_t * bytes_recv, net_err_msg_t * p_err);

net_status_t net_close(net_sock_t * p_sock, net_err_msg_t * p_err);

#endif