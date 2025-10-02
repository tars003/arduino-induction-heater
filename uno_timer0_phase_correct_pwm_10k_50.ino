/*
  Arduino UNO (ATmega328P)
  Timer0 Phase Correct PWM with variable TOP (OCR0A)

  Output: 10 kHz, 50% duty on OC0B (Arduino pin D5)

  Mode: PWM, Phase Correct with TOP = OCR0A
  - WGM02:WGM01:WGM00 = 1:0:1 (Mode 5)
  - Counter counts up 0 → OCR0A → 0 (double-slope)

  Frequency:
  - f_pwm = F_CPU / (prescaler * 2 * OCR0A)
  - With F_CPU = 16 MHz, prescaler = 8, OCR0A = 100 → f_pwm = 10 kHz

  Duty (non-inverted on OC0B):
  - duty = OCR0B / OCR0A
  - For 50%: OCR0B = OCR0A / 2 → 50 when OCR0A = 100

  Notes:
  - OC0B is Arduino pin D5 (PD5). OC0A (D6) cannot do PWM in this mode
    because OCR0A serves as TOP; OC0A only supports toggle in special cases.
  - Reconfiguring Timer0 affects Arduino core timing (millis(), delay()).
*/

void setup() {
  // Set D5 (PD5/OC0B) as output
  DDRD |= _BV(DDD5);

  // Put Timer0 in a known state
  TCCR0A = 0;
  TCCR0B = 0;

  // Phase Correct PWM with TOP = OCR0A (Mode 5): WGM02=1, WGM01=0, WGM00=1
  TCCR0A |= _BV(WGM00);  // WGM00: enable PWM base
  TCCR0B |= _BV(WGM02);  // WGM02: select OCR0A as TOP in phase-correct

  // Non-inverted PWM on OC0B (clear on compare when up-counting,
  // set on compare when down-counting)
  TCCR0A |= _BV(COM0B1);

  // Prescaler = 8 → good balance for 10 kHz with reasonable TOP
  TCCR0B |= _BV(CS01);

  // TOP and duty for 10 kHz, 50%
  OCR0A = 100;  // TOP: f = 16MHz / (8 * 2 * 100) = 10 kHz
  OCR0B = 50;   // duty = OCR0B / OCR0A = 50/100 = 50%
}

void loop() {
  // No runtime work required
}

