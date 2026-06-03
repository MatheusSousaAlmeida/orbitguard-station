#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>
#include <ThingSpeak.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// =============================
// OrbitGuard Station
// ESP32 + Wokwi + PlatformIO
// =============================

// Wi-Fi para Wokwi
const char* SECRET_SSID = "Wokwi-GUEST";
const char* SECRET_PW = "";

// ThingSpeak: preencha com os dados do seu canal.
// Field 1: Temperatura
// Field 2: Umidade
// Field 3: Nivel de agua
// Field 4: Score de risco
// Field 5: Codigo do alerta
unsigned long channelID = 3395738;
const char* writeAPIKey = "B7KFFTHVQ32YYD03";

WiFiClient client;
WebServer server(80);

#define DHTPIN 15
#define DHTTYPE DHT22
#define WATER_PIN 34
#define BUTTON_PIN 13
#define LED_GREEN_PIN 2
#define LED_YELLOW_PIN 4
#define LED_RED_PIN 5
#define BUZZER_PIN 27

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

const int BUZZER_FREQUENCY = 1000;

DHT dht(DHTPIN, DHTTYPE);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

float temperatura = 0.0;
float umidade = 0.0;
int nivelAgua = 0;
int scoreRisco = 0;
int codigoAlerta = 0;
String nivelRisco = "NORMAL";
String tipoAlerta = "SEM ALERTA";
String mensagemAlerta = "Condicoes normais no momento.";
String ledAtivo = "VERDE";
bool buzzerAtivo = false;
bool buzzerSilenciado = false;

unsigned long ultimaLeitura = 0;
unsigned long ultimoEnvioThingSpeak = 0;
unsigned long ultimoResumoSerial = 0;
unsigned long ultimoCliqueBotao = 0;
unsigned long silenciadoAte = 0;

const unsigned long intervaloLeitura = 2000;
const unsigned long intervaloThingSpeak = 20000;
const unsigned long intervaloResumoSerial = 5000;
const unsigned long tempoSilencioBuzzer = 15000;

const int limiteAguaAtencao = 50;
const int limiteAguaAlto = 75;
const int limiteAguaEmergencia = 88;
const float limiteTemperaturaCalor = 35.0;
const float limiteUmidadeBaixa = 35.0;

String boolToJson(bool value) {
  return value ? "true" : "false";
}

String jsonEscape(String value) {
  value.replace("\\", "\\\\");
  value.replace("\"", "\\\"");
  value.replace("\n", " ");
  value.replace("\r", " ");
  return value;
}

void addDefaultHeaders() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
  server.sendHeader("Cache-Control", "no-store");
}

void sendJson(int statusCode, const String& body) {
  addDefaultHeaders();
  server.send(statusCode, "application/json; charset=UTF-8", body);
}

void ligarBuzzer() {
  tone(BUZZER_PIN, BUZZER_FREQUENCY);
}

void desligarBuzzer() {
  noTone(BUZZER_PIN);
  digitalWrite(BUZZER_PIN, LOW);
}

void conectarWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  Serial.print("Tentando conectar a rede SSID: ");
  Serial.println(SECRET_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(SECRET_SSID, SECRET_PW, 6);

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }

  Serial.println();
  Serial.println("================================");
  Serial.println(" ORBITGUARD STATION ONLINE ");
  Serial.println("================================");
  Serial.print("SSID: ");
  Serial.println(WiFi.SSID());
  Serial.print("IP interno do Wokwi: ");
  Serial.println(WiFi.localIP());
  Serial.print("MAC Address: ");
  Serial.println(WiFi.macAddress());
  Serial.println("Dashboard HTTP: http://localhost:8181");
  Serial.println("================================");
}

void atualizarSensores() {
  int leituraAnalogica = analogRead(WATER_PIN);
  nivelAgua = map(leituraAnalogica, 0, 4095, 0, 100);
  nivelAgua = constrain(nivelAgua, 0, 100);

  float t = dht.readTemperature();
  if (!isnan(t)) {
    temperatura = t;
  }

  float h = dht.readHumidity();
  if (!isnan(h)) {
    umidade = h;
  }
}

void calcularRisco() {
  int scoreAgua = map(nivelAgua, 0, 100, 0, 65);
  int scoreTemperatura = 0;
  int scoreUmidade = 0;

  if (temperatura > 25.0) {
    scoreTemperatura = (int)((temperatura - 25.0) * 2.0);
    scoreTemperatura = constrain(scoreTemperatura, 0, 25);
  }

  if (umidade > 0.0 && umidade < limiteUmidadeBaixa) {
    scoreUmidade = 10;
  }

  scoreRisco = constrain(scoreAgua + scoreTemperatura + scoreUmidade, 0, 100);

  if (nivelAgua >= limiteAguaEmergencia || scoreRisco >= 90) {
    nivelRisco = "EMERGÊNCIA";
    tipoAlerta = "RISCO CRÍTICO DE ENCHENTE";
    mensagemAlerta = "Nivel da água em faixa critica. Acionar plano de evacuação.";
    codigoAlerta = 4;
  } else if (nivelAgua >= limiteAguaAlto || scoreRisco >= 75) {
    nivelRisco = "ALTO";
    tipoAlerta = "RISCO DE ENCHENTE";
    mensagemAlerta = "Nivel da água acima do limite seguro. Monitorar e preparar resposta.";
    codigoAlerta = 3;
  } else if (nivelAgua >= limiteAguaAtencao || temperatura >= limiteTemperaturaCalor || scoreRisco >= 55) {
    nivelRisco = "MODERADO";
    tipoAlerta = "ATENCAO AMBIENTAL";
    mensagemAlerta = "Condições exigem acompanhamento da area monitorada.";
    codigoAlerta = 2;
  } else if (scoreRisco >= 35) {
    nivelRisco = "ATENCAO";
    tipoAlerta = "OBSERVACAO";
    mensagemAlerta = "Pequena variacao detectada. Manter monitoramento.";
    codigoAlerta = 1;
  } else {
    nivelRisco = "NORMAL";
    tipoAlerta = "SEM ALERTA";
    mensagemAlerta = "Condições normais no momento.";
    codigoAlerta = 0;
  }
}

void atualizarAtuadores() {
  digitalWrite(LED_GREEN_PIN, LOW);
  digitalWrite(LED_YELLOW_PIN, LOW);
  digitalWrite(LED_RED_PIN, LOW);

  if (codigoAlerta >= 3) {
    digitalWrite(LED_RED_PIN, HIGH);
    ledAtivo = "VERMELHO";
  } else if (codigoAlerta == 2) {
    digitalWrite(LED_YELLOW_PIN, HIGH);
    ledAtivo = "AMARELO";
  } else {
    digitalWrite(LED_GREEN_PIN, HIGH);
    ledAtivo = "VERDE";
  }

  if (buzzerSilenciado && millis() > silenciadoAte) {
    buzzerSilenciado = false;
  }

  bool deveTocar = codigoAlerta >= 3 && !buzzerSilenciado;
  buzzerAtivo = deveTocar;

  if (deveTocar) {
    ligarBuzzer();
  } else {
    desligarBuzzer();
  }
}

void verificarBotao() {
  bool botaoPressionado = digitalRead(BUTTON_PIN) == LOW;

  if (botaoPressionado && millis() - ultimoCliqueBotao > 500) {
    ultimoCliqueBotao = millis();
    buzzerSilenciado = true;
    silenciadoAte = millis() + tempoSilencioBuzzer;
    desligarBuzzer();
    buzzerAtivo = false;
    Serial.println("[Botao] Buzzer silenciado temporariamente.");
  }
}

void atualizarDisplay() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("OrbitGuard Station");
  display.println("---------------------");
  display.print("Temp: ");
  display.print(temperatura, 1);
  display.println(" C");
  display.print("Umid: ");
  display.print(umidade, 0);
  display.println(" %");
  display.print("Agua: ");
  display.print(nivelAgua);
  display.println(" %");
  display.print("Score: ");
  display.println(scoreRisco);
  display.print("Risco: ");
  display.println(nivelRisco);
  display.display();
}

String buildLeiturasJson() {
  String json = "{";
  json += "\"dispositivo\":\"OrbitGuard Station\",";
  json += "\"temperatura\":";
  json += String(temperatura, 1);
  json += ",";
  json += "\"umidade\":";
  json += String(umidade, 1);
  json += ",";
  json += "\"nivelAgua\":";
  json += String(nivelAgua);
  json += ",";
  json += "\"unidadeNivelAgua\":\"%\",";
  json += "\"atualizadoEmMs\":";
  json += String(millis());
  json += "}";
  return json;
}

String buildRiscoJson() {
  String json = "{";
  json += "\"risco\":\"";
  json += jsonEscape(nivelRisco);
  json += "\",";
  json += "\"score\":";
  json += String(scoreRisco);
  json += ",";
  json += "\"codigoAlerta\":";
  json += String(codigoAlerta);
  json += ",";
  json += "\"tipoAlerta\":\"";
  json += jsonEscape(tipoAlerta);
  json += "\",";
  json += "\"mensagem\":\"";
  json += jsonEscape(mensagemAlerta);
  json += "\"";
  json += "}";
  return json;
}

String buildAtuadoresJson() {
  String json = "{";
  json += "\"ledAtivo\":\"";
  json += ledAtivo;
  json += "\",";
  json += "\"ledVerde\":";
  json += boolToJson(digitalRead(LED_GREEN_PIN) == HIGH);
  json += ",";
  json += "\"ledAmarelo\":";
  json += boolToJson(digitalRead(LED_YELLOW_PIN) == HIGH);
  json += ",";
  json += "\"ledVermelho\":";
  json += boolToJson(digitalRead(LED_RED_PIN) == HIGH);
  json += ",";
  json += "\"buzzerAtivo\":";
  json += boolToJson(buzzerAtivo);
  json += ",";
  json += "\"buzzerSilenciado\":";
  json += boolToJson(buzzerSilenciado);
  json += "}";
  return json;
}

String buildStatusJson() {
  String json = "{";
  json += "\"dispositivo\":\"OrbitGuard Station\",";
  json += "\"wifiConectado\":";
  json += boolToJson(WiFi.status() == WL_CONNECTED);
  json += ",";
  json += "\"ssid\":\"";
  json += String(WiFi.SSID());
  json += "\",";
  json += "\"ip\":\"";
  json += WiFi.localIP().toString();
  json += "\",";
  json += "\"mac\":\"";
  json += WiFi.macAddress();
  json += "\",";
  json += "\"uptimeSegundos\":";
  json += String(millis() / 1000);
  json += ",";
  json += "\"thingspeakConfigurado\":";
  json += boolToJson(channelID != 0 && String(writeAPIKey) != "SUA_NOVA_WRITE_API_KEY");
  json += ",";
  json += "\"dashboard\":\"http://localhost:8181\"";
  json += "}";
  return json;
}

String buildApiIndexJson() {
  String json = "{";
  json += "\"nome\":\"OrbitGuard Station API\",";
  json += "\"endpoints\":[";
  json += "\"GET /api/leituras\",";
  json += "\"GET /api/risco\",";
  json += "\"GET /api/atuadores\",";
  json += "\"GET /api/status\"";
  json += "]}";
  return json;
}

const char index_html[] PROGMEM = R"HTML(
<!doctype html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>OrbitGuard Station</title>
  <style>
    :root {
      color-scheme: dark;
      font-family: Arial, Helvetica, sans-serif;
      background: #070b18;
      color: #f6f7fb;
    }
    body {
      margin: 0;
      padding: 24px;
      background: radial-gradient(circle at top, #12215a 0, #070b18 40%, #05060d 100%);
    }
    main {
      max-width: 1040px;
      margin: 0 auto;
    }
    header {
      margin-bottom: 24px;
    }
    h1 {
      margin: 12px 0 6px;
      font-size: 38px;
    }
    p {
      color: #c9d3ff;
      line-height: 1.5;
    }
    .grid {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(210px, 1fr));
      gap: 16px;
      margin-bottom: 16px;
    }
    .card {
      background: rgba(255, 255, 255, 0.08);
      border: 1px solid rgba(255, 255, 255, 0.12);
      border-radius: 18px;
      padding: 18px;
      box-shadow: 0 18px 50px rgba(0, 0, 0, 0.25);
    }
    .card small {
      color: #9fb0ff;
      text-transform: uppercase;
      letter-spacing: 0.06em;
    }
    .value {
      margin-top: 10px;
      font-size: 32px;
      font-weight: 700;
    }
    .status {
      padding: 20px;
      border-radius: 18px;
      background: rgba(43, 228, 255, 0.12);
      border: 1px solid rgba(43, 228, 255, 0.35);
      margin-bottom: 16px;
    }
    .risk {
      font-size: 30px;
      font-weight: 800;
      margin: 8px 0;
    }
    .endpoints code {
      display: block;
      padding: 10px;
      margin: 8px 0;
      border-radius: 10px;
      background: rgba(0, 0, 0, 0.25);
      color: #a7ffce;
    }
    footer {
      color: #9fb0ff;
      margin-top: 24px;
      font-size: 13px;
    }
  </style>
</head>
<body>
  <main>
    <header>
      <h1>OrbitGuard Station</h1>
    </header>

    <section class="status">
      <small>Status de risco</small>
      <div id="risco" class="risk">Carregando...</div>
      <div id="mensagem">Aguardando leitura dos sensores.</div>
    </section>

    <section class="grid">
      <div class="card"><small>Temperatura</small><div class="value"><span id="temperatura">--</span> C</div></div>
      <div class="card"><small>Umidade</small><div class="value"><span id="umidade">--</span> %</div></div>
      <div class="card"><small>Nivel da agua</small><div class="value"><span id="agua">--</span> %</div></div>
      <div class="card"><small>Score de risco</small><div class="value"><span id="score">--</span></div></div>
    </section>

    <section class="grid">
      <div class="card"><small>LED ativo</small><div class="value" id="led">--</div></div>
      <div class="card"><small>Buzzer</small><div class="value" id="buzzer">--</div></div>
      <div class="card"><small>Wi-Fi</small><div class="value" id="wifi">--</div></div>
      <div class="card"><small>IP</small><div class="value" id="ip" style="font-size:22px">--</div></div>
    </section>

    <section class="card endpoints">
      <h2>Endpoints JSON</h2>
      <code>GET /api/leituras</code>
      <code>GET /api/risco</code>
      <code>GET /api/atuadores</code>
      <code>GET /api/status</code>
    </section>
  </main>

  <script>
    async function getJson(url) {
      const response = await fetch(url, { cache: 'no-store' });
      return response.json();
    }

    async function atualizarDashboard() {
      try {
        const leituras = await getJson('/api/leituras');
        const risco = await getJson('/api/risco');
        const atuadores = await getJson('/api/atuadores');
        const status = await getJson('/api/status');

        document.getElementById('temperatura').textContent = leituras.temperatura;
        document.getElementById('umidade').textContent = leituras.umidade;
        document.getElementById('agua').textContent = leituras.nivelAgua;
        document.getElementById('score').textContent = risco.score;
        document.getElementById('risco').textContent = risco.risco + ' - ' + risco.tipoAlerta;
        document.getElementById('mensagem').textContent = risco.mensagem;
        document.getElementById('led').textContent = atuadores.ledAtivo;
        document.getElementById('buzzer').textContent = atuadores.buzzerAtivo ? 'ATIVO' : (atuadores.buzzerSilenciado ? 'SILENCIADO' : 'INATIVO');
        document.getElementById('wifi').textContent = status.wifiConectado ? 'ONLINE' : 'OFFLINE';
        document.getElementById('ip').textContent = status.ip;
      } catch (error) {
        document.getElementById('mensagem').textContent = 'Erro ao atualizar dashboard: ' + error;
      }
    }

    atualizarDashboard();
    setInterval(atualizarDashboard, 3000);
  </script>
</body>
</html>
)HTML";

void handleRoot() {
  addDefaultHeaders();
  server.send(200, "text/html; charset=UTF-8", index_html);
}

void handleApiIndex() {
  sendJson(200, buildApiIndexJson());
}

void handleApiLeituras() {
  atualizarSensores();
  calcularRisco();
  sendJson(200, buildLeiturasJson());
}

void handleApiRisco() {
  atualizarSensores();
  calcularRisco();
  sendJson(200, buildRiscoJson());
}

void handleApiAtuadores() {
  atualizarAtuadores();
  sendJson(200, buildAtuadoresJson());
}

void handleApiStatus() {
  sendJson(200, buildStatusJson());
}

void handleNotFound() {
  String json = "{";
  json += "\"erro\":\"Endpoint nao encontrado\",";
  json += "\"rota\":\"";
  json += jsonEscape(server.uri());
  json += "\",";
  json += "\"api\":\"/api\"";
  json += "}";
  sendJson(404, json);
}

void configurarServidor() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api", HTTP_GET, handleApiIndex);
  server.on("/api/leituras", HTTP_GET, handleApiLeituras);
  server.on("/api/risco", HTTP_GET, handleApiRisco);
  server.on("/api/atuadores", HTTP_GET, handleApiAtuadores);
  server.on("/api/status", HTTP_GET, handleApiStatus);

  server.on("/temperature", HTTP_GET, []() {
    sendJson(200, String("{\"temperatura\":") + String(temperatura, 1) + "}");
  });

  server.on("/humidity", HTTP_GET, []() {
    sendJson(200, String("{\"umidade\":") + String(umidade, 1) + "}");
  });

  server.on("/water", HTTP_GET, []() {
    sendJson(200, String("{\"nivelAgua\":") + String(nivelAgua) + "}");
  });

  server.on("/alert", HTTP_GET, []() {
    sendJson(200, buildRiscoJson());
  });

  server.onNotFound(handleNotFound);
  server.begin();
}

void sendThingSpeak() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[ThingSpeak] Wi-Fi desconectado. Dados nao enviados.");
    return;
  }

  if (channelID == 0 || String(writeAPIKey) == "SUA_NOVA_WRITE_API_KEY" || String(writeAPIKey) == "") {
    Serial.println("[ThingSpeak] Nao configurado. Informe Channel ID e Write API Key.");
    return;
  }

  ThingSpeak.setField(1, temperatura);
  ThingSpeak.setField(2, umidade);
  ThingSpeak.setField(3, nivelAgua);
  ThingSpeak.setField(4, scoreRisco);
  ThingSpeak.setField(5, codigoAlerta);

  int status = ThingSpeak.writeFields(channelID, writeAPIKey);

  if (status == 200) {
    Serial.println("[ThingSpeak] Dados enviados com sucesso.");
  } else {
    Serial.print("[ThingSpeak] Erro ao enviar. Codigo: ");
    Serial.println(status);
  }
}

void imprimirResumoSerial() {
  Serial.println("--------------------------------");
  Serial.print("Temperatura: ");
  Serial.print(temperatura, 1);
  Serial.println(" C");
  Serial.print("Umidade: ");
  Serial.print(umidade, 1);
  Serial.println(" %");
  Serial.print("Nivel da agua: ");
  Serial.print(nivelAgua);
  Serial.println(" %");
  Serial.print("Score de risco: ");
  Serial.println(scoreRisco);
  Serial.print("Risco: ");
  Serial.println(nivelRisco);
  Serial.print("Alerta: ");
  Serial.println(mensagemAlerta);
  Serial.print("LED: ");
  Serial.println(ledAtivo);
  Serial.print("Buzzer: ");
  Serial.println(buzzerAtivo ? "ATIVO" : "INATIVO");
  Serial.println("--------------------------------");
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println(" ORBITGUARD STATION - BOOT ");
  Serial.println("================================");

  dht.begin();
  Wire.begin(21, 22);

  pinMode(WATER_PIN, INPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_GREEN_PIN, OUTPUT);
  pinMode(LED_YELLOW_PIN, OUTPUT);
  pinMode(LED_RED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(LED_GREEN_PIN, LOW);
  digitalWrite(LED_YELLOW_PIN, LOW);
  digitalWrite(LED_RED_PIN, LOW);
  desligarBuzzer();

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("[OLED] Falha ao iniciar o display SSD1306.");
  } else {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("OrbitGuard");
    display.println("Inicializando...");
    display.display();
  }

  conectarWiFi();
  ThingSpeak.begin(client);
  configurarServidor();

  Serial.println("Servidor HTTP iniciado.");
  Serial.println("Abra no navegador: http://localhost:8181");
  Serial.println("API: http://localhost:8181/api");

  atualizarSensores();
  calcularRisco();
  atualizarAtuadores();
  atualizarDisplay();
  imprimirResumoSerial();
}

void loop() {
  conectarWiFi();
  server.handleClient();
  verificarBotao();

  if (millis() - ultimaLeitura >= intervaloLeitura) {
    ultimaLeitura = millis();
    atualizarSensores();
    calcularRisco();
    atualizarAtuadores();
    atualizarDisplay();
  }

  if (millis() - ultimoResumoSerial >= intervaloResumoSerial) {
    ultimoResumoSerial = millis();
    imprimirResumoSerial();
  }

  if (millis() - ultimoEnvioThingSpeak >= intervaloThingSpeak) {
    ultimoEnvioThingSpeak = millis();
    sendThingSpeak();
  }
}