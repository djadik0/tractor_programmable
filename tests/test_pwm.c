#include "tractor_pwm.h"
#include <assert.h>
#include <stdio.h>
static TIM_TypeDef registers[PWM_MOTOR_COUNT] = {
    {999, {0,0,0}}, {999, {0,0,0}}, {999, {0,0,0}}
};
static TIM_HandleTypeDef timers[PWM_MOTOR_COUNT] = {
    {.Instance = &registers[0]}, {.Instance = &registers[1]}, {.Instance = &registers[2]}
};
static TractorMotion dirs[PWM_MOTOR_COUNT];
static bool limits[TRACTOR_SENSOR_COUNT];
static unsigned starts;
int HAL_TIM_PWM_Start(TIM_HandleTypeDef *t, uint32_t c) { (void)t; (void)c; ++starts; return HAL_OK; }
int HAL_TIM_PWM_Stop(TIM_HandleTypeDef *t, uint32_t c) { (void)t; (void)c; return HAL_OK; }
static void direction(TractorMotor id, TractorMotion m) { dirs[id] = m; }
static void steering(TractorSteering s) { (void)s; }
static bool sensor(TractorSensor s) { return limits[s]; }
static void command(TractorCommand c) { Tractor_OnUartCommand(c); Tractor_Process(); Tractor_Process(); }
int main(void) {
    static const TractorPwmConfig config = {
        .motors = {
            {&timers[PWM_DRIVE], TIM_CHANNEL_1, 700},
            {&timers[PWM_BOOM], TIM_CHANNEL_1, 700},
            {&timers[PWM_BUCKET], TIM_CHANNEL_1, 700}
        },
        .set_direction = direction,
        .set_steering = steering,
        .sensor_active = sensor
    };
    assert(TractorPwm_Init(&config));
    assert(starts == 3 && registers[0].compare[0] == 0 &&
           registers[1].compare[0] == 0 && registers[2].compare[0] == 0);
    command(TRACTOR_CMD_DRIVE_FORWARD);
    assert(registers[PWM_DRIVE].compare[0] == 700 && dirs[PWM_DRIVE] == TRACTOR_FORWARD);
    command(TRACTOR_CMD_DRIVE_REVERSE);
    assert(registers[PWM_DRIVE].compare[0] == 700 && dirs[PWM_DRIVE] == TRACTOR_BACKWARD);
    command(TRACTOR_CMD_BOOM_UP);
    assert(registers[PWM_BOOM].compare[0] == 700 && dirs[PWM_BOOM] == TRACTOR_FORWARD);
    limits[TRACTOR_SENSOR_BOOM_UPPER] = true;
    Tractor_OnGpioEvent(TRACTOR_SENSOR_BOOM_UPPER);
    Tractor_Process(); Tractor_Process();
    assert(registers[PWM_BOOM].compare[0] == 0);
    command(TRACTOR_CMD_BOOM_DOWN);
    assert(registers[PWM_BOOM].compare[0] == 700 && dirs[PWM_BOOM] == TRACTOR_BACKWARD);
    command(TRACTOR_CMD_BUCKET_UP);
    assert(registers[PWM_BUCKET].compare[0] == 700 && dirs[PWM_BUCKET] == TRACTOR_FORWARD);
    command(TRACTOR_CMD_BUCKET_DOWN);
    assert(registers[PWM_BUCKET].compare[0] == 700 && dirs[PWM_BUCKET] == TRACTOR_BACKWARD);
    command(TRACTOR_CMD_STOP_ALL);
    assert(registers[PWM_DRIVE].compare[0] == 0 && registers[PWM_BOOM].compare[0] == 0 &&
           registers[PWM_BUCKET].compare[0] == 0);
    puts("PASS: three motor channels, commands, limit, reverse and stop");
    return 0;
}
