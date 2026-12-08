// ============================================================================
// EJERCICIO 1.A: Visualización de temperatura (y humedad) en OLED
// Placa: Arduino Nano 33 IoT + Shield de entrenamiento (OLED SH1106 + DHT22)
// ============================================================================

#include <Wire.h>              // Comunicación I2C (pines D18 SDA y D19 SCL)
#include <Adafruit_GFX.h>      // Primitivas gráficas
#include <Adafruit_SH110X.h>   // Controlador específico para tu OLED SH1106
#include <DHT.h>               // Librería para el sensor DHT22

// Configuración de pantalla OLED
#define ANCHO_OLED 128
#define ALTO_OLED 64
#define OLED_RESET -1
#define DIRECCION_OLED 0x3C

// Configuración del sensor DHT22 en el Shield (Pin D15)
#define PIN_DHT 15
#define TIPO_DHT DHT22

Adafruit_SH1106G display = Adafruit_SH1106G(ANCHO_OLED, ALTO_OLED, &Wire, OLED_RESET);
DHT dht(PIN_DHT, TIPO_DHT);

void setup() {
  Serial.begin(9600);

  // Inicializar pantalla OLED SH1106
  if (!display.begin(DIRECCION_OLED, true)) {
    while (true); // Detener si no se detecta la pantalla
  }

  // Limpiar pantalla por completo
  display.clearDisplay();
  display.display();

  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("Iniciando DHT22..."));
  display.display();

  // Inicializar sensor de temperatura DHT22
  dht.begin();
  delay(2000); // Tiempo de estabilización recomendado para el DHT22
}

void loop() {
  // Leer temperatura en grados Celsius y humedad relativa (%)
  float temperatura = dht.readTemperature();
  float humedad = dht.readHumidity();

  // Verificar si hubo error de lectura en el sensor
  if (isnan(temperatura) || isnan(humedad)) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 20);
    display.println(F("Error leyendo DHT22"));
    display.setCursor(0, 35);
    display.println(F("Revisa pin D15"));
    display.display();
    delay(2000);
    return;
  }

  // 1. ENVIAR TRAMA CSV POR PUERTO SERIE (para RealTerm / Python)
  // Formato: temperatura,humedad\n
  Serial.print(temperatura, 2);
  Serial.print(",");
  Serial.println(humedad, 2);

  // 2. ACTUALIZAR PANTALLA OLED CON LA TEMPERATURA
  display.clearDisplay();

  // Encabezado
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("AMBIENTE - DHT22"));
  display.drawLine(0, 10, 128, 10, SH110X_WHITE);

  // Mostrar Temperatura en tamaño grande
  display.setCursor(0, 16);
  display.println(F("Temperatura:"));
  
  display.setTextSize(2);
  display.setCursor(0, 28);
  display.print(temperatura, 1);
  display.print(F(" C"));

  // Mostrar Humedad en la parte inferior
  display.setTextSize(1);
  display.setCursor(0, 52);
  display.print(F("Humedad: "));
  display.print(humedad, 1);
  display.println(F(" %"));

  display.display();

  // El DHT22 requiere ~2 segundos entre mediciones para lecturas estables
  delay(2000);
}
