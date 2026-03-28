#include <Arduino.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>

// Configuración de red WiFi (Punto de Acceso)
const char* ssid = "ESP32_Reloj";
const char* password = "12345678";

// Pin del pulsador
#define BTN_PIN 16

// Variables volátiles para la interrupción
volatile int contadorPulsos = 0;
volatile unsigned long ultimoTiempoRebote = 0;
const unsigned long tiempoAntiRebote = 200; // Filtro de 200 ms para evitar rebotes

// Servidor web
AsyncWebServer server(80);
AsyncEventSource events("/events");

// Rutina de Servicio de Interrupción (ISR) para el pulsador
void IRAM_ATTR ISR_Contador() {
  unsigned long tiempoActual = millis();
  if ((tiempoActual - ultimoTiempoRebote) > tiempoAntiRebote) {
    contadorPulsos++;
    ultimoTiempoRebote = tiempoActual;
  }
}

// HTML de la página web
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML>
<html>
<head>
  <title>ESP32 Reloj y Contador</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta charset="UTF-8">
  <style>
    body { font-family: 'Segoe UI', Arial, sans-serif; text-align: center; background-color: #f4f4f9; padding: 20px; }
    .card { background: white; padding: 30px; border-radius: 12px; box-shadow: 0px 4px 15px rgba(0,0,0,0.1); max-width: 400px; margin: 20px auto; }
    .clock { font-size: 56px; font-weight: bold; color: #2c3e50; margin-bottom: 30px; }
    .counter { font-size: 48px; font-weight: bold; color: #e74c3c; }
    .label { font-size: 16px; color: #7f8c8d; text-transform: uppercase; letter-spacing: 1px; margin-bottom: 5px; }
  </style>
</head>
<body>
  <div class="card">
    <h2>⏱️ Panel Web ESP32</h2>
    <hr style="border:0; height:1px; background:#eee; margin:20px 0;">
    
    <div class="label">Tiempo Activo (Reloj)</div>
    <div class="clock" id="reloj">00:00:00</div>
    
    <div class="label">Pulsaciones Totales</div>
    <div class="counter" id="contador">0</div>
  </div>

  <script>
    // Conexión Server-Sent Events (SSE) para recibir datos sin recargar la página
    if (!!window.EventSource) {
      var source = new EventSource('/events');
      source.addEventListener('update', function(e) {
        var data = JSON.parse(e.data);
        document.getElementById('reloj').innerText = data.reloj;
        document.getElementById('contador').innerText = data.pulsos;
      });
    }
  </script>
</body>
</html>
)rawliteral";

unsigned long ultimoEnvio = 0;

void setup() {
  Serial.begin(115200);
  
  // Configuración del botón con resistencia Pull-Up interna
  pinMode(BTN_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BTN_PIN), ISR_Contador, FALLING);

  // Iniciar WiFi AP
  WiFi.softAP(ssid, password);
  Serial.println("\n--- WiFi Iniciado ---");
  Serial.print("Conectate a la red: "); Serial.println(ssid);
  Serial.print("Abre el navegador en: "); Serial.println(WiFi.softAPIP());

  // Rutas del servidor
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", index_html);
  });

  server.addHandler(&events);
  server.begin();
}

void loop() {
  // Enviar actualizaciones a la web exactamente cada 1 segundo (1000 ms)
  if (millis() - ultimoEnvio > 1000) {
    ultimoEnvio = millis();

    // Calcular el reloj interno (tiempo que lleva encendido el ESP32)
    unsigned long segundosTotales = millis() / 1000;
    int horas = segundosTotales / 3600;
    int minutos = (segundosTotales % 3600) / 60;
    int segundos = segundosTotales % 60;
    
    char relojStr[10];
    sprintf(relojStr, "%02d:%02d:%02d", horas, minutos, segundos);

    // Formatear los datos en JSON
    String json = "{\"reloj\":\"" + String(relojStr) + "\", \"pulsos\":" + String(contadorPulsos) + "}";
    
    // Enviar a la web
    events.send(json.c_str(), "update", millis());
  }
}