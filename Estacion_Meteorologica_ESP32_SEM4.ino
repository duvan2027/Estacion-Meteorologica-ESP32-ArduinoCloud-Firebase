#include "arduino_secrets.h"
#include "thingProperties.h"       // Original de Arduino Cloud: NO modificar
#include "firebase_secrets.h"       // Nueva configuracion local de Firebase
#include "firebase_ca.h"            // CA publicas para HTTPS verificado
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <ArduinoHttpClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include <cstring>
#include <math.h>

Adafruit_BME280 bme;
bool sensorListo = false;
unsigned long ultimaLectura = 0;
const unsigned long intervalo = 20000;  // 20 segundos (igual que original)
const char* ESTACION_ID = "ESTACION_001";

String firebaseToken;
unsigned long tokenObtenidoMs = 0;
bool ntpInicializado = false;

bool configuracionFirebaseLista() {
  return strlen(FIREBASE_API_KEY) > 0 && strlen(FIREBASE_EMAIL) > 0 &&
         strlen(FIREBASE_PASSWORD) > 0 && strlen(FIREBASE_DATABASE_URL) > 0;
}

// HTTPS: valida el certificado de cada servidor con CAs publicas.
int peticionHttps(const String &url, const char* metodo, const String &cuerpo, String &respuesta) {
  // ArduinoHttpClient no entra en conflicto con Arduino IoT Cloud en Windows.
  const String prefijo = "https://";
  if (!url.startsWith(prefijo)) return -1;
  int inicioRuta = url.indexOf('/', prefijo.length());
  if (inicioRuta < 0) return -1;
  String host = url.substring(prefijo.length(), inicioRuta);
  String ruta = url.substring(inicioRuta);

  WiFiClientSecure cliente;
  cliente.setCACert(FIREBASE_ROOT_CAS);
  cliente.setTimeout(10000);
  HttpClient http(cliente, host, 443);
  http.setHttpResponseTimeout(10000);
  http.beginRequest();
  int inicio = -1;
  if (!strcmp(metodo, "POST")) inicio = http.post(ruta);
  else if (!strcmp(metodo, "PUT")) inicio = http.put(ruta);
  if (inicio != 0) {
    Serial.println("Firebase: fallo al iniciar peticion HTTPS");
    http.stop();
    return inicio < 0 ? inicio : -1;
  }
  http.sendHeader("Content-Type", "application/json");
  http.sendHeader("Content-Length", cuerpo.length());
  http.sendHeader("Connection", "close");
  http.beginBody();
  http.print(cuerpo);
  http.endRequest();
  int codigo = http.responseStatusCode();
  if (codigo > 0) respuesta = http.responseBody();
  http.stop();
  return codigo;
}

bool iniciarSesionFirebase() {
  JsonDocument doc;
  doc["email"] = FIREBASE_EMAIL;
  doc["password"] = FIREBASE_PASSWORD;
  doc["returnSecureToken"] = true;
  String cuerpo;
  serializeJson(doc, cuerpo);
  String respuesta;
  String url = String("https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=") + FIREBASE_API_KEY;
  int codigo = peticionHttps(url, "POST", cuerpo, respuesta);
  if (codigo != 200) {
    Serial.print("Firebase Auth fallo. HTTP: "); Serial.println(codigo);
    // Evitar imprimir el cuerpo de error o credenciales
    return false;
  }
  JsonDocument resultado;
  if (deserializeJson(resultado, respuesta) != DeserializationError::Ok) {
    Serial.println("Firebase Auth: respuesta JSON invalida");
    return false;
  }
  const char* idToken = resultado["idToken"] | "";
  if (!strlen(idToken)) return false;
  firebaseToken = idToken;
  tokenObtenidoMs = millis();
  Serial.println("Firebase Auth: usuario autenticado");
  return true;
}

String fechaUtc() {
  time_t ahora = time(nullptr);
  if (ahora < 1700000000) return ""; // Evitar fechas falsas si no hay sincronizacion
  struct tm utc;
  gmtime_r(&ahora, &utc);
  char buffer[25];
  strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", &utc);
  return String(buffer);
}

void enviarFirebase(float t, float h, float p) {
  if (WiFi.status() != WL_CONNECTED || !configuracionFirebaseLista()) return;
  String fecha = fechaUtc();
  if (fecha.length() == 0) {
    Serial.println("Firebase: esperando sincronizacion de fecha y hora UTC");
    return;
  }
  // Renovar la sesion antes de que expire el token, sin alterar Arduino Cloud.
  if (firebaseToken.isEmpty() || millis() - tokenObtenidoMs > 45UL * 60UL * 1000UL) {
    firebaseToken = "";
    if (!iniciarSesionFirebase()) return;
  }

  JsonDocument lectura;
  lectura["fecha_hora"] = fecha;
  lectura["temperatura"] = t;
  lectura["humedad"] = h;
  lectura["presion"] = p;
  lectura["origen"] = "ESP32_BME280";
  lectura["estacion_id"] = ESTACION_ID;
  String json;
  serializeJson(lectura, json);

  String raiz = String(FIREBASE_DATABASE_URL) + "/estaciones/" + ESTACION_ID;
  String respuesta;
  String urlUltima = raiz + "/ultima_lectura.json?auth=" + firebaseToken;
  int codigoUltima = peticionHttps(urlUltima, "PUT", json, respuesta);
  if (codigoUltima != 200) {
    Serial.print("Firebase ultima_lectura: HTTP "); Serial.println(codigoUltima);
    if (codigoUltima == 401 || codigoUltima == 403) firebaseToken = "";
    return;
  }
  respuesta = "";
  String urlHistorial = raiz + "/historial.json?auth=" + firebaseToken;
  int codigoHistorial = peticionHttps(urlHistorial, "POST", json, respuesta);
  if (codigoHistorial == 200) {
    Serial.println("Firebase: ultima_lectura e historial actualizados");
  } else {
    Serial.print("Firebase historial: HTTP "); Serial.println(codigoHistorial);
    if (codigoHistorial == 401 || codigoHistorial == 403) firebaseToken = "";
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Wire.begin(21, 22);   // Conserva SDA=21 y SCL=22 del original
  sensorListo = bme.begin(0x76);
  if (!sensorListo) sensorListo = bme.begin(0x77);
  if (sensorListo) Serial.println("BME280 detectado");
  else Serial.println("ERROR: BME280 no detectado");

  initProperties();
  ArduinoCloud.begin(ArduinoIoTPreferredConnection);
  setDebugMessageLevel(2);
  ArduinoCloud.printDebugInfo();
  if (!configuracionFirebaseLista()) {
    Serial.println("Firebase: configuracion pendiente en firebase_secrets.h");
  }
}

void loop() {
  ArduinoCloud.update();  // Se conserva de forma continua
  if (WiFi.status() == WL_CONNECTED && !ntpInicializado) {
    configTime(0, 0, "pool.ntp.org", "time.google.com"); // UTC
    ntpInicializado = true;
  }
  if (millis() - ultimaLectura >= intervalo) {
    ultimaLectura = millis();
    if (!sensorListo) {
      Serial.println("Sensor no disponible");
      return;
    }
    float t = bme.readTemperature();
    float h = bme.readHumidity();
    float p = bme.readPressure() / 100.0F;
    if (isnan(t) || isnan(h) || isnan(p)) {
      Serial.println("Error de lectura BME280");
      return;
    }
    temperatura = t;
    humedad = h;
    presion = p;
    Serial.println("--------------------");
    Serial.print("Temperatura: "); Serial.print(temperatura); Serial.println(" C");
    Serial.print("Humedad: "); Serial.print(humedad); Serial.println(" %");
    Serial.print("Presion: "); Serial.print(presion); Serial.println(" hPa");
    enviarFirebase(t, h, p);
  }
}
