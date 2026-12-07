#include "tractor_pwm.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
TIM_TypeDef fake_tim1;
TIM_TypeDef fake_tim2;
GPIO_TypeDef fake_gpioa;
GPIO_TypeDef fake_gpiob;
GPIO_TypeDef fake_gpioc;
static unsigned configured1, configured2, started1, started2, iteration;
static unsigned led_toggles;
static uint32_t fake_tick;
int firmware_main(void);
int main(void) { return firmware_main(); }
void test_error(void) { fputs("FAIL: Error_Handler\n", stderr); exit(1); }
void HAL_Init(void) {}
uint32_t HAL_GetTick(void) { return fake_tick; }
void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint32_t pins, GPIO_PinState state) { if (state == GPIO_PIN_SET) port->odr |= pins; else port->odr &= ~pins; }
void HAL_GPIO_TogglePin(GPIO_TypeDef *port, uint32_t pins) { port->odr ^= pins; if (port == GPIOC && pins == GPIO_PIN_13) ++led_toggles; }
void HAL_GPIO_Init(GPIO_TypeDef *port, GPIO_InitTypeDef *init) {
    if (init->Mode == GPIO_MODE_INPUT && init->Pull == GPIO_PULLUP)
        port->idr |= init->Pin;
}
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *port, uint32_t pin) {
    return (port->idr & pin) != 0U ? GPIO_PIN_SET : GPIO_PIN_RESET;
}
int HAL_RCC_OscConfig(RCC_OscInitTypeDef *p) { (void)p; return HAL_OK; }
int HAL_RCC_ClockConfig(RCC_ClkInitTypeDef *p, uint32_t l) { (void)p; (void)l; return HAL_OK; }
int HAL_TIM_PWM_Init(TIM_HandleTypeDef *p) { p->Instance->arr = p->Init.Period; return HAL_OK; }
int HAL_TIMEx_MasterConfigSynchronization(TIM_HandleTypeDef *p, TIM_MasterConfigTypeDef *c) { (void)p; (void)c; return HAL_OK; }
int HAL_TIM_PWM_ConfigChannel(TIM_HandleTypeDef *p, TIM_OC_InitTypeDef *c, uint32_t ch) { (void)c; if (p->Instance == TIM1) configured1 |= 1U << ch; else if (p->Instance == TIM2) configured2 |= 1U << ch; else assert(0); return HAL_OK; }
int HAL_TIMEx_ConfigBreakDeadTime(TIM_HandleTypeDef *p, TIM_BreakDeadTimeConfigTypeDef *c) { (void)p; (void)c; return HAL_OK; }
void HAL_TIM_MspPostInit(TIM_HandleTypeDef *p) { (void)p; }
int HAL_TIM_PWM_Start(TIM_HandleTypeDef *p, uint32_t ch) { if (p->Instance == TIM1) started1 |= 1U << ch; else if (p->Instance == TIM2) started2 |= 1U << ch; else assert(0); return HAL_OK; }
int HAL_TIM_PWM_Stop(TIM_HandleTypeDef *p, uint32_t ch) { (void)p; (void)ch; return HAL_OK; }

/* main.c is compiled with Tractor_Process renamed to this hook. */
void Test_Process(void) {
    if (iteration == 0) {
        assert(configured1 == 1 && configured2 == 1 && started1 == 1 && started2 == 1);
        assert(fake_tim1.arr == 999 && fake_tim2.arr == 999);
        assert(fake_tim1.compare[0] == 0 && fake_tim2.compare[0] == 0);
        assert((fake_gpioa.odr & (GPIO_PIN_1 | GPIO_PIN_2)) == 0);
    }
    Tractor_Process();
    {
        static const TractorMotion expected[] = {
            TRACTOR_FORWARD, TRACTOR_STOPPED, TRACTOR_FORWARD,
            TRACTOR_STOPPED, TRACTOR_BACKWARD, TRACTOR_STOPPED,
            TRACTOR_FORWARD
        };
        static TractorMotion previous = TRACTOR_STOPPED;
        static unsigned transitions;
        const TractorMotion current = Tractor_GetOutputs().drive;

        if (current != previous) {
            assert(transitions < sizeof(expected) / sizeof(expected[0]));
            assert(current == expected[transitions]);
            ++transitions;
            previous = current;
        }

        /* Simulate a Hall trigger during forward motion, then remove the magnet. */
        if (current == TRACTOR_FORWARD && fake_tick >= 500U &&
            (fake_gpiob.idr & GPIO_PIN_5) != 0U) {
            fake_gpiob.idr &= ~GPIO_PIN_5;
        }
        if (current == TRACTOR_STOPPED && fake_tick >= 800U &&
            (fake_gpiob.idr & GPIO_PIN_5) == 0U) {
            fake_gpiob.idr |= GPIO_PIN_5;
        }

        if (current == TRACTOR_FORWARD) {
            assert(fake_tim2.compare[0] == 700);
            assert((fake_gpioa.odr & (GPIO_PIN_1 | GPIO_PIN_2)) == GPIO_PIN_1);
        } else if (current == TRACTOR_BACKWARD) {
            assert(fake_tim2.compare[0] == 700);
            assert((fake_gpioa.odr & (GPIO_PIN_1 | GPIO_PIN_2)) == GPIO_PIN_2);
        } else {
            assert(fake_tim2.compare[0] == 0);
            assert((fake_gpioa.odr & (GPIO_PIN_1 | GPIO_PIN_2)) == 0);
        }

        if (transitions == sizeof(expected) / sizeof(expected[0])) {
            assert(fake_tick >= 3000U);
            assert(led_toggles >= 12U);
            puts("PASS: motor cycle, Hall pause/resume and PC13 LED blink");
            exit(0);
        }
    }
    ++iteration;
    fake_tick += 10U;
}
