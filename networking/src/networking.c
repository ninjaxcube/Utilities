#include <stddef.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include "../include/networking.h"

#define MIN_PORT 0
#define MAX_PORT 65535
#define PORT_STRLEN 6

static int net_resolve_helper(const char * host, uint16_t port,
net_socktype_t sock_type, net_ipver ip_version, bool local,
struct addrinfo ** pp_results)
{
    if (NULL == host || MIN_PORT > port || MAX_PORT < port ||
        NET_TCP > sock_type || NET_UDP < sock_type ||
        INET6_ADDRSTRLEN < strlen(host) || NET_IPv4 > ip_version ||
        NET_IPv6 < ip_version)
        {
            return NET_STATUS_INVALID_ARGS;
        }

    int gai_status = 0;
    char port_str[PORT_STRLEN] = {0};
    struct addrinfo hints;
    
    snprintf(port_str, PORT_STRLEN, "%d", port);
    memset(&hints, 0, sizeof(hints));

    hints.ai_family = ip_version;
    hints.ai_socktype = sock_type;
    hints.ai_flags = local ? AI_PASSIVE : 0;

    if (NET_STATUS_OK != (gai_status = getaddrinfo(host, port_str, &hints,
    *pp_results)))
    {
        return NET_STATUS_FAILED_GAI;
    }
}

net_status_t net_resolve_host(const char * host, uint16_t port,
net_socktype_t sock_type, net_ipver ip_version, net_sock_t * sock)
{
    struct addrinfo *res, *p;
    net_status_t status = NET_STATUS_OK;
    int fd_socket = -1;

    net_addr_t addr = 
    {
        .ip_str = {0}, /* printable */
        .port = port, /* printable */
        .addr = {0},
        .addr_len = 0,
        .version = ip_version
    };

    status = net_resolve_helper(host, port, sock_type, ip_version, false, &res);

    if (NET_STATUS_OK != status)
    {
        return status;
    }
    

    for (p = res; NULL != p; p->ai_next)
    {
        if (ip_version == p->ai_family)
        {
            fd_socket = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
            
            if (0 != connect(fd_socket, p->ai_addr, p->ai_addrlen))
            {
                continue;
            }
            else
            {
                memcpy(&addr.addr, p->ai_addr, p->ai_addrlen);
                addr.addr_len = p->ai_addrlen;
                addr.version = ip_version;
                /* converting address to string for the ip_str field
                   populating the net_addr_t struct to be returned
                   freeing res
                */
            }
        }
    }

}
