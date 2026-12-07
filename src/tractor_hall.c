#include "main.h"
#include "tractor_hall.h"

/* PB5 is one of the Hall-sensor GPIOs listed in the tractor schematic. */
/* KY-003 output is digital and active LOW when its magnetic switch triggers. */
#define TRACTOR_HALL_GPIO_PORT GPIOB
#define TRACTOR_HALL_GPIO_PIN  GPIO_PIN_5

void TractorHall_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();
    gpio.Pin = TRACTOR_HALL_GPIO_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(TRACTOR_HALL_GPIO_PORT, &gpio);
}

bool TractorHall_IsActive(void)
{
    return HAL_GPIO_ReadPin(TRACTOR_HALL_GPIO_PORT, TRACTOR_HALL_GPIO_PIN)
           == GPIO_PIN_RESET;
}
