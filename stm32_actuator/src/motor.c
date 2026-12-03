#include <zephyr/kernel.h>
#include "motor.h"
#include <stm32f3xx_ll_bus.h>   // clock enable macros

void motor_init(const struct device *pwm_dev)
{
    // Enable TIM3 and GPIO clocks
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM3);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOB);

    // Configure GPIOs as Alternate Function 2 (TIM3)
    GPIOA->MODER = (GPIOA->MODER & ~(3 << 12)) | (2 << 12);   // PA6
    GPIOA->MODER = (GPIOA->MODER & ~(3 << 14)) | (2 << 14);   // PA7
    GPIOB->MODER = (GPIOB->MODER & ~(3 << 0))  | (2 << 0);    // PB0
    GPIOB->MODER = (GPIOB->MODER & ~(3 << 2))  | (2 << 2);    // PB1

    // Set high speed
    GPIOA->OSPEEDR = (GPIOA->OSPEEDR & ~(3 << 12)) | (3 << 12);
    GPIOA->OSPEEDR = (GPIOA->OSPEEDR & ~(3 << 14)) | (3 << 14);
    GPIOB->OSPEEDR = (GPIOB->OSPEEDR & ~(3 << 0))  | (3 << 0);
    GPIOB->OSPEEDR = (GPIOB->OSPEEDR & ~(3 << 2))  | (3 << 2);

    // Disable pull-up/down
    GPIOA->PUPDR &= ~(3 << 12);
    GPIOA->PUPDR &= ~(3 << 14);
    GPIOB->PUPDR &= ~(3 << 0);
    GPIOB->PUPDR &= ~(3 << 2);

    // Set alternate function AF2 for TIM3
    GPIOA->AFR[0] = (GPIOA->AFR[0] & ~(0xF << 24)) | (2 << 24); // PA6
    GPIOA->AFR[0] = (GPIOA->AFR[0] & ~(0xF << 28)) | (2 << 28); // PA7
    GPIOB->AFR[0] = (GPIOB->AFR[0] & ~(0xF << 0))  | (2 << 0);  // PB0
    GPIOB->AFR[0] = (GPIOB->AFR[0] & ~(0xF << 4))  | (2 << 4);  // PB1

    // TIM3 configuration: 72 MHz / (71+1) = 1 MHz, ARR=19999 -> 50 Hz
    TIM3->PSC = 71;
    TIM3->ARR = 19999;

    // PWM mode 1 (OC1M = 110) for all channels
    TIM3->CCMR1 = (TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1M_2) |
                  (TIM_CCMR1_OC2M_1 | TIM_CCMR1_OC2M_2);
    TIM3->CCMR2 = (TIM_CCMR2_OC3M_1 | TIM_CCMR2_OC3M_2) |
                  (TIM_CCMR2_OC4M_1 | TIM_CCMR2_OC4M_2);

    // Enable preload registers
    TIM3->CCMR1 |= TIM_CCMR1_OC1PE | TIM_CCMR1_OC2PE;
    TIM3->CCMR2 |= TIM_CCMR2_OC3PE | TIM_CCMR2_OC4PE;

    // Enable outputs
    TIM3->CCER = TIM_CCER_CC1E | TIM_CCER_CC2E |
                 TIM_CCER_CC3E | TIM_CCER_CC4E;

    // Initialise to 1000 µs (motor stopped)
    TIM3->CCR1 = 1000;
    TIM3->CCR2 = 1000;
    TIM3->CCR3 = 1000;
    TIM3->CCR4 = 1000;

    // Enable counter
    TIM3->CR1 = TIM_CR1_CEN;

    printk("motor_init: TIM3 PWM configured (50 Hz, 1-2 ms pulses)\n");
}

void motor_set_pwm(uint16_t pwm1, uint16_t pwm2, uint16_t pwm3, uint16_t pwm4)
{
    TIM3->CCR1 = pwm1;
    TIM3->CCR2 = pwm2;
    TIM3->CCR3 = pwm3;
    TIM3->CCR4 = pwm4;
}

void motor_stop(void)
{
    motor_set_pwm(1000, 1000, 1000, 1000);
}
