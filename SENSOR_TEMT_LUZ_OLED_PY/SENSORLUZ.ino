// ============================================================================
// EJERCICIO 2.A: Nivel de luz (TEMT6000) en pantalla OLED y envío Serial
// Placa: Arduino Nano 33 IoT + Shield de entrenamiento (OLED SH1106)
// ============================================================================

#include <Wire.h>              // Comunicación I2C (pines D18 SDA y D19 SCL)
#include <Adafruit_GFX.h>      // Primitivas gráficas
#include <Adafruit_SH110X.h>   // Controlador específico para tu OLED SH1106

// Configuración de pantalla OLED
#define ANCHO_OLED 128
#define ALTO_OLED 64
#define OLED_RESET -1
#define DIRECCION_OLED 0x3C

// Pin físico del sensor de luz TEMT6000 en el Shield (D16 / A2)
#define PIN_LUZ 16

Adafruit_SH1106G display = Adafruit_SH1106G(ANCHO_OLED, ALTO_OLED, &Wire, OLED_RESET);

void setup() {
  // Iniciar puerto serial a 9600 baudios para transmisión hacia Python
  Serial.begin(9600);

  // Configurar pin del sensor de luz como entrada
  pinMode(PIN_LUZ, INPUT);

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
  display.println(F("Iniciando TEMT6000..."));
  display.display();
  delay(1000);
}

void loop() {
  // 1. LEER SENSOR ANALÓGICO DE LUZ (0 a 1023)
  int lecturaCruda = analogRead(PIN_LUZ);
  
  // Convertir a porcentaje (0% a 100%)
  int porcentajeLuz = map(lecturaCruda, 0, 1023, 0, 100);
  porcentajeLuz = constrain(porcentajeLuz, 0, 100);

  // 2. ENVIAR DATO LIMPIO POR PUERTO SERIE A PYTHON
  // Formato: valor_crudo,porcentaje\n (ejemplo: 512,50)
  Serial.print(lecturaCruda);
  Serial.print(",");
  Serial.println(porcentajeLuz);

  // 3. ACTUALIZAR PANTALLA OLED (TEXTO + BARRA GRÁFICA)
  display.clearDisplay();

  // Encabezado
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("NIVEL DE LUZ TEMT6000"));
  display.drawLine(0, 10, 128, 10, SH110X_WHITE);

  // Valor numérico en grande (Porcentaje) y valor ADC
  display.setTextSize(2);
  display.setCursor(0, 16);
  display.print(porcentajeLuz);
  display.print(F(" %"));

  display.setTextSize(1);
  display.setCursor(74, 22);
  display.print(F("ADC:"));
  display.print(lecturaCruda);

  // Barra gráfica dinámica (marco exterior + relleno proporcional)
  int xBarra = 4;
  int yBarra = 40;
  int anchoMaxBarra = 120;
  int altoBarra = 16;

  // Dibujar contorno de la barra
  display.drawRect(xBarra, yBarra, anchoMaxBarra, altoBarra, SH110X_WHITE);

  // Calcular ancho del relleno interior (dejando 2px de margen interno)
  int anchoRelleno = map(lecturaCruda, 0, 1023, 0, anchoMaxBarra - 4);
  if (anchoRelleno > 0) {
    display.fillRect(xBarra + 2, yBarra + 2, anchoRelleno, altoBarra - 4, SH110X_WHITE);
  }

  display.display();

  // Tasa de muestreo de 10 Hz (100 ms) ideal para fluidez en Python
  delay(100);
}
