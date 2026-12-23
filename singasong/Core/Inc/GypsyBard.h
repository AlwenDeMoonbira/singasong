#ifndef INC_GYPSYBARD_H_
#define INC_GYPSYBARD_H_

#include <stdint.h>

#define GYPSY_BPM              120u
#define GYPSY_SIXTEENTH_MS    (60000u / (GYPSY_BPM * 4u))

/* Frequencies are rounded to the nearest hertz for the STM32 timer. */
typedef enum
{
  GYPSY_REST = 0u,
  GYPSY_C4 = 262u,
  GYPSY_EB4 = 311u,
  GYPSY_F4 = 349u,
  GYPSY_AB4 = 415u,
  GYPSY_BB4 = 466u,
  GYPSY_F5 = 698u,
  GYPSY_G5 = 784u,
  GYPSY_C5 = 523u,
  GYPSY_DB5 = 554u,
  GYPSY_EB5 = 622u
} GypsyPitch;

typedef struct
{
  uint16_t frequency_hz;
  uint8_t duration_units; /* one unit is one sixteenth note */
  uint8_t tie_to_next;
} GypsyNote;

extern const GypsyNote GypsyBard_Score[];
extern const uint16_t GypsyBard_ScoreLength;

#endif /* INC_GYPSYBARD_H_ */
