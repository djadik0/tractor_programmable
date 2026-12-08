#include "tractor_pwm.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
TIM_TypeDef fake_tim1;
TIM_TypeDef fake_tim2;
TIM_TypeDef fake_tim3;
GPIO_TypeDef fake_gpioa;
static unsigned configured1, configured2, configured3;
static unsigned started1, started2, started3, iteration;
int firmware_main(void);
int main(void) { return firmware_main(); }
void test_error(void) { fputs("FAIL: Error_Handler\n", stderr); exit(1); }
void HAL_Init(void) {}
void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint32_t pins, GPIO_PinState state) { if (state == GPIO_PIN_SET) port->odr |= pins; else port->odr &= ~pins; }
void HAL_GPIO_Init(GPIO_TypeDef *port, GPIO_InitTypeDef *init) { (void)port; (void)init; }
int HAL_RCC_OscConfig(RCC_OscInitTypeDef *p) { (void)p; return HAL_OK; }
int HAL_RCC_ClockConfig(RCC_ClkInitTypeDef *p, uint32_t l) { (void)p; (void)l; return HAL_OK; }
int HAL_TIM_PWM_Init(TIM_HandleTypeDef *p) { p->Instance->arr = p->Init.Period; return HAL_OK; }
int HAL_TIMEx_MasterConfigSynchronization(TIM_HandleTypeDef *p, TIM_MasterConfigTypeDef *c) { (void)p; (void)c; return HAL_OK; }
int HAL_TIM_PWM_ConfigChannel(TIM_HandleTypeDef *p, TIM_OC_InitTypeDef *c, uint32_t ch) { (void)c; if (p->Instance == TIM1) configured1 |= 1U << ch; else if (p->Instance == TIM2) configured2 |= 1U << ch; else if (p->Instance == TIM3) configured3 |= 1U << ch; else assert(0); return HAL_OK; }
int HAL_TIMEx_ConfigBreakDeadTime(TIM_HandleTypeDef *p, TIM_BreakDeadTimeConfigTypeDef *c) { (void)p; (void)c; return HAL_OK; }
void HAL_TIM_MspPostInit(TIM_HandleTypeDef *p) { (void)p; }
int HAL_TIM_PWM_Start(TIM_HandleTypeDef *p, uint32_t ch) { if (p->Instance == TIM1) started1 |= 1U << ch; else if (p->Instance == TIM2) started2 |= 1U << ch; else if (p->Instance == TIM3) started3 |= 1U << ch; else assert(0); return HAL_OK; }
int HAL_TIM_PWM_Stop(TIM_HandleTypeDef *p, uint32_t ch) { (void)p; (void)ch; return HAL_OK; }

/* main.c is compiled with Tractor_Process renamed to this hook. */
void Test_Process(void) {
    if (iteration == 0) {
        assert(configured1 == 1 && configured2 == 1 && configured3 == 1);
        assert(started1 == 1 && started2 == 1 && started3 == 1);
        assert(fake_tim1.arr == 999 && fake_tim2.arr == 999 && fake_tim3.arr == 999);
        assert(fake_tim1.compare[0] == 0 && fake_tim2.compare[0] == 0 &&
               fake_tim3.compare[0] == 0);
        assert((fake_gpioa.odr & (GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 |
                                  GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_7)) == 0);
        Tractor_OnUartCommand(TRACTOR_CMD_DRIVE_FORWARD);
    }
    if (iteration == 2) {
        assert(fake_tim2.compare[0] == 700);
        assert((fake_gpioa.odr & (GPIO_PIN_1 | GPIO_PIN_2)) == GPIO_PIN_1);
        Tractor_OnUartCommand(TRACTOR_CMD_DRIVE_REVERSE);
    }
    if (iteration == 4) {
        assert(fake_tim2.compare[0] == 700);
        assert((fake_gpioa.odr & (GPIO_PIN_1 | GPIO_PIN_2)) == GPIO_PIN_2);
        Tractor_OnUartCommand(TRACTOR_CMD_BOOM_UP);
    }
    if (iteration == 6) {
        assert(fake_tim1.compare[0] == 700);
        assert((fake_gpioa.odr & (GPIO_PIN_3 | GPIO_PIN_4)) == GPIO_PIN_3);
        Tractor_OnUartCommand(TRACTOR_CMD_BOOM_DOWN);
    }
    if (iteration == 8) {
        assert(fake_tim1.compare[0] == 700);
        assert((fake_gpioa.odr & (GPIO_PIN_3 | GPIO_PIN_4)) == GPIO_PIN_4);
        Tractor_OnUartCommand(TRACTOR_CMD_BUCKET_UP);
    }
    if (iteration == 10) {
        assert(fake_tim3.compare[0] == 700);
        assert((fake_gpioa.odr & (GPIO_PIN_5 | GPIO_PIN_7)) == GPIO_PIN_5);
        Tractor_OnUartCommand(TRACTOR_CMD_BUCKET_DOWN);
    }
    if (iteration == 12) {
        assert(fake_tim3.compare[0] == 700);
        assert((fake_gpioa.odr & (GPIO_PIN_5 | GPIO_PIN_7)) == GPIO_PIN_7);
        Tractor_OnUartCommand(TRACTOR_CMD_STOP_ALL);
    }
    if (iteration == 14) {
        assert(fake_tim1.compare[0] == 0 && fake_tim2.compare[0] == 0 &&
               fake_tim3.compare[0] == 0);
        assert((fake_gpioa.odr & (GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 |
                                  GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_7)) == 0);
        puts("PASS: initialization, three PWM channels, direction commands and stop");
        exit(0);
    }
    ++iteration;
    Tractor_Process();
}
