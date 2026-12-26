// FreeRTOS integration for Cube projects. See port/README.md for prerequisites.
#include "stm32f4xx_hal.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "industrial.h"

extern I2C_HandleTypeDef hi2c1;
extern UART_HandleTypeDef huart2;
extern SPI_HandleTypeDef hspi1;
extern IWDG_HandleTypeDef hiwdg;
extern Reading sample_aht20(I2C_HandleTypeDef *, uint32_t);
extern void rs485_drive(int enabled);
extern void display_reading(SPI_HandleTypeDef *, Reading);
static QueueHandle_t latest, display;
static volatile uint32_t beat[3];
static uint8_t dma[128];

static void acquire(void *unused) {
    (void)unused;
    uint32_t sequence = 0;
    TickType_t start = xTaskGetTickCount();
    for (;;) {
        Reading r = sample_aht20(&hi2c1, ++sequence);
        xQueueOverwrite(latest, &r);
        xQueueOverwrite(display, &r);
        beat[0]++;
        vTaskDelayUntil(&start, pdMS_TO_TICKS(2000));
    }
}

static void screen(void *unused) {
    (void)unused;
    Reading r;
    for (;;) {
        if (xQueueReceive(display, &r, pdMS_TO_TICKS(3000)) == pdTRUE) {
            display_reading(&hspi1, r);
            beat[1]++;
        }
    }
}

// Dedicated circular RX DMA, 9600 8E1. TX is blocking through TC.
// A received frame is processed only after an observed idle interval.
static void serial(void *unused) {
    (void)unused;
    Ring q = {0};
    unsigned cursor = 0, used = 0;
    uint8_t frame[8], reply[15], byte;
    uint32_t last = 0;
    int reject = 0;
    if (HAL_UART_Receive_DMA(&huart2, dma, sizeof dma) != HAL_OK)
        for (;;) vTaskDelay(pdMS_TO_TICKS(1000));
    for (;;) {
        unsigned end = (sizeof dma - __HAL_DMA_GET_COUNTER(huart2.hdmarx)) % sizeof dma;
        while (cursor != end) {
            if (!put_byte(&q, dma[cursor])) reject = 1;
            cursor = (cursor + 1) % sizeof dma;
        }
        while (get_byte(&q, &byte)) {
            last = HAL_GetTick();
            if (used < sizeof frame) frame[used++] = byte;
            else reject = 1;
        }
        if (used && HAL_GetTick()-last >= 5) {
            Reading r = {0};
            xQueuePeek(latest, &r, 0);
            size_t n = reject ? 0 : respond(frame, used, r, reply);
            if (n) {
                rs485_drive(1);
                HAL_StatusTypeDef result = HAL_UART_Transmit(&huart2, reply, n, 50);
                rs485_drive(0);
                if (result != HAL_OK) for (;;) vTaskDelay(pdMS_TO_TICKS(1000));
            }
            used = 0; reject = 0;
        }
        beat[2]++;
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

static void supervise(void *unused) {
    (void)unused;
    uint32_t previous[3]={0};
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(3500));
        if (beat[0]!=previous[0] && beat[1]!=previous[1] && beat[2]!=previous[2]) {
            for (int i=0;i<3;i++) previous[i]=beat[i];
            HAL_IWDG_Refresh(&hiwdg);
        }
    }
}

// Call before starting the scheduler. On failure do not start a partial task set.
int monitor_start(void) {
    latest=xQueueCreate(1,sizeof(Reading));
    display=xQueueCreate(1,sizeof(Reading));
    return latest && display &&
        xTaskCreate(acquire,"sample",384,NULL,2,NULL)==pdPASS &&
        xTaskCreate(serial,"rtu",512,NULL,3,NULL)==pdPASS &&
        xTaskCreate(screen,"screen",384,NULL,1,NULL)==pdPASS &&
        xTaskCreate(supervise,"watch",256,NULL,4,NULL)==pdPASS;
}
