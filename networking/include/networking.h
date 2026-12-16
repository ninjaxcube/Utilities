#ifndef NETWORKING_H
#define NETWORKING_H
#include <stdbool.h>
#include <errno.h>
#include "../../containers/include/containers.h"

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
    NET_STATUS_FAILED_GAI = 2,
    NET_STATUS_FAILED_CALL = 3,
    NET_STATUS_INVALID_ADDRESS_FAMILY = EAFNOSUPPORT,
    NET_EXCEED_SIZE = ENOSPC,
} net_status_t;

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

net_status_t net_resolve_host(const char * host, uint16_t port,
net_socktype_t sock_type, net_ipver ip_version, net_sock_t * sock);

#endif