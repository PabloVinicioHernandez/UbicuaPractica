#include "DHT.h"

#define DHTPIN 15        // Pin digital conectado al DHT22
#define DHTTYPE DHT22   // Tipo de sensor DHT 22
#define BOTON_PIN 8     // Pin conectado al pulsador
#define LED_VERDE 10     // Pin LED Verde
#define LED_AMARILLO 9  // Pin LED Amarillo
#define LED_ROJO 6      // Pin LED Rojo

DHT dht(DHTPIN, DHTTYPE);

bool modoTemperatura = true; // true = evalúa temperatura, false = evalúa humedad
bool estadoBotonAnterior = HIGH;

void setup() {
  Serial.begin(9600);
  dht.begin();
  
  pinMode(BOTON_PIN, INPUT_PULLUP);
  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_AMARILLO, OUTPUT);
  pinMode(LED_ROJO, OUTPUT);
}

void loop() {
  // Lectura del botón con antirrebote básico
  bool estadoBoton = digitalRead(BOTON_PIN);
  if (estadoBoton == LOW && estadoBotonAnterior == HIGH) {
    modoTemperatura = !modoTemperatura; // Alternar entre Temp y Humedad
    delay(200); // Antirrebote
  }
  estadoBotonAnterior = estadoBoton;

  // Lectura de datos del DHT22
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println("Error al leer el sensor DHT!");
    delay(2000);
    return;
  }

  // Enviar datos por serial para Realterm / Python (Formato: Temp,Humedad)
  Serial.print(t);
  Serial.print(",");
  Serial.println(h);

  // Apagar todos los LEDs inicialmente
  digitalWrite(LED_VERDE, LOW);
  digitalWrite(LED_AMARILLO, LOW);
  digitalWrite(LED_ROJO, LOW);

  // Lógica del semáforo al presionar el pulsador (o según el modo activo)
  if (estadoBoton == LOW) {
    if (modoTemperatura) {
      // Lógica de Temperatura
      if (t >= 21 && t <= 26) {
        digitalWrite(LED_VERDE, HIGH);
      } else if (t >= 26 && t <= 30) {
        digitalWrite(LED_AMARILLO, HIGH);
      } else if (t >= 31) {
        digitalWrite(LED_ROJO, HIGH);
      }
    } else {
      // Lógica de Humedad
      if (h >= 40 && h <= 45) {
        digitalWrite(LED_VERDE, HIGH);
      } else if (h >= 46 && h <= 51) {
        digitalWrite(LED_AMARILLO, HIGH);
      } else if (h >= 52) {
        digitalWrite(LED_ROJO, HIGH);
      }
    }
  }
  
  delay(1000); // Esperar 1 segundo entre lecturas
}