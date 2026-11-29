// Incluye tipos enteros de ancho fijo, como uint8_t, para estados y pines.
#include <cstdint>

// Pin analógico A2, identificado como D16 en el shield Nano 33 IoT.
const uint8_t LIGHT_PIN = A2;
// Entrada del botón TOUCH 1; el puente Jump7 debe estar conectado.
const uint8_t TOUCH_PIN = 20;
// Salida para el buzzer; el puente Jump2b debe estar conectado.
const uint8_t BUZZER_PIN = 5;
// Salida que controla el LED rojo del semáforo.
const uint8_t RED_PIN = 10;
// Salida que controla el LED amarillo del semáforo.
const uint8_t YELLOW_PIN = 9;
// Salida que controla el LED verde; el puente Jump1b debe estar conectado.
const uint8_t GREEN_PIN = 6;

// Lecturas del sensor inferiores a este valor se interpretan como oscuridad.
const int LIGHT_THRESHOLD = 200;
// Tiempo que debe permanecer estable una entrada para aceptar el botón.
const unsigned long DEBOUNCE_MS = 40;
// Intervalo mínimo entre líneas de telemetría enviadas por el puerto serial.
const unsigned long TELEMETRY_INTERVAL_MS = 500;

// Nombres simbólicos posibles para la fase activa del semáforo.
enum TrafficLight : uint8_t { GREEN, YELLOW, RED };

// El ciclo arranca en verde y esta variable guarda la fase actual.
TrafficLight activeLight = GREEN;
// false selecciona tiempos normales; true selecciona tiempos rápidos.
bool fastMode = false;
// Momento en que comenzó la fase actual, medido con millis().
unsigned long phaseStartedAt = 0;
// Momento en que se envió el último paquete serial.
unsigned long lastTelemetryAt = 0;

// Último valor leído directamente del pin TOUCH.
int lastRawTouch = LOW;
// Valor aceptado como estable después de aplicar antirrebote.
int stableTouch = LOW;
// Instante en que cambió por última vez la lectura cruda del botón.
unsigned long touchChangedAt = 0;
// Conserva cada pulsación hasta el siguiente paquete serial de 500 ms.
bool touchEventPending = false;

// Indica si el sensor detecta un nivel de luz bajo el umbral configurado.
bool lightAlert = false;
// Indica si en este momento está sonando el tono intermitente de oscuridad.
bool darkToneActive = false;
// Instante en que comenzó el tono actual de oscuridad.
unsigned long darkToneStartedAt = 0;
// Instante a partir del cual puede comenzar el siguiente tono de oscuridad.
unsigned long nextDarkToneAt = 0;
// Etapa de la secuencia de dos tonos: 0=libre, 1=tono, 2=pausa, 3=tono.
uint8_t buttonToneStage = 0;
// Instante en que comenzó la etapa actual del sonido del botón.
unsigned long buttonToneStartedAt = 0;

// Devuelve cuántos milisegundos debe durar la fase indicada en el modo actual.
unsigned long phaseDuration(TrafficLight light) {
  // En el modo rápido, verde y rojo duran 2 s y amarillo dura 1 s.
  if (fastMode) {
    // Comprueba si la fase recibida es verde o roja.
    if (light == GREEN || light == RED) return 2000;
    // La única fase restante es amarilla.
    return 1000;
  }
  // En el modo normal, verde y rojo duran 5 s y amarillo dura 2 s.
  if (light == GREEN || light == RED) return 5000;
  // La fase amarilla del modo normal dura 2 s.
  return 2000;
}

// Enciende solo el LED de la fase indicada e inicia su cronómetro.
void setTrafficLight(TrafficLight light, unsigned long now) {
  // Guarda la fase que se está mostrando.
  activeLight = light;
  // Registra cuándo empezó para poder cambiarla sin usar delay().
  phaseStartedAt = now;
  // Enciende el rojo solo cuando la fase solicitada es roja.
  digitalWrite(RED_PIN, light == RED ? HIGH : LOW);
  // Enciende el amarillo solo cuando la fase solicitada es amarilla.
  digitalWrite(YELLOW_PIN, light == YELLOW ? HIGH : LOW);
  // Enciende el verde solo cuando la fase solicitada es verde.
  digitalWrite(GREEN_PIN, light == GREEN ? HIGH : LOW);
}

// Traduce la fase interna a la etiqueta que entiende el monitor Python.
const char *lightName() {
  // Devuelve el nombre español para el estado verde.
  if (activeLight == GREEN) return "VERDE";
  // Devuelve el nombre español para el estado amarillo.
  if (activeLight == YELLOW) return "AMARILLO";
  // Si no es verde ni amarillo, el estado es rojo.
  return "ROJO";
}

// Inicia el doble tono agudo cuando se confirma una pulsación del botón.
void startButtonAlert(unsigned long now) {
  // Detiene antes cualquier tono grave de oscuridad para priorizar el botón.
  if (darkToneActive) {
    // Silencia el buzzer antes de iniciar la nueva alerta.
    noTone(BUZZER_PIN);
    // Registra que el tono de oscuridad ya no está sonando.
    darkToneActive = false;
  }
  // La etapa 1 corresponde al primer tono agudo.
  buttonToneStage = 1;
  // Guarda el instante de inicio del primer tono.
  buttonToneStartedAt = now;
  // Inicia un tono de 1500 Hz; su duración se controla en updateBuzzer().
  tone(BUZZER_PIN, 1500);
}

// Actualiza los tonos sin bloquear el programa con pausas.
void updateBuzzer(unsigned long now) {
  // Tras 100 ms en la etapa 1, termina el primer tono.
  if (buttonToneStage == 1 && now - buttonToneStartedAt >= 100) {
    // Detiene el tono agudo inicial.
    noTone(BUZZER_PIN);
    // Cambia a la etapa de pausa entre los dos tonos.
    buttonToneStage = 2;
    // Comienza a medir la duración de la pausa.
    buttonToneStartedAt = now;
  // Tras 100 ms de pausa, comienza el segundo tono agudo.
  } else if (buttonToneStage == 2 && now - buttonToneStartedAt >= 100) {
    // Inicia el segundo tono de 1500 Hz.
    tone(BUZZER_PIN, 1500);
    // Marca la etapa correspondiente al segundo tono.
    buttonToneStage = 3;
    // Guarda el instante de inicio del segundo tono.
    buttonToneStartedAt = now;
  // Tras 100 ms en la etapa 3, termina el segundo tono.
  } else if (buttonToneStage == 3 && now - buttonToneStartedAt >= 100) {
    // Silencia el buzzer al finalizar la alerta del botón.
    noTone(BUZZER_PIN);
    // Marca la secuencia del botón como terminada.
    buttonToneStage = 0;
  }

  // Mientras suena la alerta del botón, no se modifica el buzzer por oscuridad.
  if (buttonToneStage != 0) return;

  // Si ya no hay oscuridad, detiene el tono grave si aún estaba activo.
  if (!lightAlert) {
    // Evita que el buzzer quede sonando después de superar el umbral.
    if (darkToneActive) noTone(BUZZER_PIN);
    // Registra que no existe un tono grave activo.
    darkToneActive = false;
    // No queda ninguna alerta que actualizar en esta llamada.
    return;
  }

  // Después de 300 ms, termina el tono grave actual.
  if (darkToneActive && now - darkToneStartedAt >= 300) {
    // Detiene el tono de 400 Hz.
    noTone(BUZZER_PIN);
    // Marca el tono como inactivo para iniciar luego el intervalo silencioso.
    darkToneActive = false;
    // Programa el próximo tono para dentro de 700 ms.
    nextDarkToneAt = now + 700;
  // Cuando vence la pausa, inicia un nuevo tono grave de 300 ms.
  } else if (!darkToneActive && (long)(now - nextDarkToneAt) >= 0) {
    // Emite un tono grave de 400 Hz.
    tone(BUZZER_PIN, 400);
    // Recuerda que el tono de oscuridad está sonando.
    darkToneActive = true;
    // Guarda el instante para medir sus 300 ms de duración.
    darkToneStartedAt = now;
  }
}

// Lee el botón y acepta solo transiciones estables durante el antirrebote.
void updateTouch(unsigned long now) {
  // Obtiene el nivel eléctrico actual del pin TOUCH.
  const int rawTouch = digitalRead(TOUCH_PIN);
  // Si cambió la lectura cruda, reinicia el conteo del antirrebote.
  if (rawTouch != lastRawTouch) {
    // Recuerda el nuevo nivel para detectar cambios posteriores.
    lastRawTouch = rawTouch;
    // Registra el instante en que se detectó el cambio.
    touchChangedAt = now;
  }

  // Solo acepta un valor nuevo si ha permanecido estable al menos 40 ms.
  if (rawTouch != stableTouch && now - touchChangedAt >= DEBOUNCE_MS) {
    // Actualiza el nivel confirmado del botón.
    stableTouch = rawTouch;
    // Solo el flanco de subida (LOW a HIGH) cuenta como pulsación.
    if (stableTouch == HIGH) {
      // Alterna entre el modo normal y el modo rápido.
      fastMode = !fastMode;
      // Marca un evento para incluirlo en la siguiente línea de telemetría.
      touchEventPending = true;
      // Inicia el doble tono que confirma el cambio de modo.
      startButtonAlert(now);
    }
  }
}

// Avanza una sola fase del ciclo si ya transcurrió su tiempo configurado.
void updateTrafficLight(unsigned long now) {
  // Sale mientras la fase actual aún no haya cumplido su duración.
  if (now - phaseStartedAt < phaseDuration(activeLight)) return;

  // El orden solicitado es verde seguido de amarillo.
  if (activeLight == GREEN) {
    // Enciende amarillo y reinicia el tiempo de fase.
    setTrafficLight(YELLOW, now);
  // Después de amarillo, el ciclo continúa en rojo.
  } else if (activeLight == YELLOW) {
    // Enciende rojo y reinicia el tiempo de fase.
    setTrafficLight(RED, now);
  // Después de rojo, el ciclo vuelve al verde.
  } else {
    // Enciende verde y reinicia el tiempo para empezar otra vuelta.
    setTrafficLight(GREEN, now);
  }
}

// Imprime una fila CSV con los seis campos acordados con el monitor Python.
void sendTelemetry(unsigned long now, int lightLevel) {
  // Orden CSV: tiempo, luz, evento TOUCH, modo, LED activo y alerta de luz.
  // Campo 1: tiempo transcurrido desde el arranque en milisegundos.
  Serial.print(now);
  // Separa el primer campo del siguiente con una coma.
  Serial.print(',');
  // Campo 2: lectura analógica sin convertir, tal como la entrega analogRead().
  Serial.print(lightLevel);
  // Añade la coma que separa la lectura de luz del evento de botón.
  Serial.print(',');
  // Campo 3: 1 indica una pulsación nueva; 0 indica que no hubo una nueva.
  Serial.print(touchEventPending ? 1 : 0);
  // Añade la coma que separa el evento del modo de operación.
  Serial.print(',');
  // Campo 4: informa si los tiempos seleccionados son normales o rápidos.
  Serial.print(fastMode ? "RAPIDO" : "NORMAL");
  // Añade la coma que separa el modo del color actualmente encendido.
  Serial.print(',');
  // Campo 5: nombre del LED que representa la fase del semáforo.
  Serial.print(lightName());
  // Añade la coma que separa el color del estado de alerta de luz.
  Serial.print(',');
  // Campo 6: 1 indica oscuridad bajo el umbral; 0 indica luz suficiente.
  Serial.println(lightAlert ? 1 : 0);
  // Borra el evento ya enviado para que no se cuente en filas posteriores.
  touchEventPending = false;
}

// Se ejecuta una vez al encender o reiniciar la placa.
void setup() {
  // Abre el puerto serial a 9600 baudios para comunicarse con Python.
  Serial.begin(9600);
  // Configura la entrada del sensor de luz como entrada analógica.
  pinMode(LIGHT_PIN, INPUT);
  // Configura el sensor táctil como entrada digital.
  pinMode(TOUCH_PIN, INPUT);
  // Configura el pin del buzzer como salida.
  pinMode(BUZZER_PIN, OUTPUT);
  // Configura los tres pines de los LED como salidas.
  pinMode(RED_PIN, OUTPUT);
  pinMode(YELLOW_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);

  // Lee el estado inicial del botón para no interpretar el arranque como toque.
  stableTouch = digitalRead(TOUCH_PIN);
  // Hace que la lectura cruda inicial coincida con el estado estable.
  lastRawTouch = stableTouch;
  // Captura el reloj actual para iniciar los contadores de tiempo.
  const unsigned long now = millis();
  // Inicia el contador de la primera fase en el momento del arranque.
  phaseStartedAt = now;
  // Permite que la primera telemetría se envíe después del intervalo indicado.
  lastTelemetryAt = now;
  // Permite que la alerta de oscuridad pueda sonar inmediatamente si hace falta.
  nextDarkToneAt = now;
  // Enciende el LED verde e inicia la primera fase del ciclo.
  setTrafficLight(GREEN, now);
}

// Se repite continuamente; cada función actualiza su tarea sin esperas largas.
void loop() {
  // Lee el reloj una sola vez para mantener consistentes las decisiones del ciclo.
  const unsigned long now = millis();

  // Atiende el botón y detecta una nueva pulsación estable.
  updateTouch(now);
  // Cambia la fase del semáforo cuando vence su duración.
  updateTrafficLight(now);

  // Lee el sensor de luz en cada iteración del ciclo principal.
  const int lightLevel = analogRead(LIGHT_PIN);
  // Activa la alerta si la lectura está por debajo del umbral de oscuridad.
  lightAlert = lightLevel < LIGHT_THRESHOLD;
  // Actualiza los tonos del buzzer según botón y nivel de iluminación.
  updateBuzzer(now);

  // Comprueba si ya venció el intervalo de 500 ms sin bloquear el programa.
  if (now - lastTelemetryAt >= TELEMETRY_INTERVAL_MS) {
    // Guarda este instante para calcular el próximo envío.
    lastTelemetryAt = now;
    // Envía la lectura actual y los estados del semáforo por serial.
    sendTelemetry(now, lightLevel);
  }
}
