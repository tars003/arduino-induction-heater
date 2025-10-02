void setup() {
  DDRD |= _BV(DDD5);

  TCCR0A = 0;
  TCCR0B = 0;

  TCCR0A |= _BV(WGM01) | _BV(WGM00) | _BV(COM0B1);
  TCCR0B |= _BV(WGM02) | _BV(CS01);

  OCR0A = 199;
  OCR0B = 100;
}

void loop() {}

