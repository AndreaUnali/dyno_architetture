#include <string.h>
#include <stdint.h>
extern volatile uint16_t AD_current;
/* lib_adc.c */
void ADC_init (void);
void ADC_start_conversion (void);

/* IRQ_adc.c */
void ADC_IRQHandler(void);
