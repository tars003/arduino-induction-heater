/*
  Arduino UNO (ATmega328P)
  Timer1 Phase Correct PWM (Mode 10), TOP = ICR1, prescaler = 8

  Based on: uno_timer1_phase_correct_pots_dual.ino
  Changes for this variant:
  - Fixed duty cycles: D9 = 50% (non-inverted), D10 = 47% (inverted)
  - Only A0 is used to set frequency (TOP)
  - A1 is unused/removed

  Mapping:
  - A0 (0..1023) → ICR1 (TOP), clamped to a safe minimum (TOP_MIN)

  Outputs:
  - OC1A → Arduino D9 (PB1), non-inverted, fixed 50% duty
  - OC1B → Arduino D10 (PB2), inverted, fixed 47% duty

  Frequency (Phase Correct PWM with TOP = ICR1):
  f_pwm ≈ F_CPU / (2 * prescaler * TOP) = 1 MHz / TOP (for prescaler 8)
*/

const uint8_t POT_FREQ_PIN = A0; // Frequency control (TOP)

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

  // Initialize TOP and fixed duties
  ICR1  = 199;                // ~5 kHz start
  // D9 50%: OCR1A ≈ TOP/2
  OCR1A = ICR1 / 2;
  // D10 47% high (inverted): highB = round(0.47*TOP); OCR1B = TOP - highB
  uint32_t top = ICR1;
  uint16_t highB = (uint16_t)((top * 47UL + 50UL) / 100UL); // round to nearest
  if (highB > top) highB = (uint16_t)top;
  OCR1B = (uint16_t)(top - highB);
}

void loop() {
  // Read frequency potentiometer (0..1023)
  uint16_t rawTop  = analogRead(POT_FREQ_PIN);

  // A0 → ICR1 (TOP), clamped to TOP_MIN..65535
  uint32_t top = rawTop; // 0..1023
  if (top < TOP_MIN) top = TOP_MIN;
  if (top > 65535UL) top = 65535UL;

  ICR1 = (uint16_t)top;

  // Fixed duties per new TOP
  OCR1A = (uint16_t)(top / 2U); // 50%
  uint16_t highB = (uint16_t)((top * 47UL + 50UL) / 100UL); // ~47% high desired
  if (highB > top) highB = (uint16_t)top;
  OCR1B = (uint16_t)((uint16_t)top - highB); // inverted channel mapping

  delay(2);
}

