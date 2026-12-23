#include <stdio.h>
#include "networking.h"
#define BUFLEN 512

#define WRAP_ERROR(func) \
do \
{ \
    if (NET_STATUS_OK != (func)) \
    { \
        fprintf(stderr, err_msg.msg, "%s\n"); \
        return -1; \
    } \
} while(0)

int main(int argc, char ** argv)
{
    net_sock_t sockie = {0};
    net_sock_t client = {0};
    net_err_msg_t err_msg = {0};
    uint8_t buf[BUFLEN] = {0};

    WRAP_ERROR(net_listen( NULL, 6666, NET_TCP, NET_IPv4, &sockie,10,
    &err_msg));

    uint32_t recieved = 0;
    net_status_t status = NET_STATUS_OK;

    do
    {
        status = net_accept(&sockie, &client, &err_msg);
    } while (NET_STATUS_WOULDBLOCK == status);

    if (NET_STATUS_SYSTEM == status)
    {
        fprintf(stderr, "%s\n", err_msg.msg);
        return -1;
    }

    do 
    {   
        status = net_recv(&client, buf, BUFLEN, &recieved, &err_msg);
    } while(NET_STATUS_SYSTEM != status && NET_STATUS_OK != status);

    printf("recieved: [%s]\n", buf);

    net_close(&sockie, &err_msg);

    return 0;
}