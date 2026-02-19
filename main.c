#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"

#define UART_NUM UART_NUM_0
#define BUF_SIZE 256

float calculate(float num1, float num2, char operation) {
    switch(operation) {
        case '+':
            return num1 + num2;
        case '-':
            return num1 - num2;
        case '*':
            return num1 * num2;
        case '/':
            if(num2 != 0) {
                return num1 / num2;
            } else {
                printf("Error: Division by zero!\n");
                return 0;
            }
        default:
            printf("Error: Unknown operation!\n");
            return 0;
    }
}

void process_input(char *input) {
    float num1, num2;
    char operation;
    
    // Try to parse the input
    int result = sscanf(input, "%f %c %f", &num1, &operation, &num2);
    
    if(result != 3) {
        printf("Invalid input. Use format: number operator number\n");
        printf("Example: 10 + 5\n");
        return;
    }
    
    float answer = calculate(num1, num2, operation);
    printf("Result: %.2f %c %.2f = %.2f\n\n", num1, operation, num2, answer);
}

void uart_task(void *pvParameters) {
    uint8_t data[BUF_SIZE];
    char input_string[BUF_SIZE];
    int index = 0;
    
    printf("\n=== ESP32 Calculator ===\n");
    printf("Supported operations: + - * /\n");
    printf("Format: number operator number\n");
    printf("Example: 10 + 5\n");
    printf("Enter your calculation: ");
    fflush(stdout);
    
    while(1) {
        int len = uart_read_bytes(UART_NUM, data, 1, portMAX_DELAY);
        
        if(len > 0) {
            char received_char = (char)data[0];
            
            // Handle newline
            if(received_char == '\n' || received_char == '\r') {
                if(index > 0) {
                    input_string[index] = '\0';
                    printf("\n");
                    process_input(input_string);
                    printf("Enter your calculation: ");
                    fflush(stdout);
                    index = 0;
                }
            }
            // Handle regular characters
            else if(received_char >= 32 && received_char < 127) {
                if(index < BUF_SIZE - 1) {
                    input_string[index++] = received_char;
                    printf("%c", received_char);
                    fflush(stdout);
                }
            }
        }
    }
}

void app_main(void) {
    uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_APB,
    };

    uart_driver_install(UART_NUM, BUF_SIZE, 0, 0, NULL, 0);
    uart_param_config(UART_NUM, &uart_config);

    // Increased stack size from 2048 to 4096
    xTaskCreate(uart_task, "uart_task", 4096, NULL, 10, NULL);
}