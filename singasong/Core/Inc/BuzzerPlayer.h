#ifndef INC_BUZZERPLAYER_H_
#define INC_BUZZERPLAYER_H_

#include "stm32f1xx_hal.h"
#include "GypsyBard.h"

/* Plays a monophonic score on two PWM outputs at the same time. */
void BuzzerPlayer_Play(TIM_HandleTypeDef *timer_a, uint32_t channel_a,
                       TIM_HandleTypeDef *timer_b, uint32_t channel_b,
                       const GypsyNote *score, uint16_t note_count);

void BuzzerPlayer_Stop(TIM_HandleTypeDef *timer_a, uint32_t channel_a,
                       TIM_HandleTypeDef *timer_b, uint32_t channel_b);

#endif /* INC_BUZZERPLAYER_H_ */
