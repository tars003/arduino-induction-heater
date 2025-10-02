/*
  Arduino UNO (ATmega328P)
  Timer1 Fast PWM (Mode 14), TOP = ICR1, prescaler = 8

  Direct mapping:
  - A0 (0..1023) → ICR1 (TOP)
  - A1 (0..1023) → OCR1A (duty relative to TOP)

  Output pin:
  - OC1A → Arduino D9 (PB1). Only OC1A is enabled.

  Frequency (Fast PWM):
  f_pwm = F_CPU / (prescaler * (TOP + 1))
  With F_CPU = 16 MHz and prescaler = 8 → f_pwm ≈ 2 MHz / (TOP + 1)
  Examples:
    - TOP = 199 → ~10.00 kHz
    - TOP = 1023 → ~1.953 kHz
    - TOP = 2 → ~666.67 kHz (very high; clamp to avoid extreme values)

  Duty (non-inverted):
  Approximately duty ≈ OCR1A / (TOP + 1). We compute OCR1A from current TOP.

  Notes:
  - Using ICR1 as TOP keeps OCR1A available for PWM on OC1A.
  - Update TOP (ICR1) first, then duty (OCR1A) so OCR1A ≤ ICR1.
  - Clamp TOP to a safe minimum to avoid ultra-high frequencies.
*/

const uint8_t POT_FREQ_PIN = A0; // Frequency control (TOP)
const uint8_t POT_DUTY_PIN = A1; // Duty control

// Safe minimum TOP to avoid extreme frequencies; adjust as needed.
// TOP_MIN=20 → f ≈ 2 MHz / 21 ≈ 95 kHz.
const uint16_t TOP_MIN = 20;

void setup() {
  // Set OC1A (D9) as output
  DDRB |= _BV(DDB1);

  // Configure Timer1: Fast PWM, TOP = ICR1 (Mode 14), non-inverted on OC1A, prescaler = 8
  TCCR1A = 0;
  TCCR1B = 0;

  TCCR1A |= _BV(COM1A1) | _BV(WGM11);
  TCCR1B |= _BV(WGM13) | _BV(WGM12) | _BV(CS11);

  // Initialize TOP and duty
  ICR1  = 199;        // ~10 kHz start
  OCR1A = ICR1 / 2;   // ~50% duty
}

void loop() {
  // Read potentiometers (0..1023)
  uint16_t rawTop  = analogRead(POT_FREQ_PIN);
  uint16_t rawDuty = analogRead(POT_DUTY_PIN);

  // Direct mapping: A0 → ICR1 (TOP), clamped to TOP_MIN..65535
  uint32_t top = rawTop; // 0..1023
  if (top < TOP_MIN) top = TOP_MIN;
  if (top > 65535UL) top = 65535UL;

  ICR1 = (uint16_t)top;

  // Duty mapping: scale A1 to 0..ICR1
  uint32_t ocr = (top * rawDuty) / 1023UL; // 0..TOP
  if (ocr > top) ocr = top;
  OCR1A = (uint16_t)ocr;

  delay(2);
}

