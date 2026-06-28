#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <time.h>

const char* ssid = "Wokwi-GUEST";

const char* host = "iot-backend-kohx.onrender.com";
const int port = 443;
const char* path = "/datos";

const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = -21600;
const int daylightOffset_sec = 0;

const int INTERVALO = 20000;
unsigned long tiempoAnterior = 0;

WiFiClientSecure clienteSeguro;

float calcularTemperatura(float base, float variacion, float hora) {
  return base + variacion * sin((hora / 24.0) * 2 * PI);
}

float calcularHumedad(float base, float variacion, float hora) {
  return base - variacion * sin((hora / 24.0) * 2 * PI);
}

float calcularPresion(float base, float variacion, float hora) {
  return base + variacion * sin((hora / 24.0) * 2 * PI);
}

float obtenerHoraReal() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return 12.0;
  return timeinfo.tm_hour + (timeinfo.tm_min / 60.0);
}

String obtenerDatetime() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return "2025-01-01T00:00";
  char buffer[20];
  sprintf(buffer, "%04d-%02d-%02dT%02d:%02d",
    timeinfo.tm_year + 1900,
    timeinfo.tm_mon + 1,
    timeinfo.tm_mday,
    timeinfo.tm_hour,
    timeinfo.tm_min
  );
  return String(buffer);
}

String obtenerHoraTexto() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return "00:00";
  char buffer[10];
  sprintf(buffer, "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
  return String(buffer);
}

void enviarDatosCompleto(
  float tempO, float humO, float presO,
  float tempC, float humC, float presC,
  float tempE, float humE, float presE) {

  if (WiFi.status() != WL_CONNECTED) return;

  clienteSeguro.setInsecure();
  clienteSeguro.setTimeout(30000);

  HTTPClient http;
  http.begin(clienteSeguro, host, port, path);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(30000);

  String json = "{";
  json += "\"timestamp\":\"" + obtenerDatetime() + "\",";
  json += "\"zonas\":[";

  json += "{";
  json += "\"zona\":\"Oeste\",";
  json += "\"temperatura\":" + String(tempO, 2) + ",";
  json += "\"humedad\":" + String(humO, 2) + ",";
  json += "\"presion\":" + String(presO, 2);
  json += "},";

  json += "{";
  json += "\"zona\":\"Central\",";
  json += "\"temperatura\":" + String(tempC, 2) + ",";
  json += "\"humedad\":" + String(humC, 2) + ",";
  json += "\"presion\":" + String(presC, 2);
  json += "},";

  json += "{";
  json += "\"zona\":\"Este\",";
  json += "\"temperatura\":" + String(tempE, 2) + ",";
  json += "\"humedad\":" + String(humE, 2) + ",";
  json += "\"presion\":" + String(presE, 2);
  json += "}";

  json += "]}";

  int httpResponseCode = http.POST(json);

  Serial.print("Datetime: ");
  Serial.println(obtenerDatetime());
  Serial.print("Codigo HTTP: ");
  Serial.println(httpResponseCode);

  if (httpResponseCode < 0) {
    Serial.print("Error: ");
    Serial.println(http.errorToString(httpResponseCode));
  }

  http.end();
}

void setup() {
  Serial.begin(115200);
  Serial.println("Inicio simulacion IoT...");

  WiFi.begin(ssid);
  Serial.print("Conectando a WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi conectado.");

  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  Serial.print("Sincronizando NTP");

  struct tm timeinfo;
  while (!getLocalTime(&timeinfo)) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nHora sincronizada: " + obtenerHoraTexto());
}

void loop() {
  if (millis() - tiempoAnterior >= INTERVALO) {
    tiempoAnterior = millis();

    float horaReal = obtenerHoraReal();

    float tempOeste   = calcularTemperatura(20, 2, horaReal);
    float humOeste    = calcularHumedad(80, 10, horaReal);
    float presOeste   = calcularPresion(920, 10, horaReal);

    float tempCentral = calcularTemperatura(30, 2, horaReal);
    float humCentral  = calcularHumedad(60, 10, horaReal);
    float presCentral = calcularPresion(980, 8, horaReal);

    float tempEste    = calcularTemperatura(37, 3, horaReal);
    float humEste     = calcularHumedad(55, 15, horaReal);
    float presEste    = calcularPresion(1010, 5, horaReal);

    enviarDatosCompleto(
      tempOeste, humOeste, presOeste,
      tempCentral, humCentral, presCentral,
      tempEste, humEste, presEste
    );
  }
}
