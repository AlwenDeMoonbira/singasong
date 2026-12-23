#include "BuzzerPlayer.h"

#define BUZZER_TIMER_CLOCK_HZ 8000000u
#define BUZZER_DUTY_PERCENT  50u

static void BuzzerPlayer_SetFrequency(TIM_HandleTypeDef *timer,
                                      uint32_t channel,
                                      uint16_t frequency_hz)
{
  uint32_t period;
  uint32_t compare;

  if (frequency_hz == 0u)
  {
    __HAL_TIM_SET_COMPARE(timer, channel, 0u);
    return;
  }

  period = (BUZZER_TIMER_CLOCK_HZ + (frequency_hz / 2u)) / frequency_hz;
  if (period < 2u)
  {
    period = 2u;
  }
  if (period > 65536u)
  {
    period = 65536u;
  }

  __HAL_TIM_SET_AUTORELOAD(timer, period - 1u);
  compare = (period * BUZZER_DUTY_PERCENT) / 100u;
  __HAL_TIM_SET_COMPARE(timer, channel, compare);
  __HAL_TIM_SET_COUNTER(timer, 0u);
}

static void BuzzerPlayer_SetNote(TIM_HandleTypeDef *timer_a, uint32_t channel_a,
                                 TIM_HandleTypeDef *timer_b, uint32_t channel_b,
                                 uint16_t frequency_hz)
{
  BuzzerPlayer_SetFrequency(timer_a, channel_a, frequency_hz);
  BuzzerPlayer_SetFrequency(timer_b, channel_b, frequency_hz);
}

void BuzzerPlayer_Stop(TIM_HandleTypeDef *timer_a, uint32_t channel_a,
                       TIM_HandleTypeDef *timer_b, uint32_t channel_b)
{
  __HAL_TIM_SET_COMPARE(timer_a, channel_a, 0u);
  __HAL_TIM_SET_COMPARE(timer_b, channel_b, 0u);
  (void)HAL_TIM_PWM_Stop(timer_a, channel_a);
  (void)HAL_TIM_PWM_Stop(timer_b, channel_b);
}

void BuzzerPlayer_Play(TIM_HandleTypeDef *timer_a, uint32_t channel_a,
                       TIM_HandleTypeDef *timer_b, uint32_t channel_b,
                       const GypsyNote *score, uint16_t note_count)
{
  uint16_t index;

  (void)HAL_TIM_PWM_Start(timer_a, channel_a);
  (void)HAL_TIM_PWM_Start(timer_b, channel_b);

  for (index = 0u; index < note_count; ++index)
  {
    const GypsyNote *note = &score[index];
    uint32_t duration_ms = (uint32_t)note->duration_units * GYPSY_SIXTEENTH_MS;

    BuzzerPlayer_SetNote(timer_a, channel_a, timer_b, channel_b,
                         note->frequency_hz);
    HAL_Delay(duration_ms);

    /* Tied notes keep the same oscillator phase; note boundaries stay on tempo. */
    (void)note->tie_to_next;
  }

  BuzzerPlayer_Stop(timer_a, channel_a, timer_b, channel_b);
}
