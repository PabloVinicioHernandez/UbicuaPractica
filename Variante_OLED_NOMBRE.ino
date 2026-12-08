#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define I2C_ADDRESS   0x3C

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Mapa de bits (Bitmap) de Logo 32x32 píxeles
const unsigned char PROGMEM mi_logo[] = {
  0x00, 0x18, 0x18, 0x00, 0x00, 0x18, 0x18, 0x00, 0x03, 0xff, 0xff, 0xc0, 0x07, 0xff, 0xff, 0xe0,
  0x06, 0x00, 0x00, 0x60, 0x36, 0x00, 0x00, 0x6c, 0x36, 0x1f, 0xf8, 0x6c, 0x06, 0x1f, 0xf8, 0x60,
  0x36, 0x18, 0x18, 0x6c, 0x36, 0x18, 0x18, 0x6c, 0x06, 0x18, 0x18, 0x60, 0x36, 0x18, 0x18, 0x6c,
  0x36, 0x18, 0x18, 0x6c, 0x06, 0x1f, 0xf8, 0x60, 0x36, 0x1f, 0xf8, 0x6c, 0x36, 0x00, 0x00, 0x6c,
  0x06, 0x00, 0x00, 0x60, 0x36, 0x07, 0xe0, 0x6c, 0x36, 0x07, 0xe0, 0x6c, 0x06, 0x00, 0x00, 0x60,
  0x36, 0x00, 0x00, 0x6c, 0x36, 0x1f, 0xf8, 0x6c, 0x06, 0x1f, 0xf8, 0x60, 0x36, 0x00, 0x00, 0x6c,
  0x36, 0x00, 0x00, 0x6c, 0x06, 0x00, 0x00, 0x60, 0x07, 0xff, 0xff, 0xe0, 0x03, 0xff, 0xff, 0xc0,
  0x00, 0x18, 0x18, 0x00, 0x00, 0x18, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

unsigned long tiempoAnterior = 0;
const long intervalo = 2500; // Alterna cada 2.5 segundos
int pantallaActual = 0;      // 0: Vista completa (8.A), 1: Solo Logo, 2: Solo Datos (8.B)

void setup() {
  Serial.begin(9600);

  if (!display.begin(I2C_ADDRESS, true)) {
    Serial.println(F("Error: No se encuentra la pantalla OLED SH110X"));
    while (true);
  }

  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  
  mostrarVistaCompleta();
}

void loop() {
  unsigned long tiempoActual = millis();

  if (tiempoActual - tiempoAnterior >= intervalo) {
    tiempoAnterior = tiempoActual;
    pantallaActual = (pantallaActual + 1) % 3;

    if (pantallaActual == 0) {
      mostrarVistaCompleta();
    } else if (pantallaActual == 1) {
      mostrarSoloLogo();
    } else {
      mostrarSoloDatos();
    }
  }
}

// 8.A: Nombre, Fecha y Logo simultáneamente
void mostrarVistaCompleta() {
  display.clearDisplay();
  display.drawRect(0, 0, 128, 64, SH110X_WHITE);
  display.drawBitmap(6, 16, mi_logo, 32, 32, SH110X_WHITE);
  
  display.setTextSize(1);
  display.setCursor(44, 14);
  display.println("NOMBRE:");
  display.setCursor(44, 24);
  display.println("Pablo");
  
  display.setCursor(44, 38);
  display.println("FECHA:");
  display.setCursor(44, 48);
  display.println("08/12/2026");
  
  display.display();
}

// 8.B (Vista 1): Solo Logo
void mostrarSoloLogo() {
  display.clearDisplay();
  display.drawBitmap(48, 10, mi_logo, 32, 32, SH110X_WHITE);
  
  display.setTextSize(1);
  display.setCursor(34, 48);
  display.println("MI PROYECTO");
  
  display.display();
}

// 8.B (Vista 2): Solo Nombre y Fecha
void mostrarSoloDatos() {
  display.clearDisplay();
  
  display.setTextSize(2);
  display.setCursor(10, 12);
  display.println("Pablo");
  
  display.drawLine(10, 34, 118, 34, SH110X_WHITE);
  
  display.setTextSize(1);
  display.setCursor(10, 42);
  display.println("Fecha: 08/12/2026");
  
  display.display();
}
