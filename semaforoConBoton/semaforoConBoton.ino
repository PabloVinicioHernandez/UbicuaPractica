// Semáforo con sensor touch
// Tocar una vez = enciende el semáforo
// Tocar otra vez = se apaga

int touch = 2;
int rojo = 8;
int amarillo = 9;
int verde = 10;

bool encendido = false;

void setup() {
  pinMode(touch, INPUT);
  pinMode(rojo, OUTPUT);
  pinMode(amarillo, OUTPUT);
  pinMode(verde, OUTPUT);
}

void loop() {
  // Si toco el sensor, cambio entre encendido y apagado
  if (digitalRead(touch) == HIGH) {
    encendido = !encendido;
    delay(300);  // espera para que no cuente el mismo toque dos veces
  }

  if (encendido) {
    // Verde
    digitalWrite(verde, HIGH);
    esperar(3000);
    digitalWrite(verde, LOW);

    // Amarillo
    if (encendido) {
      digitalWrite(amarillo, HIGH);
      esperar(1000);
      digitalWrite(amarillo, LOW);
    }

    // Rojo
    if (encendido) {
      digitalWrite(rojo, HIGH);
      esperar(3000);
      digitalWrite(rojo, LOW);
    }
  }
}

// Espera el tiempo indicado, pero si tocan el sensor, apaga el semáforo
void esperar(int tiempo) {
  for (int i = 0; i < tiempo; i = i + 10) {
    if (digitalRead(touch) == HIGH) {
      encendido = false;
      delay(300);
      return;
    }
    delay(10);
  }
}