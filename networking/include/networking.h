#ifndef NETWORKING_H
#define NETWORKING_H
#include <stdbool.h>
#include <stdint.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "../../containers/include/containers.h"

#define ERR_MSG_LEN 256

typedef enum net_socktype
{
    NET_TCP = SOCK_STREAM,
    NET_UDP = SOCK_DGRAM
} net_socktype_t;

typedef enum net_ipversion
{
    NET_IPv4 = AF_INET,
    NET_IPv6 = AF_INET6
} net_ipver;

typedef enum net_status
{
    NET_STATUS_OK = 0,
    NET_STATUS_INVALID_ARGS = 1,
    NET_STATUS_SYSTEM = 3,
    NET_STATUS_GAI = 4,
    NET_STATUS_UNRESOLVED = 5
} net_status_t;

typedef struct net_error
{
    int code;
    char msg[ERR_MSG_LEN];
} net_error_t;

typedef struct net_addr
{
    net_ipver version;
    uint16_t port;
    socklen_t addr_len;
    struct sockaddr_storage addr;
    char ip_str[INET6_ADDRSTRLEN];
} net_addr_t;

typedef struct net_sock
{
    net_addr_t addr;
    net_socktype_t sock_type;
    int fd_sock;
    bool local;
} net_sock_t;

#endif