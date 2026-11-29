#!/usr/bin/env python3
"""Captura telemetría del Arduino, la guarda en CSV y crea una gráfica."""

# argparse permite recibir el puerto y la duración desde la línea de comandos.
import argparse
# sys se usa para mostrar errores en stderr y definir el código de salida.
import sys
# time proporciona el reloj monotónico usado para medir la duración de captura.
import time
# Path permite formar rutas a los archivos de salida sin concatenar texto manualmente.
from pathlib import Path

# pyplot construye, guarda y muestra los gráficos de Matplotlib.
import matplotlib.pyplot as plt
# pandas convierte las mediciones en una tabla y permite resumirlas.
import pandas as pd
# serial, provisto por pyserial, abre y lee el puerto del Arduino.
import serial

# Velocidad de comunicación; debe coincidir con Serial.begin(9600) del sketch.
BAUD_RATE = 9600
# Umbral de oscuridad; debe mantenerse igual al valor LIGHT_THRESHOLD del firmware.
LIGHT_THRESHOLD = 200
# Nombres y orden de las seis columnas que envía el Arduino por cada línea.
TELEMETRY_COLUMNS = (
    "TIMESTAMP_MS",  # Milisegundos desde que arrancó la placa.
    "LUZ_RAW",  # Valor analógico leído en el sensor TEMT 6000.
    "ESTADO_TOUCH",  # 1 si hubo una pulsación nueva; 0 en otro caso.
    "MODO_SEMAFORO",  # Texto RAPIDO o NORMAL.
    "LED_ACTIVO",  # Color activo: VERDE, AMARILLO o ROJO.
    "ALERTA_LUZ",  # 1 si hay oscuridad; 0 si no la hay.
)
# Nombres más claros que se usarán en la tabla final y el archivo CSV.
DATA_COLUMNS = (
    "Tiempo_s",  # Segundos desde el primer dato recibido por el monitor.
    "Nivel_Luz",  # Lectura analógica del sensor.
    "Boton_Presionado",  # Valor booleano que indica una pulsación.
    "Modo_Tiempo",  # Modo de duración normal o rápida.
    "Color_Semaforo",  # Estado actual del semáforo.
    "Alerta_Oscuridad",  # Valor booleano que indica alerta por poca luz.
)
# millis() usa un contador sin signo de 32 bits que vuelve a cero al desbordarse.
UINT32_MODULUS = 1 << 32


def parse_record(line: str) -> tuple[int, int, bool, str, str, bool]:
    """Valida una línea CSV del Arduino y devuelve sus campos con tipos adecuados."""
    # Divide por comas y elimina espacios o saltos de línea alrededor de cada campo.
    fields = [field.strip() for field in line.split(",")]
    # Rechaza líneas truncadas o con datos extra, que no siguen el protocolo acordado.
    if len(fields) != len(TELEMETRY_COLUMNS):
        # Informa el número de campos esperado y el que llegó.
        raise ValueError(f"se esperaban 6 campos y se recibieron {len(fields)}")

    # Asigna cada posición de la línea a un nombre de variable comprensible.
    timestamp, light, button, mode, color, alert = fields
    # Convierte el tiempo de texto a entero en milisegundos.
    timestamp_ms = int(timestamp)
    # Convierte la lectura del sensor a un entero.
    light_raw = int(light)
    # Convierte el estado del botón a entero para validar que sea 0 o 1.
    button_pressed = int(button)
    # Convierte el estado de alerta a entero para validar que sea 0 o 1.
    alert_active = int(alert)
    # millis() produce valores entre cero y el máximo de un entero sin signo de 32 bits.
    if not 0 <= timestamp_ms < UINT32_MODULUS:
        # Impide aceptar una marca de tiempo imposible para el firmware.
        raise ValueError("TIMESTAMP_MS fuera del rango de millis()")
    # Una lectura de luz negativa no es válida para el formato esperado.
    if light_raw < 0:
        # Reporta el dato inválido para que la línea se descarte.
        raise ValueError("LUZ_RAW no puede ser negativo")
    # Los dos indicadores booleanos del protocolo solo admiten 0 o 1.
    if button_pressed not in (0, 1) or alert_active not in (0, 1):
        # Evita interpretar valores inesperados como verdaderos o falsos.
        raise ValueError("ESTADO_TOUCH y ALERTA_LUZ deben ser 0 o 1")
    # Verifica que el modo tenga uno de los valores que emite el firmware.
    if mode not in ("NORMAL", "RAPIDO"):
        # Explica cuál fue el nombre de modo recibido sin reconocer.
        raise ValueError(f"modo desconocido: {mode}")
    # Verifica que el color sea uno de los estados posibles del semáforo.
    if color not in ("VERDE", "AMARILLO", "ROJO"):
        # Explica cuál fue el nombre de color recibido sin reconocer.
        raise ValueError(f"color desconocido: {color}")
    # Devuelve los números y banderas convertidos a sus tipos de uso.
    return (
        timestamp_ms,  # Entero para calcular el tiempo transcurrido.
        light_raw,  # Entero que se conservará como nivel de luz.
        bool(button_pressed),  # Booleano para contar y graficar pulsaciones.
        mode,  # Texto del modo de tiempo.
        color,  # Texto del color activo.
        bool(alert_active),  # Booleano para resaltar alertas.
    )


def collect_records(port: str, duration: float | None) -> list[tuple]:
    """Lee el puerto serial hasta cumplir la duración o recibir Ctrl+C."""
    # Esta lista acumula una tupla por cada línea válida del Arduino.
    records = []
    # Usa un reloj monotónico, que no cambia si se ajusta la hora del sistema.
    start_time = time.monotonic()
    # Guarda la marca anterior para calcular el tiempo entre filas recibidas.
    previous_timestamp = None
    # Acumula milisegundos transcurridos y luego los convierte a segundos.
    elapsed_ms = 0

    # Abre el puerto a 9600 baudios y limita cada lectura bloqueante a un segundo.
    with serial.Serial(port, BAUD_RATE, timeout=1) as connection:
        # Confirma en pantalla qué puerto se abrió y cómo detener una captura ilimitada.
        print(f"Conectado a {port} a {BAUD_RATE} baudios. Ctrl+C para terminar.")
        # Permite detener con Ctrl+C y conservar los datos recogidos hasta ese momento.
        try:
            # Si duration es None, repite indefinidamente; si no, compara el tiempo.
            while duration is None or time.monotonic() - start_time < duration:
                # Lee bytes hasta recibir un salto de línea o vencer el timeout.
                raw_line = connection.readline()
                # Si no llegó una línea antes del timeout, vuelve al inicio del ciclo.
                if not raw_line:
                    continue
                # Decodifica la línea como UTF-8 y valida sus seis campos CSV.
                try:
                    record = parse_record(raw_line.decode("utf-8").strip())
                # Una línea mal codificada o inválida no termina la captura completa.
                except (UnicodeDecodeError, ValueError) as error:
                    # Informa el problema por stderr, separado de los datos normales.
                    print(f"Línea serial descartada: {error}", file=sys.stderr)
                    # Ignora esta línea y espera el siguiente registro del Arduino.
                    continue

                # El primer campo ya validado es el contador millis() del Arduino.
                timestamp_ms = record[0]
                # Para el primer registro no existe intervalo previo que sumar.
                if previous_timestamp is not None:
                    # Calcula cuántos milisegundos pasaron desde la muestra anterior.
                    delta = timestamp_ms - previous_timestamp
                    # Si el contador volvió a cero, corrige el desbordamiento de 32 bits.
                    if delta < 0:
                        # Suma el módulo para reconstruir el intervalo que cruzó el reinicio.
                        delta += UINT32_MODULUS
                    # Acumula el intervalo para crear un tiempo relativo de captura.
                    elapsed_ms += delta
                # Actualiza la referencia para calcular la próxima diferencia.
                previous_timestamp = timestamp_ms

                # Guarda datos usando los nombres y el orden de DATA_COLUMNS.
                records.append(
                    (
                        elapsed_ms / 1000.0,  # Convierte el tiempo acumulado a segundos.
                        record[1],  # Conserva la lectura cruda del sensor de luz.
                        record[2],  # Conserva si se detectó una pulsación.
                        record[3],  # Conserva el modo de tiempos del semáforo.
                        record[4],  # Conserva el color activo del semáforo.
                        record[5],  # Conserva si estaba activa la alerta de oscuridad.
                    )
                )
        # Captura Ctrl+C dentro del lector para no perder registros ya recibidos.
        except KeyboardInterrupt:
            # Comunica que la captura se detuvo de forma solicitada.
            print("\nCaptura detenida por el usuario.")
    # El bloque with ya cerró el puerto; devuelve los datos acumulados.
    return records


def build_dataframe(records: list[tuple]) -> pd.DataFrame:
    """Crea un DataFrame con nombres de columna y tipos explícitos."""
    # Forma una tabla con las filas recogidas y los nombres definidos arriba.
    df = pd.DataFrame.from_records(records, columns=DATA_COLUMNS)
    # Fija el tiempo como número decimal de doble precisión.
    df["Tiempo_s"] = df["Tiempo_s"].astype("float64")
    # Fija la lectura del sensor como entero de 64 bits.
    df["Nivel_Luz"] = df["Nivel_Luz"].astype("int64")
    # Fija la pulsación como verdadero/falso.
    df["Boton_Presionado"] = df["Boton_Presionado"].astype("bool")
    # Usa el tipo de texto de pandas para el nombre del modo.
    df["Modo_Tiempo"] = df["Modo_Tiempo"].astype("string")
    # Usa el tipo de texto de pandas para el color del semáforo.
    df["Color_Semaforo"] = df["Color_Semaforo"].astype("string")
    # Fija el indicador de oscuridad como verdadero/falso.
    df["Alerta_Oscuridad"] = df["Alerta_Oscuridad"].astype("bool")
    # Entrega la tabla ya tipada al resto del programa.
    return df


def save_report(df: pd.DataFrame, output_directory: Path) -> None:
    """Guarda el histórico, imprime estadísticas y genera el gráfico solicitado."""
    # Construye la ruta completa al archivo CSV dentro de la carpeta de salida.
    csv_path = output_directory / "telemetria_semaforo.csv"
    # Construye la ruta completa a la imagen del reporte.
    image_path = output_directory / "reporte_semaforo.png"
    # Escribe la tabla sin el índice numérico adicional de pandas.
    df.to_csv(csv_path, index=False)

    # Marca las filas donde la alerta acaba de pasar de apagada a encendida.
    alert_started = df["Alerta_Oscuridad"] & ~df["Alerta_Oscuridad"].shift(
        fill_value=False  # Considera apagada la alerta antes de la primera muestra.
    )
    # Separa visualmente el título del resumen estadístico.
    print("\nResumen estadístico:")
    # Muestra estadísticas numéricas como cantidad, promedio, desviación y extremos.
    print(df.describe())
    # Suma los valores verdaderos para contar pulsaciones notificadas por el firmware.
    print(f"\nPulsaciones del botón: {int(df['Boton_Presionado'].sum())}")
    # Cuenta los inicios de alerta, no todas las muestras durante una alerta sostenida.
    print(f"Activaciones de alerta de oscuridad: {int(alert_started.sum())}")
    # Informa dónde se guardó el histórico.
    print(f"Histórico guardado en: {csv_path}")

    # Crea dos gráficos verticales que comparten el eje horizontal del tiempo.
    fig, (light_axis, event_axis) = plt.subplots(
        2,  # Número de filas de gráficos.
        1,  # Número de columnas de gráficos.
        figsize=(12, 8),  # Ancho y alto de la figura en pulgadas.
        sharex=True,  # Alinea ambos gráficos con la misma escala de tiempo.
        constrained_layout=True,  # Ajusta automáticamente títulos, leyendas y márgenes.
    )
    # Acceso corto a los tiempos para reutilizarlos en ambos gráficos.
    time_values = df["Tiempo_s"]
    # Acceso corto al indicador booleano de oscuridad.
    alert_values = df["Alerta_Oscuridad"]

    # Dibuja la lectura de luz como una línea azul en función del tiempo.
    light_axis.plot(
        time_values,  # Coordenadas horizontales en segundos.
        df["Nivel_Luz"],  # Coordenadas verticales de nivel de luz.
        color="tab:blue",  # Color de la línea.
        label="Luz raw",  # Texto de esta serie en la leyenda.
    )
    # Añade el nivel crítico de luz como una línea horizontal roja punteada.
    light_axis.axhline(
        LIGHT_THRESHOLD,  # Altura de la línea, igual al umbral del firmware.
        color="red",  # Color que hace destacar el valor crítico.
        linestyle=":",  # Estilo punteado para distinguir el umbral de las lecturas.
        label=f"Umbral de oscuridad ({LIGHT_THRESHOLD})",  # Descripción para la leyenda.
    )
    # Sombrea las regiones temporales en las que el Arduino activó la alerta.
    light_axis.fill_between(
        time_values,  # Límites de tiempo de cada muestra.
        0,  # Límite inferior relativo del área sombreada.
        1,  # Límite superior relativo, equivalente a la altura completa del gráfico.
        where=alert_values,  # Solo pinta las muestras con alerta activa.
        transform=light_axis.get_xaxis_transform(),  # Usa tiempo en X y altura relativa en Y.
        color="orange",  # Color de fondo para destacar la oscuridad.
        alpha=0.2,  # Transparencia para no ocultar la línea de medición.
        step="mid",  # Mantiene cada estado hasta el punto medio entre muestras.
        label="Alerta de oscuridad",  # Texto explicativo de la zona sombreada.
    )
    # Etiqueta el eje vertical con las unidades sin convertir de analogRead().
    light_axis.set_ylabel("Nivel de luz (raw)")
    # Añade un título descriptivo al primer gráfico.
    light_axis.set_title("Iluminación ambiental y alertas")
    # Añade una cuadrícula tenue para ayudar a leer valores.
    light_axis.grid(True, alpha=0.3)
    # Muestra las etiquetas de las series dibujadas.
    light_axis.legend(loc="best")

    # Asigna una altura diferente a cada color para separar visualmente los eventos.
    color_positions = {"VERDE": 2, "AMARILLO": 1, "ROJO": 0}
    # Elige un color de dibujo coherente con cada estado del semáforo.
    color_styles = {"VERDE": "green", "AMARILLO": "gold", "ROJO": "red"}
    # Marca True en la primera fila y cuando cambia el color respecto a la fila anterior.
    color_changes = df["Color_Semaforo"].ne(df["Color_Semaforo"].shift())
    # Recorre los colores para dibujar cada grupo en su propia altura.
    for color, position in color_positions.items():
        # Selecciona solo las filas donde empieza ese color del semáforo.
        selected = color_changes & df["Color_Semaforo"].eq(color)
        # Dibuja puntos en los instantes en que el semáforo entra en ese color.
        event_axis.scatter(
            time_values[selected],  # Instantes de cambio del color seleccionado.
            [position] * int(selected.sum()),  # Altura fija para distinguir ese color.
            color=color_styles[color],  # Color visual correspondiente al estado.
            marker="o",  # Representa los cambios como círculos.
            s=45,  # Tamaño de los puntos.
            label=f"Semáforo: {color.lower()}",  # Etiqueta legible en la leyenda.
        )

    # Selecciona las muestras que contienen el evento de pulsación.
    button_events = df["Boton_Presionado"]
    # Dibuja triángulos morados en la línea temporal de pulsaciones TOUCH.
    event_axis.scatter(
        time_values[button_events],  # Instantes en que se recibió una pulsación.
        [3] * int(button_events.sum()),  # Altura separada de las filas de colores.
        color="tab:purple",  # Color reservado visualmente para el botón.
        marker="^",  # Triángulo para diferenciar el botón de cambios de luz.
        s=65,  # Tamaño visible del marcador.
        label="Pulsación TOUCH",  # Etiqueta que aparecerá en la leyenda.
    )
    # Define las cuatro posiciones verticales del gráfico de eventos.
    event_axis.set_yticks([0, 1, 2, 3])
    # Sustituye números por nombres entendibles para cada posición.
    event_axis.set_yticklabels(["Rojo", "Amarillo", "Verde", "Botón TOUCH"])
    # Nombra el eje de tiempo compartido por los dos subgráficos.
    event_axis.set_xlabel("Tiempo desde el primer registro (s)")
    # Añade un título al gráfico de estados y pulsaciones.
    event_axis.set_title("Eventos del botón y cambios del semáforo")
    # Dibuja líneas verticales de referencia, sin recargar las filas de eventos.
    event_axis.grid(True, axis="x", alpha=0.3)
    # Muestra la leyenda en dos columnas para aprovechar el espacio disponible.
    event_axis.legend(loc="best", ncol=2)

    # Guarda la figura como PNG con 150 puntos por pulgada.
    fig.savefig(image_path, dpi=150)
    # Confirma dónde quedó el archivo de imagen.
    print(f"Gráfica guardada en: {image_path}")
    # Abre la ventana de Matplotlib para mostrar la figura al usuario.
    plt.show()


def main() -> int:
    """Interpreta opciones, ejecuta la captura y devuelve un código de salida."""
    # Prepara el analizador de argumentos que configura argparse.
    parser = argparse.ArgumentParser(
        # Texto que se muestra con --help.
        description="Captura y grafica la telemetría serial del semáforo."
    )
    # Agrega la opción para elegir el puerto serie conectado al Arduino.
    parser.add_argument(
        "--port",  # Nombre de la opción, por ejemplo --port COM4.
        default="COM3",  # Puerto usado cuando el usuario no indica uno.
        help="Puerto serial del Arduino (por defecto: COM3).",  # Ayuda visible.
    )
    # Agrega la opción para terminar automáticamente tras cierto tiempo.
    parser.add_argument(
        "--duration",  # Nombre de opción para indicar segundos de captura.
        type=float,  # Convierte el argumento a número decimal.
        default=None,  # None significa que continuará hasta Ctrl+C.
        help="Duración de captura en segundos; si se omite, continúa hasta Ctrl+C.",
    )
    # Lee los argumentos que escribió el usuario al iniciar el programa.
    args = parser.parse_args()
    # Rechaza cero o tiempos negativos para evitar una captura sin sentido.
    if args.duration is not None and args.duration <= 0:
        # Muestra el error y termina usando el mecanismo estándar de argparse.
        parser.error("--duration debe ser mayor que cero")

    # Intenta abrir el puerto e iniciar la recopilación de registros.
    try:
        # Guarda los datos obtenidos hasta alcanzar la duración o Ctrl+C.
        records = collect_records(args.port, args.duration)
    # Gestiona errores de pyserial, como puerto inexistente u ocupado.
    except serial.SerialException as error:
        # Envía el diagnóstico al canal de errores, junto al puerto seleccionado.
        print(f"No se pudo usar el puerto serial {args.port}: {error}", file=sys.stderr)
        # Devuelve código distinto de cero para señalar que la ejecución falló.
        return 1

    # Sin filas no se pueden producir estadísticas o gráficos útiles.
    if not records:
        # Avisa que no se crearon archivos por falta de datos.
        print("No se recibieron registros; no se generaron archivos.", file=sys.stderr)
        # Informa al sistema operativo que no hubo una captura válida.
        return 1

    # Localiza la misma carpeta donde se encuentra este script para los resultados.
    output_directory = Path(__file__).resolve().parent
    # Convierte las filas en DataFrame y guarda el CSV, el resumen y la figura.
    save_report(build_dataframe(records), output_directory)
    # Devuelve cero para indicar que la captura y los reportes terminaron bien.
    return 0


# Esta condición distingue la ejecución directa de la importación como módulo.
if __name__ == "__main__":
    # Ejecuta main() y entrega su código de salida al sistema operativo.
    raise SystemExit(main())
