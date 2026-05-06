#include "global.h"

#define uart_buffer_size 1024

#define UART_PORT_NUM   UART_NUM_2
#define TXD_PIN         (GPIO_NUM_17)
#define RXD_PIN         (GPIO_NUM_16)

QueueHandle_t zmod_data_queue = NULL;

void uart_init(void){
    QueueHandle_t uart_queue;
    ESP_ERROR_CHECK(uart_driver_install(UART_PORT_NUM, uart_buffer_size, uart_buffer_size, 10, &uart_queue, 0));

    uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .rx_flow_ctrl_thresh = 0
    };
    ESP_ERROR_CHECK(uart_param_config(UART_PORT_NUM, &uart_config));

    ESP_ERROR_CHECK(uart_set_pin(UART_PORT_NUM, TXD_PIN, RXD_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    zmod_data_queue = xQueueCreate(10, sizeof(zmod_data_t));
}

uint8_t data[128] = {0};
void uart_recv(void *pvParameter){
    while(1){
        int length = 0;
        ESP_ERROR_CHECK(uart_get_buffered_data_len(UART_PORT_NUM, (size_t*)&length));
        if(length > 0){
            memset(data, 0, sizeof(data));
            int read_length = uart_read_bytes(UART_PORT_NUM, data, length, 100);
            data[read_length] = '\0';
            char *ptr;
            zmod_data_t zmod_data = {0};
            if ((ptr = strstr((char*)data, "T:")) != NULL) {
                zmod_data.T = atoi(ptr + 2);
            }
            if ((ptr = strstr((char*)data, "H:")) != NULL) {
                zmod_data.H = atoi(ptr + 2);
            }
            if ((ptr = strstr((char*)data, "CO2:")) != NULL) {
                zmod_data.CO2 = atoi(ptr + 4);
            }
            if ((ptr = strstr((char*)data, "IAQ:")) != NULL) {
                zmod_data.IAQ = atoi(ptr + 4);
            }
            if(zmod_data_queue != NULL){
                xQueueSend(zmod_data_queue, &zmod_data, pdMS_TO_TICKS(10));
            }
        }
        vTaskDelay(50 / portTICK_PERIOD_MS);
    }
}