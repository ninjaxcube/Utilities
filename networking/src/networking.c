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

static net_status_t addr_constructor(struct addrinfo * addrinfo, uint32_t port,
net_ipver ip_version, net_addr_t * out_addr)
{
   if (NULL == addrinfo || MIN_PORT > port || MAX_PORT < port ||
    NULL == out_addr) 
   {
       return NET_STATUS_INVALID_ARGS;
   }

   *out_addr = (net_addr_t)
   {
       .version = ip_version,
       .port = port,
       .addr_len = addrinfo->ai_addrlen,
       .addr = addrinfo->ai_addr,
       .ip_str = {0}
   };

   return ntop_helper(addrinfo, out_addr->ip_str);

}
static net_status_t ntop_helper( const struct addrinfo * p, char * out_buf)
{
    void * casted_addr = NULL;

    if (NET_IPv4 == p->ai_family)
    {
        casted_addr = &((struct sockaddr_in *)&p->ai_addr)->sin_addr;
    }
    else if (NET_IPv6 == p->ai_family)
    {
        casted_addr = &((struct sockaddr_in6 *)&p->ai_addr)->sin6_addr;
    }
    
    return inet_ntop(p->ai_family, casted_addr, out_buf, p->ai_addrlen);
}

static int resolve_helper(const char * host, uint16_t port,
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

    return NET_STATUS_OK;
}

net_status_t net_resolve_host(const char * host, uint16_t port,
net_socktype_t sock_type, net_ipver ip_version, net_sock_t * p_sock)
{
    if (NULL == p_sock)
    {
        return NET_STATUS_INVALID_ARGS;
    }

    struct addrinfo *res, *p;
    net_status_t status = NET_STATUS_OK;
    int fd_socket = -1;

    net_addr_t addr = (net_addr_t)
    {
        .ip_str = {0}, /* printable */
        .port = port, /* printable */
        .addr = {0},
        .addr_len = 0,
        .version = ip_version
    };

    status = resolve_helper(host, port, sock_type, ip_version, false, &res);

    if (NET_STATUS_OK != status)
    {
        return status;
    }
    
    for (p = res; NULL != p; p->ai_next)
    {
        if (ip_version == p->ai_family && sock_type == p->ai_socktype)
        {
            fd_socket = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
            
            if (0 != connect(fd_socket, p->ai_addr, p->ai_addrlen))
            {
                close(fd_socket);
                continue;
            }
            else
            {
                if (NET_STATUS_OK != addr_constructor(p, port, ip_version, &addr))
                {
                    return NET_STATUS_FAILED_CALL;
                }

                freeaddrinfo(res);

                *p_sock = (net_sock_t)
                {
                    .addr = addr,
                    .sock_type = sock_type,
                    .fd_sock = fd_socket,
                    .local = false,
                };
                
                return NET_STATUS_OK;
            }
        }
    }
    return NET_STATUS_INVALID_ADDRESS_FAMILY;
}
