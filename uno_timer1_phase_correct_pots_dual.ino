/*
  Arduino UNO (ATmega328P)
  Timer1 Phase Correct PWM (Mode 10), TOP = ICR1, prescaler = 8

  Based on: uno_timer1_fast_pwm_pots_direct_top.ino
  Changes:
  - Use Phase Correct PWM (double-slope) instead of Fast PWM
  - Enable both channels: D9 (OC1A) non-inverted, D10 (OC1B) inverted
  - Keep the same potentiometer mapping and scaling

  Potentiometer mapping (direct):
  - A0 (0..1023) → ICR1 (TOP), clamped to a safe minimum (TOP_MIN)
  - A1 (0..1023) → OCR1A/OCR1B duty relative to TOP

  Outputs:
  - OC1A → Arduino D9 (PB1), non-inverted
  - OC1B → Arduino D10 (PB2), inverted

  Frequency (Phase Correct PWM with TOP = ICR1):
  f_pwm ≈ F_CPU / (2 * prescaler * TOP)
  With F_CPU = 16 MHz and prescaler = 8 → f_pwm ≈ 1 MHz / TOP
  Examples:
    - TOP = 199 → ~5.025 kHz
    - TOP = 1023 → ~977 Hz

  Notes:
  - Using ICR1 as TOP keeps OCR1A/B for PWM outputs on OC1A/OC1B.
  - Update TOP (ICR1) first, then duty (OCR1A/B) so OCR ≤ ICR1.
  - In Phase Correct mode, COM settings define non-inverted/inverted behavior.
*/

const uint8_t POT_FREQ_PIN = A0; // Frequency control (TOP)
const uint8_t POT_DUTY_PIN = A1; // Duty control

// Safe minimum TOP to avoid extreme frequencies; adjust as needed.
// TOP_MIN=20 → f ≈ 1 MHz / 20 ≈ 50 kHz (Phase Correct)
const uint16_t TOP_MIN = 20;

void setup() {
  // Set OC1A (D9) and OC1B (D10) as outputs
  DDRB |= _BV(DDB1) | _BV(DDB2);

  // Configure Timer1: Phase Correct PWM, TOP = ICR1 (Mode 10), prescaler = 8
  // Mode 10: WGM13:WGM10 = 1 0 1 0 (WGM13=1, WGM12=0, WGM11=1, WGM10=0)
  TCCR1A = 0;
  TCCR1B = 0;

  // OC1A non-inverted (COM1A1:0 = 10), OC1B inverted (COM1B1:0 = 11)
  TCCR1A |= _BV(COM1A1) | _BV(WGM11);            // OC1A non-inverted, WGM11 part of mode
  TCCR1A |= _BV(COM1B1) | _BV(COM1B0);           // OC1B inverted
  TCCR1B |= _BV(WGM13)            | _BV(CS11);    // WGM13 completes mode 10; CS11 → prescaler 8

  // Initialize TOP and duty (keep similar to base file intent)
  ICR1  = 199;        // ~5 kHz start in Phase Correct (half of Fast PWM's ~10 kHz)
  OCR1A = ICR1 / 2;   // ~50% duty
  OCR1B = OCR1A;      // Same compare value; OC1B is inverted by COM settings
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
  OCR1A = (uint16_t)ocr;  // D9 non-inverted
  OCR1B = (uint16_t)ocr;  // D10 inverted by hardware

  delay(2);
}

