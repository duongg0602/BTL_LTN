#ifndef TCP_IP_H
#define TCP_IP_H

#include "sdkconfig.h"
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <errno.h>
#include <netdb.h> 
#include <arpa/inet.h>
#include "esp_netif.h"
#include "esp_log.h"

void tcp_client(void *pvParameters);

#endif