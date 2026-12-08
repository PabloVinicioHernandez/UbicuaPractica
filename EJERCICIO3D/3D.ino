// ============================================================================
// EJERCICIO 3.A: Lectura del sensor IMU LSM6DS3 en vivo en pantalla OLED
// Placa: Arduino Nano 33 IoT + Shield de entrenamiento (OLED SH1106 1.3")
// ============================================================================

#include <Wire.h>              // Comunicación I2C (pines D18 SDA y D19 SCL)[cite: 3]
#include <Adafruit_GFX.h>      // Primitivas gráficas[cite: 3]
#include <Adafruit_SH110X.h>   // Controlador específico para OLED SH1106
#include <Arduino_LSM6DS3.h>   // Librería oficial del IMU integrado (LSM6DS3)[cite: 3]

#define ANCHO_OLED 128
#define ALTO_OLED 64
#define OLED_RESET -1
#define DIRECCION_OLED 0x3C

// Instancia del controlador SH1106G (128x64 por I2C)
Adafruit_SH1106G display = Adafruit_SH1106G(ANCHO_OLED, ALTO_OLED, &Wire, OLED_RESET);

void setup() {
  // Iniciar puerto serial a 9600 baudios para transmisión hacia Python
  Serial.begin(9600);

  // Inicializar pantalla OLED SH1106 (dirección I2C 0x3C)[cite: 3]
  if (!display.begin(DIRECCION_OLED, true)) {
    while (true); // Detener si no se detecta la pantalla
  }

  // Limpiar por completo las 8 páginas de la pantalla (borra la ardilla)
  display.clearDisplay();
  display.display();

  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("Iniciando IMU..."));
  display.display();

  // Inicializar el sensor inercial integrado LSM6DS3[cite: 3]
  if (!IMU.begin()) {
    display.clearDisplay();
    display.setCursor(0, 16);
    display.println(F("Error en IMU LSM6DS3"));
    display.display();
    while (true);
  }
}

void loop() {
  float ax, ay, az; // Aceleración en unidades de gravedad (g)
  float gx, gy, gz; // Giroscopio en grados por segundo (deg/s)

  if (IMU.accelerationAvailable() && IMU.gyroscopeAvailable()) {
    IMU.readAcceleration(ax, ay, az);
    IMU.readGyroscope(gx, gy, gz);

    // 1. ENVIAR TRAMA CSV LIMPIA A PYTHON (ax,ay,az\n)
    Serial.print(ax, 3);
    Serial.print(",");
    Serial.print(ay, 3);
    Serial.print(",");
    Serial.println(az, 3);

    // 2. ACTUALIZAR PANTALLA OLED (EJERCICIO 3.A)[cite: 4]
    display.clearDisplay();
    
    // Título superior
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println(F("IMU LSM6DS3 - EJES 3D"));
    display.drawLine(0, 10, 128, 10, SH110X_WHITE);

    // Valores de Aceleración (g)
    display.setCursor(0, 14);
    display.println(F("Aceleracion (g):"));
    display.setCursor(0, 24);
    display.print(F("X:")); display.print(ax, 2);
    display.print(F("  Y:")); display.print(ay, 2);
    display.setCursor(0, 34);
    display.print(F("Z:")); display.print(az, 2);

    // Valores de Giroscopio (deg/s)
    display.setCursor(0, 46);
    display.println(F("Giroscopio (deg/s):"));
    display.setCursor(0, 56);
    display.print(F("X:")); display.print(gx, 0);
    display.print(F(" Y:")); display.print(gy, 0);
    display.print(F(" Z:")); display.print(gz, 0);

    display.display();
  }

  delay(50);
}
