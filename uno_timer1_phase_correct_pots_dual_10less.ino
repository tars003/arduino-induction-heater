/*
  Arduino UNO (ATmega328P)
  Timer1 Phase Correct PWM (Mode 10), TOP = ICR1, prescaler = 8

  Variant of: uno_timer1_phase_correct_pots_dual.ino
  Changes:
  - Keep D9 (OC1A) non-inverted, duty from A1
  - Keep D10 (OC1B) inverted
  - Make D10 duty = (D9 duty − 10 percentage points), clamped at 0%

  Potentiometer mapping (direct):
  - A0 (0..1023) → ICR1 (TOP), clamped to TOP_MIN
  - A1 (0..1023) → OCR1A duty (D9)

  Outputs:
  - D9 (OC1A): non-inverted
  - D10 (OC1B): inverted; OCR1B derived from D10 desired high-time

  Frequency (Phase Correct PWM with TOP = ICR1):
  f_pwm ≈ F_CPU / (2 * prescaler * TOP) = 1 MHz / TOP (for prescaler 8)
*/

const uint8_t POT_FREQ_PIN = A0; // Frequency control (TOP)
const uint8_t POT_DUTY_PIN = A1; // Duty control for D9 (D10 is D9 − 10pp)

// Safe minimum TOP to avoid extreme frequencies; adjust as needed.
// TOP_MIN=20 → f ≈ 1 MHz / 20 ≈ 50 kHz (Phase Correct)
const uint16_t TOP_MIN = 20;

void setup() {
  // Set OC1A (D9) and OC1B (D10) as outputs
  DDRB |= _BV(DDB1) | _BV(DDB2);

  // Configure Timer1: Phase Correct PWM, TOP = ICR1 (Mode 10), prescaler = 8
  // Mode 10: WGM13:WGM10 = 1 0 1 0
  TCCR1A = 0;
  TCCR1B = 0;

  // OC1A non-inverted (COM1A1:0 = 10), OC1B inverted (COM1B1:0 = 11)
  TCCR1A |= _BV(COM1A1) | _BV(WGM11);            // OC1A non-inverted; WGM11 part of mode
  TCCR1A |= _BV(COM1B1) | _BV(COM1B0);           // OC1B inverted
  TCCR1B |= _BV(WGM13)            | _BV(CS11);    // WGM13 completes mode 10; CS11 → prescaler 8

  // Initialize TOP and duty
  ICR1  = 199;                // ~5 kHz start
  OCR1A = ICR1 / 2;           // D9 ~50% duty

  // D10 duty = D9 duty − 10 percentage points (ceil), clamped at 0%
  uint16_t delta10 = (uint16_t)((ICR1 + 9U) / 10U); // ceil(10% of TOP)
  uint16_t highB;
  if (OCR1A > delta10) highB = (uint16_t)(OCR1A - delta10); else highB = 0;
  OCR1B = (uint16_t)(ICR1 - highB); // Map desired high-time to inverted hardware compare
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

  // D9 duty: scale A1 to 0..ICR1
  uint32_t ocrA = (top * rawDuty) / 1023UL; // 0..TOP
  if (ocrA > top) ocrA = top;
  OCR1A = (uint16_t)ocrA;  // D9 non-inverted

  // D10 desired duty = D9 duty − 10 percentage points (ceil)
  uint16_t delta10 = (uint16_t)(((uint32_t)top + 9UL) / 10UL); // ceil(10% of TOP)
  uint16_t highB;
  if (ocrA > delta10) highB = (uint16_t)(ocrA - delta10); else highB = 0;

  // For inverted OC1B, high fraction ≈ 1 − (OCR1B / TOP) → OCR1B = TOP − highB
  OCR1B = (uint16_t)((uint16_t)top - highB);

  delay(2);
}

