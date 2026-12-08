import serial
import matplotlib.pyplot as plt
import matplotlib.animation as animation
from collections import deque

# ============================================================================
# CONFIGURACIÓN DEL PUERTO SERIAL
# ============================================================================
PUERTO_SERIAL = 'COM17'  # <-- CAMBIA ESTO POR EL PUERTO DE TU ARDUINO
BAUDIOS = 9600
MAX_MUESTRAS = 100      # Cantidad de puntos visibles en la ventana deslizante

# Conectar al puerto serial
try:
    ser = serial.Serial(PUERTO_SERIAL, BAUDIOS, timeout=1)
    ser.flushInput()
    print(f"Conectado exitosamente a {PUERTO_SERIAL} a {BAUDIOS} baudios.")
except Exception as e:
    print(f"Error al abrir el puerto {PUERTO_SERIAL}: {e}")
    print("Verifica que el Monitor Serie de Arduino IDE esté cerrado.")
    exit()

# Buffers circulares para almacenar las últimas muestras
datos_adc = deque([0] * MAX_MUESTRAS, maxlen=MAX_MUESTRAS)
datos_porcentaje = deque([0] * MAX_MUESTRAS, maxlen=MAX_MUESTRAS)
eje_x = list(range(MAX_MUESTRAS))

# ============================================================================
# CONFIGURACIÓN DE LA GRÁFICA EN TIEMPO REAL
# ============================================================================
fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(9, 6), sharex=True)
fig.suptitle('Monitor de Luminosidad en Tiempo Real - TEMT6000', fontsize=13, fontweight='bold')

# Subgráfica 1: Porcentaje de luz (0 - 100%)
linea_pct, = ax1.plot(eje_x, datos_porcentaje, color='#f59e0b', linewidth=2)
ax1.set_ylim(-5, 105)
ax1.set_ylabel('Luminosidad (%)')
ax1.grid(True, linestyle='--', alpha=0.5)

# Subgráfica 2: Lectura analógica cruda ADC (0 - 1023)
linea_adc, = ax2.plot(eje_x, datos_adc, color='#2563eb', linewidth=2)
ax2.set_ylim(-50, 1080)
ax2.set_ylabel('Valor ADC (0-1023)')
ax2.set_xlabel('Muestras recientes')
ax2.grid(True, linestyle='--', alpha=0.5)

def actualizar_grafica(frame):
    # Leer todas las líneas acumuladas en el buffer para evitar retrasos
    while ser.in_waiting > 0:
        try:
            linea = ser.readline().decode('utf-8').strip()
            if ',' in linea:
                partes = linea.split(',')
                adc = int(partes[0])
                pct = int(partes[1])

                datos_adc.append(adc)
                datos_porcentaje.append(pct)
        except (ValueError, UnicodeDecodeError):
            pass

    # Actualizar datos de las líneas
    linea_pct.set_ydata(datos_porcentaje)
    linea_adc.set_ydata(datos_adc)
    ax1.set_title(f'Intensidad actual: {datos_porcentaje[-1]} %  (ADC: {datos_adc[-1]})', fontsize=10)

    return linea_pct, linea_adc

# Animación ejecutándose cada 50 ms
ani = animation.FuncAnimation(fig, actualizar_grafica, interval=50, blit=False, cache_frame_data=False)

plt.tight_layout()
plt.show()

# Cerrar puerto al cerrar la ventana de la gráfica
ser.close()
print("Puerto serial cerrado.")
