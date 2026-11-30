#include <cstdint>

const uint8_t TOUCH_PIN = 20;
const uint8_t RED_PIN = 10;
const uint8_t YELLOW_PIN = 9;
const uint8_t GREEN_PIN = 6;

const unsigned long DEBOUNCE_MS = 40;

enum TrafficLight : uint8_t { GREEN, YELLOW, RED };

TrafficLight activeLight = GREEN;
bool semaforoActivo = false;

int lastRawTouch = LOW;
int stableTouch = LOW;
unsigned long touchChangedAt = 0;
unsigned long phaseStartedAt = 0;

void apagarSemaforo() {
  digitalWrite(RED_PIN, LOW);
  digitalWrite(YELLOW_PIN, LOW);
  digitalWrite(GREEN_PIN, LOW);
}

void setTrafficLight(TrafficLight light, unsigned long now) {
  activeLight = light;
  phaseStartedAt = now;

  digitalWrite(RED_PIN, light == RED ? HIGH : LOW);
  digitalWrite(YELLOW_PIN, light == YELLOW ? HIGH : LOW);
  digitalWrite(GREEN_PIN, light == GREEN ? HIGH : LOW);
}

unsigned long phaseDuration(TrafficLight light) {
  // Verde y rojo duran 5 segundos; amarillo dura 2 segundos.
  return (light == YELLOW) ? 2000 : 5000;
}

void updateTouch(unsigned long now) {
  int rawTouch = digitalRead(TOUCH_PIN);

  if (rawTouch != lastRawTouch) {
    lastRawTouch = rawTouch;
    touchChangedAt = now;
  }

  if (rawTouch != stableTouch &&
      now - touchChangedAt >= DEBOUNCE_MS) {
    stableTouch = rawTouch;

    // Actúa solo al tocar, no al soltar.
    if (stableTouch == HIGH) {
      semaforoActivo = !semaforoActivo;

      if (semaforoActivo) {
        // Al activarlo, el ciclo comienza en verde.
        setTrafficLight(GREEN, now);
      } else {
        apagarSemaforo();
      }
    }
  }
}

void updateTrafficLight(unsigned long now) {
  if (!semaforoActivo) return;
  if (now - phaseStartedAt < phaseDuration(activeLight)) return;

  if (activeLight == GREEN) {
    setTrafficLight(YELLOW, now);
  } else if (activeLight == YELLOW) {
    setTrafficLight(RED, now);
  } else {
    setTrafficLight(GREEN, now);
  }
}

void setup() {
  pinMode(TOUCH_PIN, INPUT);
  pinMode(RED_PIN, OUTPUT);
  pinMode(YELLOW_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);

  stableTouch = digitalRead(TOUCH_PIN);
  lastRawTouch = stableTouch;

  apagarSemaforo();
}

void loop() {
  unsigned long now = millis();

  updateTouch(now);
  updateTrafficLight(now);
}