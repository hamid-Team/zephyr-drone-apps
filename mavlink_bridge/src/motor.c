#include <zephyr/kernel.h>
#include "motor.h"
#include <zephyr/sys/util.h>
#include <stm32f3xx_ll_bus.h>   // for clock enable macros

float motor[4] = {0};

void motor_init(const struct device *pwm_dev)
{
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM3);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOB);

    GPIOA->MODER = (GPIOA->MODER & ~(3 << 12)) | (2 << 12);   // PA6
    GPIOA->MODER = (GPIOA->MODER & ~(3 << 14)) | (2 << 14);   // PA7
    GPIOB->MODER = (GPIOB->MODER & ~(3 << 0)) | (2 << 0);     // PB0
    GPIOB->MODER = (GPIOB->MODER & ~(3 << 2)) | (2 << 2);     // PB1

    GPIOA->OSPEEDR = (GPIOA->OSPEEDR & ~(3 << 12)) | (3 << 12);
    GPIOA->OSPEEDR = (GPIOA->OSPEEDR & ~(3 << 14)) | (3 << 14);
    GPIOB->OSPEEDR = (GPIOB->OSPEEDR & ~(3 << 0)) | (3 << 0);
    GPIOB->OSPEEDR = (GPIOB->OSPEEDR & ~(3 << 2)) | (3 << 2);

    GPIOA->PUPDR &= ~(3 << 12);
    GPIOA->PUPDR &= ~(3 << 14);
    GPIOB->PUPDR &= ~(3 << 0);
    GPIOB->PUPDR &= ~(3 << 2);

    GPIOA->AFR[0] = (GPIOA->AFR[0] & ~(0xF << 24)) | (2 << 24);  // PA6
    GPIOA->AFR[0] = (GPIOA->AFR[0] & ~(0xF << 28)) | (2 << 28);  // PA7
    GPIOB->AFR[0] = (GPIOB->AFR[0] & ~(0xF << 0)) | (2 << 0);    // PB0
    GPIOB->AFR[0] = (GPIOB->AFR[0] & ~(0xF << 4)) | (2 << 4);    // PB1

    TIM3->PSC = 71;
    TIM3->ARR = 19999;
    TIM3->CCMR1 = (TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1M_2) |
                  (TIM_CCMR1_OC2M_1 | TIM_CCMR1_OC2M_2);
    TIM3->CCMR2 = (TIM_CCMR2_OC3M_1 | TIM_CCMR2_OC3M_2) |
                  (TIM_CCMR2_OC4M_1 | TIM_CCMR2_OC4M_2);
    TIM3->CCMR1 |= TIM_CCMR1_OC1PE | TIM_CCMR1_OC2PE;
    TIM3->CCMR2 |= TIM_CCMR2_OC3PE | TIM_CCMR2_OC4PE;
    TIM3->CCER = TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC3E | TIM_CCER_CC4E;

    TIM3->CCR1 = 1000;
    TIM3->CCR2 = 1000;
    TIM3->CCR3 = 1000;
    TIM3->CCR4 = 1000;

    TIM3->CR1 = TIM_CR1_CEN;

    printk("motor_init: TIM3 PWM configured (50 Hz, 1-2 ms pulses)\n");
    printk("Pins: PA6, PA7, PB0, PB1 set to AF2 (TIM3)\n");
}

void mix_motors(float roll, float pitch, float yaw, float throttle)
{
    float m1 = throttle - roll - pitch + yaw;
    float m2 = throttle - roll + pitch - yaw;
    float m3 = throttle + roll + pitch + yaw;
    float m4 = throttle + roll - pitch - yaw;

    motor[0] = CLAMP(m1, 0.0f, 1.0f);
    motor[1] = CLAMP(m2, 0.0f, 1.0f);
    motor[2] = CLAMP(m3, 0.0f, 1.0f);
    motor[3] = CLAMP(m4, 0.0f, 1.0f);
}

void update_motors(void)
{
    TIM3->CCR1 = 1000 + (uint32_t)(motor[0] * 1000);
    TIM3->CCR2 = 1000 + (uint32_t)(motor[1] * 1000);
    TIM3->CCR3 = 1000 + (uint32_t)(motor[2] * 1000);
    TIM3->CCR4 = 1000 + (uint32_t)(motor[3] * 1000);
}
