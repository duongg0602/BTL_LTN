#ifndef GLOBAL_H
#define GLOBAL_H

#include "TCP_IP.h"
#include "BLE_WIFI.h"
#include "HTTP.h"
#include "uart.h"


extern QueueHandle_t zmod_data_queue;
typedef struct
{
    int T;
    int H;
    int CO2;
    int IAQ;
}zmod_data_t;

#endif