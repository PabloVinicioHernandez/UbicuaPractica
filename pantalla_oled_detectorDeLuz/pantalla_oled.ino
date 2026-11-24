#include <Wire.h> // Biblioteca para la comunicación I2C
#include <ACROBOTIC_SSD1306.h> // Biblioteca para manejar la pantalla OLED
#define TEMT6000_PIN 16 // Definimos el pin A2 como entrada para el sensor TEMT6000
// Definir pines de los LEDs
#define LED1 10 // LED 1 en el pin D10 (brillo 0-85)
#define LED2 9 // LED 2 en el pin D9 (brillo 85-170)
#define LED3 6 // LED 3 en el pin D6 (brillo 170-255)
void setup() {
Serial.begin(9600); // Iniciamos la comunicación serial a 9600 baudios para depuración
Wire.begin(); // Iniciamos la comunicación I2C
oled.init(); // Inicializamos la pantalla OLED
oled.clearDisplay(); // Limpiamos la pantalla OLED
// Configurar pines de los LEDs como salida
pinMode(LED1, OUTPUT);
pinMode(LED2, OUTPUT);
pinMode(LED3, OUTPUT);
}
void loop() {
int sensorValue = analogRead(TEMT6000_PIN); // Leemos el valor
//analógico del sensor de luz
int brightness = map(sensorValue, 0, 1023, 0, 255); // Convertimos el
//rango 0-1023 del sensor al rango 0-255 del OLED
Serial.print("Luz: "); // Imprimimos el texto "Luz: " en el monitor serie
Serial.print(sensorValue); // Imprimimos el valor leído del sensor
Serial.print(" | Brillo OLED: "); // Imprimimos el texto " | Brillo OLED
Serial.println(brightness); // Imprimimos el nivel de brillo calculado
oled.setBrightness(brightness); // Ajustamos el brillo de la pantalla
//OLED según el valor del sensor
oled.setTextXY(2, 0); // Posicionamos el cursor en la fila 2, columna 0
oled.putString("Brillo: "); // Mostramos el texto "Brillo: "
oled.putNumber(brightness); // Mostramos el valor del brillo en la
//pantalla OLED
oled.setTextXY(4, 2); // Posicionamos el cursor en la fila 4, columna 2
oled.putString("Luz: " + String(sensorValue)); // Mostramos el valor de
//luz leída
// Control de LEDs según el brillo
if (brightness <= 85) {
digitalWrite(LED1, HIGH);
digitalWrite(LED2, LOW);
digitalWrite(LED3, LOW);
} else if (brightness <= 170) {
digitalWrite(LED1, LOW);
digitalWrite(LED2, HIGH);
digitalWrite(LED3, LOW);
} else {
digitalWrite(LED1, LOW);
digitalWrite(LED2, LOW);
digitalWrite(LED3, HIGH);
}
delay(100); // Esperamos 100 ms antes de la siguiente lectura
}