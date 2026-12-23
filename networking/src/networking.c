#define _GNU_SOURCE
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include "networking.h"

#define PORT_STRLEN 6
#define NET_ERROR_MESSAGE(p_err, code, p_msg, status)       \
error_message((p_err), (code), (p_msg), __LINE__, (status)) 

static void error_message(net_err_msg_t * p_err, int code, const char * p_msg,
int line, net_status_t status)
{
    if (NULL == p_err)
    {
        return;
    }

    //error already captured. secondary error found.
    if (NET_STATUS_OK != p_err->status)
    {
        uint32_t msg_sz = strlen(p_err->msg);
        snprintf(p_err->msg + msg_sz, ERR_MSG_LEN - msg_sz, " aux:[%s %d]",
        p_msg, code);

        p_err->auxiliary_code = code;
    }
    //no error captured.
    else 
    {
        snprintf(p_err->msg, ERR_MSG_LEN, "line:[%d] error:[%s %d]", line,
        p_msg, code);
        p_err->sys_code = code;
    }

    p_err->status = status;
}

static net_status_t ntop_helper(net_addr_t * p_addr, net_err_msg_t * p_err)
{
    if (NULL == p_addr)
    {
        return NET_STATUS_INVALID_ARGS;
    }

    errno = 0;
    if (NULL == inet_ntop(p_addr->version, &p_addr->addr, p_addr->ip_str,
    INET6_ADDRSTRLEN))
    {
        NET_ERROR_MESSAGE(p_err, errno, "inet_ntop()", NET_STATUS_SYSTEM);
        return NET_STATUS_SYSTEM;
    }

    return NET_STATUS_OK;
}

static net_status_t addrinfo_ntop_helper(const struct addrinfo * p_addrinfo,
char * out_buf, net_err_msg_t * p_err)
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
        NET_ERROR_MESSAGE(p_err, errno, "inet_ntop()", NET_STATUS_SYSTEM);
        return NET_STATUS_SYSTEM;
    } 
    return NET_STATUS_OK;
}

static net_status_t addr_constructor(struct addrinfo * p_addrinfo,
uint32_t port, net_ipver ip_version, net_addr_t * out_addr, net_err_msg_t * p_err)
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

    if (NET_STATUS_OK != addrinfo_ntop_helper(p_addrinfo,
    out_addr->ip_str, p_err))
    {
        return NET_STATUS_SYSTEM;
    }

    return NET_STATUS_OK;
}

static net_status_t addrinfo_helper (const char * host, uint16_t port,
net_socktype_t sock_type, net_ipver ip_version, bool local,
struct addrinfo ** pp_results, net_err_msg_t * p_err)
{
    if (NET_TCP > sock_type || NET_UDP < sock_type ||
        (NET_IPv4 != ip_version && NET_IPv6 != ip_version))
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
        NET_ERROR_MESSAGE(p_err, gai_status, "getaddrinfo()", NET_STATUS_GAI);
        return NET_STATUS_GAI;
    }

    return NET_STATUS_OK;
}
//Connects to the host automatically.
net_status_t net_resolve_host(const char * host, uint16_t port,
net_socktype_t sock_type, net_ipver ip_version, net_sock_t * p_sock,
net_err_msg_t * p_err)
{
    if (NULL == p_sock)
    {
        return NET_STATUS_INVALID_ARGS;
    }

    struct addrinfo *res, *p;
    sockfd_t fd_socket = INVALID_SOCKET;
    net_status_t return_status = NET_STATUS_OK;

    net_addr_t addr = (net_addr_t)
    {
        .ip_str = {0}, /* printable */
        .port = port, /* printable */
        .addr = {0},
        .addr_len = 0,
        .version = ip_version
    };
    
    //transfers ownership of addrinfo * res to caller.
    if (NET_STATUS_OK != (return_status = addrinfo_helper(host, port, sock_type,
    ip_version, false, &res, p_err)))
    {
        return return_status;
    }
    
    for (p = res; NULL != p; p = p->ai_next)
    {
        if ((int)ip_version == p->ai_family && (int)sock_type == p->ai_socktype)
        {
            fd_socket = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
            
            if (-1 == fd_socket)
            {
                NET_ERROR_MESSAGE(p_err, errno, "socket()", NET_STATUS_SYSTEM);
                return_status = NET_STATUS_SYSTEM;
                goto cleanup;
            }
            
            if (0 != connect(fd_socket, p->ai_addr, p->ai_addrlen))
            {
                if (-1 == close(fd_socket))
                {
                    NET_ERROR_MESSAGE(p_err, errno, "close()", NET_STATUS_SYSTEM);
                    return_status = NET_STATUS_SYSTEM;
                    goto cleanup;
                }

                continue;
            }
            else
            {
                net_status_t status = addr_constructor(p, port, ip_version, &addr, p_err);

                if (NET_STATUS_OK != status)
                {
                    return_status = status;
                    goto sock_cleanup;
                }

                if (-1 == fcntl(fd_socket, F_SETFL, O_NONBLOCK))
                {
                    NET_ERROR_MESSAGE(p_err, errno, "fcntl()", NET_STATUS_SYSTEM);
                    return_status = NET_STATUS_SYSTEM;
                    goto sock_cleanup;
                }

                *p_sock = (net_sock_t)
                {
                    .addr = addr,
                    .sock_type = sock_type,
                    .fd_sock = fd_socket,
                    .local = false,
                };

                return_status = NET_STATUS_OK;
                goto cleanup;
            }
        }
    }
    return_status = NET_STATUS_UNRESOLVED;
    NET_ERROR_MESSAGE(p_err, 0, "net_resolve() could not connect to addr",
    NET_STATUS_UNRESOLVED);

    goto cleanup;

    sock_cleanup:
        errno = 0;
        if (-1 == close(fd_socket))
        {
            NET_ERROR_MESSAGE(p_err, errno, "close()", NET_STATUS_SYSTEM);
        }
        
    cleanup:
        freeaddrinfo(res);
        return return_status;
}

net_status_t net_listen(const char * host, uint16_t port,
net_socktype_t sock_type, net_ipver ip_version, net_sock_t * p_sock,
uint32_t max_connections, net_err_msg_t * p_err)
{
    if (NULL == p_sock)
    {
        return NET_STATUS_INVALID_ARGS;
    }
    errno = 0;
    net_status_t return_status = NET_STATUS_OK;
    struct addrinfo * res = NULL;
    sockfd_t fd_socket = INVALID_SOCKET;
    net_addr_t addr = {0};

    if (NET_STATUS_OK != (return_status = addrinfo_helper(host, port, sock_type
    , ip_version, true, &res, p_err)))
    {
        return return_status;
    }

    if (NET_STATUS_OK != (return_status = addr_constructor(res, port, ip_version,
    &addr, p_err)))
    {
        freeaddrinfo(res);
        return return_status;
    }

    fd_socket = socket(res->ai_family, res->ai_socktype, res->ai_protocol);

    if (INVALID_SOCKET == fd_socket)
    {
        NET_ERROR_MESSAGE(p_err, errno, "socket()", NET_STATUS_SYSTEM);
        return_status = NET_STATUS_SYSTEM;
        goto cleanup;
    }

    if (0 != bind(fd_socket, (struct sockaddr *)&addr.addr, addr.addr_len))
    {
        NET_ERROR_MESSAGE(p_err, errno, "bind()", NET_STATUS_SYSTEM);
        goto sock_cleanup;
    }

    if (0 != listen(fd_socket, max_connections))
    {
        NET_ERROR_MESSAGE(p_err, errno, "listen()", NET_STATUS_SYSTEM);
        goto sock_cleanup;
    }

    if (-1 == fcntl(fd_socket, F_SETFL, O_NONBLOCK))
    {
        NET_ERROR_MESSAGE(p_err, errno, "fcntl()", NET_STATUS_SYSTEM);
        goto sock_cleanup;
    }

    int opt = 1;
    if (-1 == setsockopt(fd_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)))
    {
        NET_ERROR_MESSAGE(p_err, errno, "setsockopt()", NET_STATUS_SYSTEM);
        goto sock_cleanup;
    }

    *p_sock = (net_sock_t)
    {
        .addr = addr,
        .sock_type = sock_type,
        .fd_sock = fd_socket,
        .local = true,
    };

    cleanup:
        freeaddrinfo(res);
        return return_status;

    sock_cleanup:
        if (-1 == close(fd_socket))
        {
            NET_ERROR_MESSAGE(p_err, errno, "close()", NET_STATUS_SYSTEM);
        }

        freeaddrinfo(res);
        return NET_STATUS_SYSTEM;
}

net_status_t net_accept(net_sock_t * p_listener, net_sock_t * p_sock,
net_err_msg_t * p_err)
{
    if (NULL == p_sock || NULL == p_listener ||
    INVALID_SOCKET == p_listener->fd_sock || false == p_listener->local)
    {
        return NET_STATUS_INVALID_ARGS;
    }
    
    errno = 0;
    net_status_t return_status = NET_STATUS_OK;
    sockfd_t fd_sock = INVALID_SOCKET;
    net_addr_t addr = p_listener->addr;
    addr.addr_len = sizeof(struct sockaddr_storage);

    if (INVALID_SOCKET == (fd_sock = accept(p_listener->fd_sock,
    (struct sockaddr *)&addr.addr, &addr.addr_len)))
    {
        if (EWOULDBLOCK == errno || EAGAIN == errno)
        {
            return NET_STATUS_WOULDBLOCK;
        }
        else
        {
            NET_ERROR_MESSAGE(p_err, errno, "accept()", NET_STATUS_SYSTEM);
            return NET_STATUS_SYSTEM;
        }
    }
    
    if (NET_STATUS_OK != (return_status = ntop_helper(&addr, p_err)))
    {
        goto sock_cleanup;
    }

    if (-1 == fcntl(fd_sock, F_SETFL, O_NONBLOCK))
    {
        NET_ERROR_MESSAGE(p_err, errno, "fcntl()", NET_STATUS_SYSTEM);
        return_status = NET_STATUS_SYSTEM;
        goto sock_cleanup;
    }

    *p_sock = (net_sock_t)
    {
        .addr = addr,
        .sock_type = p_listener->sock_type,
        .fd_sock = fd_sock,
        .local = false
    };

    return return_status;

    sock_cleanup:
        if (-1 == close(fd_sock))
        {
            NET_ERROR_MESSAGE(p_err, errno, "close()", NET_STATUS_SYSTEM);
        }

        return return_status;
}

net_status_t net_connect(net_sock_t * p_sock, net_addr_t * p_addr,
net_err_msg_t * p_err)
{
    if (NULL == p_sock || NULL == p_addr)
    {
        return NET_STATUS_INVALID_ARGS;
    }
    
    errno = 0;

    if (-1 == connect(p_sock->fd_sock, (struct sockaddr *)&p_addr->addr,
    p_addr->addr_len))
    {
        if (EINPROGRESS == errno)
        {
            return NET_STATUS_WOULDBLOCK;
        }
        NET_ERROR_MESSAGE(p_err, errno, "connect()", NET_STATUS_SYSTEM);
        return NET_STATUS_SYSTEM;
    }

    return NET_STATUS_OK;
}

net_status_t net_send(net_sock_t * p_sock, void * p_payload, uint32_t len,
uint32_t * bytes_sent, net_err_msg_t * p_err)
{
    if (NULL == p_sock || NULL == p_payload || 0 == len || NULL == bytes_sent)
    {
        return NET_STATUS_INVALID_ARGS;
    }

    errno = 0;
    uint32_t total_sent = 0;
    uint32_t pending = len;
    int64_t sent = 0;

    while (total_sent < len)
    {
        sent = send(p_sock->fd_sock, (const void *)((uintptr_t)p_payload +
        total_sent), pending, MSG_DONTWAIT);

        if (0 == sent)
        {
            *bytes_sent = total_sent;
            return NET_STATUS_WOULDBLOCK;
        }

        if (-1 == sent)
        {
            if (EAGAIN == errno || EWOULDBLOCK == errno ||
            EINTR == errno)
            {
                *bytes_sent = total_sent;
                return NET_STATUS_WOULDBLOCK;
            }
            else
            {
                NET_ERROR_MESSAGE(p_err, errno, "send()", NET_STATUS_SYSTEM);

                if (-1 == close(p_sock->fd_sock))
                {
                    NET_ERROR_MESSAGE(p_err, errno, "close()", NET_STATUS_SYSTEM);
                    p_sock->fd_sock = INVALID_SOCKET;
                    return NET_STATUS_SYSTEM;
                }
                
                p_sock->fd_sock = INVALID_SOCKET;
                return NET_STATUS_SYSTEM;
            }
        }

        total_sent += sent;
        pending -= sent;
    }
        *bytes_sent = total_sent;
        return NET_STATUS_OK;
}

net_status_t net_recv(net_sock_t * p_sock, void * p_buffer, uint32_t bufflen,
uint32_t * bytes_recv, net_err_msg_t * p_err)
{
    if (NULL == p_sock || NULL == p_buffer || 0 == bufflen || NULL == bytes_recv)
    {
        return NET_STATUS_INVALID_ARGS;
    }

    errno = 0;
    int64_t recvd = 0;

    recvd = recv(p_sock->fd_sock, p_buffer, bufflen, MSG_DONTWAIT);

    if (-1 == recvd)
    {
        if (EAGAIN == errno || EWOULDBLOCK == errno || errno == EINTR)
        {
            *bytes_recv = 0;
            return NET_STATUS_WOULDBLOCK;
        }
        else 
        {
            sockfd_t fd = p_sock->fd_sock;
            p_sock->fd_sock = INVALID_SOCKET;

            NET_ERROR_MESSAGE(p_err, errno, "recv()", NET_STATUS_SYSTEM);

            if (-1 == close(fd))
            {
                NET_ERROR_MESSAGE(p_err, errno, "close()", NET_STATUS_SYSTEM);
                return NET_STATUS_SYSTEM;
            }


            return NET_STATUS_SYSTEM;
        }
    }
    *bytes_recv = (uint32_t)recvd;
    return NET_STATUS_OK;
}

net_status_t net_close(net_sock_t * p_sock, net_err_msg_t * p_err)
{
    if (NULL == p_sock || INVALID_SOCKET == p_sock->fd_sock)
    {
        return NET_STATUS_INVALID_ARGS;
    }

    sockfd_t fd = p_sock->fd_sock;
    p_sock->fd_sock = INVALID_SOCKET;

    if (-1 == close(fd))
    {
        NET_ERROR_MESSAGE(p_err, errno, "close()", NET_STATUS_SYSTEM);
        return NET_STATUS_SYSTEM;
    }

    return NET_STATUS_OK;
}