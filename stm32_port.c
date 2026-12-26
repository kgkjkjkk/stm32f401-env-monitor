// Cube project adapter. Initialize I2C and calibrate the sensor before sampling.
#include "stm32f4xx_hal.h"
#include "monitor.h"

enum { AHT_ADDR = 0x38 << 1, IO_MS = 30 };

static int trigger(void *ctx) {
    uint8_t cmd[] = {0xac, 0x33, 0x00};
    return HAL_I2C_Master_Transmit(ctx, AHT_ADDR, cmd, sizeof cmd, IO_MS) != HAL_OK;
}

static int receive(void *ctx, uint8_t frame[7]) {
    return HAL_I2C_Master_Receive(ctx, AHT_ADDR, frame, 7, IO_MS) != HAL_OK;
}

Reading sample_aht20(I2C_HandleTypeDef *i2c, uint32_t sequence) {
    const Bus bus = {i2c, trigger, HAL_Delay, receive};
    return sample(&bus, sequence);
}
