# SEM4 — Estación meteorológica ESP32 + BME280

## Estado del proyecto
El prototipo físico ESP32 + BME280 fue compilado y cargado correctamente. Se comprobó la transmisión de temperatura, humedad y presión a Arduino Cloud y Firebase Realtime Database, incluyendo diez registros automáticos en el historial de Firebase, fecha y hora UTC, y visualización en el dashboard. Durante las pruebas se observaron desconexiones intermitentes MQTT de Arduino Cloud.

## Hardware
ESP32 Dev Module + BME280 I²C; SDA GPIO21, SCL GPIO22, 3V3 y GND. Librerías: ArduinoIoTCloud, Arduino_ConnectionHandler, Adafruit BME280, Adafruit Unified Sensor, ArduinoJson v7. El paquete ESP32 de Espressif está instalado localmente en versión 3.3.12.

## Credenciales — no publicar
Crear `arduino_secrets.h` copiando `arduino_secrets.h.example` y rellenar SECRET_SSID, SECRET_OPTIONAL_PASS, SECRET_DEVICE_KEY. Crear `firebase_secrets.h` copiando `firebase_secrets.h.example` y rellenar FIREBASE_API_KEY, FIREBASE_EMAIL, FIREBASE_PASSWORD y FIREBASE_DATABASE_URL. **Nunca subir estos archivos reales al repositorio.**

## Compilar
Abrir `Estacion_Meteorologica_ESP32_SEM4.ino` desde esta carpeta. Seleccionar ESP32 Dev Module. Instalar librerías indicadas. Primero ✓ Verificar, luego → Subir solamente si compila. Abrir monitor serial a 115200.

## Evidencia exigida
1. Arduino Cloud: dispositivo asociado al Thing y dashboard con temperatura, humedad, presión y gráfica; variaciones demostradas.
2. Firebase RTDB: `estaciones/ESTACION_001/ultima_lectura` actualizado automáticamente y `historial` con ≥10 lecturas distintas de ESP32, con UTC. La captura anterior del 09/11 marcada `prueba_manual` NO cumple la transmisión automática.
3. Comparar valores y horas entre serial, Arduino Cloud y Firebase; tomar capturas; documentar reconexiones MQTT.
4. Informe PDF en formato BIU con fotos del montaje físico y aportes de participantes.

## Importante
No se debe afirmar que Firebase ya funciona sin ver la actualización del historial. La conexión HTTPS depende de certificados válidos y sincronización del reloj del ESP32; si aparece error HTTP o TLS, revisar diagnóstico antes de cambiar reglas o credenciales.

## Correccion de compilacion en Windows
Se sustituyo ESP32 `HTTPClient.h` por `ArduinoHttpClient.h`, cuya clase es `HttpClient`. Esto evita la colision de nombres entre `HTTPClient.h` y `HttpClient.h` que sucede en Windows cuando se usa Arduino IoT Cloud. Version preparada; la compilacion y las pruebas reales deben realizarse en Arduino IDE.

Para probar conservando tus credenciales existentes, COPIA localmente `arduino_secrets.h` y `firebase_secrets.h` de tu carpeta anterior a esta carpeta, sin enviarlos por chat ni publicarlos en GitHub. Luego abre `Estacion_Meteorologica_ESP32_SEM4.ino` y selecciona ESP32 Dev Module. Verifica antes de subir.


## Entrega y seguridad
Repositorio preparado para publicación. No incluya `arduino_secrets.h` ni `firebase_secrets.h` reales ni capturas con contraseñas. En Arduino IDE seleccione ESP32 Dev Module. Evidencia: compilación y carga correctas, envío a Firebase con >=10 registros y dashboard de Arduino Cloud. El origen del proyecto es físico y no necesita enlace a Wokwi.
