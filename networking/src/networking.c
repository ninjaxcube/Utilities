#define _GNU_SOURCE
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include "../include/networking.h"

#define MIN_PORT 0
#define MAX_PORT 65535
#define PORT_STRLEN 6

#define RETURN_ON_ERR(res) do { \
    if (NET_STATUS_OK != (res)) \
    {                           \
        return (res);           \
    }                           \
} while(0)

static void populate_error(int code, net_status_t status,
net_error_t * p_err, const char * p_msg)
{
    if (NULL == p_err)
    {
        return;
    }

    const char * msg = (NULL != p_msg) ? p_msg : "<null>";

    if (NET_STATUS_SYSTEM == status)
    {
        snprintf(p_err->msg, ERR_MSG_LEN, "errno: %s | %s",
        strerrordesc_np(code), msg);
    }
    else if (NET_STATUS_GAI == status)
    {
        snprintf(p_err->msg, ERR_MSG_LEN, "getaddrinfo(): %s | %s",
        gai_strerror(code), msg);
    }
    else 
    {
        snprintf(p_err->msg, ERR_MSG_LEN, "%s", msg);
    }
}

static net_status_t ntop_helper(const struct addrinfo * p_addrinfo,
char * out_buf, net_error_t * p_err)
{
    errno = 0;
    void * casted_addr = NULL;

    if (NET_IPv4 == p_addrinfo->ai_family)
    {
        casted_addr = &((struct sockaddr_in *)p_addrinfo->ai_addr)->sin_addr;
    }
    else if (NET_IPv6 == p_addrinfo->ai_family)
    {
        casted_addr = &((struct sockaddr_in6 *)p_addrinfo->ai_addr)->sin6_addr;
    }
    
    if (NULL == inet_ntop(p_addrinfo->ai_family, casted_addr, out_buf,
    INET6_ADDRSTRLEN))
    {
        populate_error(errno, NET_STATUS_SYSTEM, p_err, NULL);
        return NET_STATUS_SYSTEM;
    } 
    return NET_STATUS_OK;
}

static net_status_t addr_constructor(struct addrinfo * p_addrinfo,
uint32_t port, net_ipver ip_version, net_addr_t * out_addr, net_error_t * p_err)
{
   if (NULL == p_addrinfo || NULL == out_addr) 
   {
       return NET_STATUS_INVALID_ARGS;
   }
   
   errno = 0;

   *out_addr = (net_addr_t) 
   {
       .version = ip_version,
       .port = port,
       .addr_len = p_addrinfo->ai_addrlen,
       .ip_str = {0}
   };
    memcpy(&out_addr->addr, p_addrinfo->ai_addr, p_addrinfo->ai_addrlen);

   RETURN_ON_ERR(ntop_helper(p_addrinfo, out_addr->ip_str, p_err));
   return NET_STATUS_OK;
}

static net_status_t addrinfo_helper (const char * host, uint16_t port,
net_socktype_t sock_type, net_ipver ip_version, bool local,
struct addrinfo ** pp_results, net_error_t * p_err)
{
    if (NULL == host || NET_TCP > sock_type || NET_UDP < sock_type ||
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
    pp_results)))
    {
        populate_error(gai_status, NET_STATUS_GAI, p_err, NULL);
        return NET_STATUS_GAI;
    }

    return NET_STATUS_OK;
}

net_status_t net_resolve_host(const char * host, uint16_t port,
net_socktype_t sock_type, net_ipver ip_version, net_sock_t * p_sock,
net_error_t * p_err)
{
    if (NULL == p_sock)
    {
        return NET_STATUS_INVALID_ARGS;
    }

    struct addrinfo *res, *p;
    int fd_socket = -1;

    net_addr_t addr = (net_addr_t)
    {
        .ip_str = {0}, /* printable */
        .port = port, /* printable */
        .addr = {0},
        .addr_len = 0,
        .version = ip_version
    };

    RETURN_ON_ERR(addrinfo_helper(host, port, sock_type, ip_version, false,
    &res, p_err));
    
    for (p = res; NULL != p; p = p->ai_next)
    {
        if (ip_version == p->ai_family && sock_type == p->ai_socktype)
        {
            fd_socket = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
            
            if (-1 == fd_socket)
            {
                populate_error(errno, NET_STATUS_SYSTEM, p_err, "<failed socket creation>");
                return NET_STATUS_SYSTEM;
            }

            if (0 != connect(fd_socket, p->ai_addr, p->ai_addrlen))
            {
                close(fd_socket);
                continue;
            }
            else
            {
                net_status_t status = addr_constructor(p, port, ip_version, &addr, p_err);
                if (NET_STATUS_OK != status)
                {
                    freeaddrinfo(res);
                    return status;
                }

                *p_sock = (net_sock_t)
                {
                    .addr = addr,
                    .sock_type = sock_type,
                    .fd_sock = fd_socket,
                    .local = false,
                };
                freeaddrinfo(res);
                return NET_STATUS_OK;
            }
        }
    }
    return NET_STATUS_UNRESOLVED;
}
net_status_t net_listen(const char * host, uint16_t port,
net_socktype_t sock_type, net_ipver ip_version, net_sock_t * p_sock,
uint32_t max_connections, net_error_t * p_err)
{
    if (NULL == p_sock)
    {
        return NET_STATUS_INVALID_ARGS;
    }
    errno = 0;
    struct addrinfo * res = NULL;
    int fd_socket = -1;
    net_addr_t addr = {0};

    RETURN_ON_ERR(addrinfo_helper(host, port, sock_type, ip_version, true,
    &res, p_err));

    if (NET_STATUS_OK != addr_constructor(res, port, ip_version, &addr, p_err))
    {
        freeaddrinfo(res);
        return NET_STATUS_SYSTEM;
    }

    fd_socket = socket(res->ai_family, res->ai_socktype, res->ai_protocol);

    freeaddrinfo(res);

    if (-1 == fd_socket)
    {
        populate_error(errno, NET_STATUS_SYSTEM, p_err, "<failed socket creation>");
        return NET_STATUS_SYSTEM;
    }

    if (0 != bind(fd_socket, (struct sockaddr *)&addr.addr, addr.addr_len))
    {
        populate_error(errno, NET_STATUS_SYSTEM, p_err, "<cannot bind socket>");
        return NET_STATUS_SYSTEM;
    }

    if (0 != listen(fd_socket, max_connections))
    {
        populate_error(errno, NET_STATUS_SYSTEM, p_err, "<listen error>");
        return NET_STATUS_SYSTEM;
    }

    *p_sock = (net_sock_t)
    {
        .addr = addr,
        .sock_type = sock_type,
        .fd_sock = fd_socket,
        .local = true,
    };

    return NET_STATUS_OK;
}