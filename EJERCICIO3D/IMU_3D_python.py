# ============================================================================
# EJERCICIO 3.B: Gráfica de líneas en tiempo real de aceleración 3D (X, Y, Z)
# ============================================================================

import serial
import matplotlib.pyplot as plt
import matplotlib.animation as animation
from collections import deque

# --- CONFIGURACIÓN DEL PUERTO SERIAL ---
PUERTO_SERIAL = 'COM3'  # Ajusta al puerto COM de tu Arduino Nano 33 IoT
BAUDIOS = 9600
MAX_MUESTRAS = 100      # Ventana deslizante de las últimas 100 muestras

# Inicializar puerto serial
arduino = serial.Serial(PUERTO_SERIAL, BAUDIOS, timeout=1)

# Buffers circulares para cada eje
eje_x = deque(range(MAX_MUESTRAS), maxlen=MAX_MUESTRAS)
datos_ax = deque([0.0] * MAX_MUESTRAS, maxlen=MAX_MUESTRAS)
datos_ay = deque([0.0] * MAX_MUESTRAS, maxlen=MAX_MUESTRAS)
datos_az = deque([0.0] * MAX_MUESTRAS, maxlen=MAX_MUESTRAS)

# Configuración de la figura y las tres líneas de aceleración
fig, ax = plt.subplots(figsize=(10, 5))
linea_x, = ax.plot(eje_x, datos_ax, color='#ef4444', linewidth=1.8, label='Eje X (g)')
linea_y, = ax.plot(eje_x, datos_ay, color='#22c55e', linewidth=1.8, label='Eje Y (g)')
linea_z, = ax.plot(eje_x, datos_az, color='#3b82f6', linewidth=1.8, label='Eje Z (g)')

# Rango típico de ±2.5g (en reposo sobre la mesa Z marcará ~1.0g)
ax.set_ylim(-2.5, 2.5)
ax.set_title('Aceleración 3D en Tiempo Real - IMU LSM6DS3', fontsize=13, fontweight='bold')
ax.set_xlabel('Muestras recientes (20 Hz)')
ax.set_ylabel('Aceleración (g)')
ax.axhline(0, color='gray', linewidth=0.8, linestyle=':')
ax.grid(True, linestyle='--', alpha=0.5)
ax.legend(loc='upper right')

def actualizar_grafica(frame):
    while arduino.in_waiting > 0:
        try:
            linea_texto = arduino.readline().decode('utf-8').strip()
            partes = linea_texto.split(',')
            
            # Validar que llegaron exactamente los 3 valores (ax, ay, az)
            if len(partes) == 3:
                val_x = float(partes[0])
                val_y = float(partes[1])
                val_z = float(partes[2])
                
                datos_ax.append(val_x)
                datos_ay.append(val_y)
                datos_az.append(val_z)
        except ValueError:
            # Descartar tramas incompletas al iniciar la conexión
            pass

    linea_x.set_ydata(datos_ax)
    linea_y.set_ydata(datos_ay)
    linea_z.set_ydata(datos_az)
    return linea_x, linea_y, linea_z

animacion = animation.FuncAnimation(fig, actualizar_grafica, interval=40, blit=True)

try:
    plt.tight_layout()
    plt.show()
finally:
    arduino.close()
    print("Conexión serial finalizada.")
