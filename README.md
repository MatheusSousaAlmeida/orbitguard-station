# OrbitGuard Station - Monitoramento ambiental inteligente


O **OrbitGuard Station** é um protótipo IoT simulado com ESP32 para monitoramento ambiental de áreas de risco com satélites, com foco em situações como enchentes, calor extremo e necessidade de alerta local.

A estação coleta dados de temperatura, umidade e nível da água, calcula um score de risco e aciona alertas visuais e sonoros conforme a gravidade da situação.



## Funcionalidades

* Monitoramento da temperatura ambiente.
* Monitoramento da umidade ambiente.
* Simulação do nível da água por potenciômetro.
* Cálculo automático do score de risco.
* Classificação do risco em Normal, Atenção, Moderado, Alto e Emergência.
* Alerta visual com LEDs verde, amarelo e vermelho.
* Alerta sonoro com buzzer em situações críticas.
* Botão para silenciar temporariamente o buzzer.
* Interface local com display OLED.
* Dashboard HTTP local hospedado no ESP32.
* API REST com endpoints JSON.
* Envio dos dados para gráficos no ThingSpeak.

## Tecnologias Utilizadas

* ESP32
* PlatformIO
* Wokwi Simulator
* Arduino Framework
* DHT22
* Potenciômetro
* Botão
* LEDs
* Buzzer
* Display OLED SSD1306
* Wi-Fi
* WebServer do ESP32
* API REST
* HTTP
* ThingSpeak

## Componentes

| Componente           | Função                                       |
| -------------------- | -------------------------------------------- |
| ESP32                | Controlador principal do protótipo           |
| DHT22                | Mede temperatura e umidade                   |
| Potenciômetro        | Simula o nível da água de 0% a 100%          |
| Botão                | Silencia temporariamente o buzzer            |
| LED verde            | Indica situação normal ou atenção leve       |
| LED amarelo          | Indica risco moderado                        |
| LED vermelho         | Indica risco alto ou emergência              |
| Buzzer               | Emite alerta sonoro em situações críticas    |
| Display OLED SSD1306 | Exibe os dados localmente no dispositivo     |
| ThingSpeak           | Exibe gráficos históricos dos dados enviados |

## Requisitos Atendidos

| Requisito da disciplina               | Como foi atendido                   |
| ------------------------------------- | ----------------------------------- |
| Simulação no Wokwi ou montagem física | Projeto simulado no Wokwi           |
| 2 entradas                            | DHT22 e potenciômetro               |
| 2 saídas                              | LEDs e buzzer                       |
| 1 interface local                     | Display OLED SSD1306                |
| Comunicação via Wi-Fi                 | ESP32 conectado à rede Wokwi-GUEST  |
| WebServer, API REST e/ou MQTT         | WebServer local com API REST        |
| 3 endpoints JSON ou tópicos MQTT      | 4 endpoints principais documentados |
| Dashboard/interface para visualização | Dashboard web local e ThingSpeak    |

## Entradas do Protótipo

O projeto possui três entradas:

| Entrada       | Função                            |
| ------------- | --------------------------------- |
| DHT22         | Mede temperatura e umidade        |
| Potenciômetro | Simula o nível da água            |
| Botão         | Silencia temporariamente o buzzer |

O potenciômetro representa o nível da água em uma escala de 0% a 100%.

## Saídas do Protótipo

O projeto possui quatro saídas principais:

| Saída        | Função                                          |
| ------------ | ----------------------------------------------- |
| LED verde    | Indica estado normal ou atenção                 |
| LED amarelo  | Indica risco moderado                           |
| LED vermelho | Indica risco alto ou emergência                 |
| Buzzer       | Emite alerta sonoro em risco alto ou emergência |

## Interface Local

O projeto utiliza um display OLED SSD1306 como interface local.

O display exibe:

* nome do projeto;
* temperatura;
* umidade;
* nível da água;
* score de risco;
* situação atual.

Exemplo de exibição:

```text
OrbitGuard Station
Temp: 31.5 C
Umid: 60 %
Agua: 76 %
Score: 82
Risco: ALTO
```

## Regras do Protótipo

O sistema calcula um score de risco de 0 a 100 com base em três fatores:

* nível da água;
* temperatura;
* umidade.

A classificação do risco segue as regras abaixo:

| Situação   | Código | Condição                                                                                  | LED      | Buzzer    |
| ---------- | -----: | ----------------------------------------------------------------------------------------- | -------- | --------- |
| NORMAL     |      0 | Score menor que 35                                                                        | Verde    | Desligado |
| ATENÇÃO    |      1 | Score maior ou igual a 35                                                                 | Verde    | Desligado |
| MODERADO   |      2 | Água maior ou igual a 50%, temperatura maior ou igual a 35°C ou score maior ou igual a 55 | Amarelo  | Desligado |
| ALTO       |      3 | Água maior ou igual a 75% ou score maior ou igual a 75                                    | Vermelho | Ligado    |
| EMERGÊNCIA |      4 | Água maior ou igual a 88% ou score maior ou igual a 90                                    | Vermelho | Ligado    |

## Gatilhos de Alerta

### Situação Normal

Quando o score de risco está abaixo de 35, o sistema considera a situação normal.

Resultado:

* LED verde ligado;
* LED amarelo desligado;
* LED vermelho desligado;
* buzzer desligado.

Exemplo:

```text
Nível da água: 20%
Temperatura: 24°C
Umidade: 60%
Score: 13
Situação: NORMAL
```

### Situação de Atenção

Quando o score de risco fica maior ou igual a 35, o sistema entra em atenção.

Resultado:

* LED verde ligado;
* buzzer desligado;
* dashboard exibe observação.

Exemplo:

```text
Score: 35
Situação: ATENÇÃO
```

### Situação Moderada

Quando o nível da água chega a 50%, ou a temperatura chega a 35°C, ou o score chega a 55, o sistema entra em risco moderado.

Resultado:

* LED amarelo ligado;
* buzzer desligado;
* dashboard exibe alerta ambiental.

Exemplo:

```text
Nível da água: 55%
Situação: MODERADO
```

### Situação Alta

Quando o nível da água chega a 75%, ou o score chega a 75, o sistema entra em risco alto.

Resultado:

* LED vermelho ligado;
* buzzer ligado;
* dashboard exibe risco de enchente.

Exemplo:

```text
Nível da água: 78%
Situação: ALTO
```

### Situação de Emergência

Quando o nível da água chega a 88%, ou o score chega a 90, o sistema entra em emergência.

Resultado:

* LED vermelho ligado;
* buzzer ligado;
* dashboard exibe risco crítico.

Exemplo:

```text
Nível da água: 90%
Situação: EMERGÊNCIA
```

## Botão de Silenciamento

O botão físico/simulado permite silenciar temporariamente o buzzer por 15 segundos.

Mesmo com o buzzer silenciado, o LED vermelho continua ligado caso o risco continue alto ou em emergência.

O botão não cancela o alerta. Ele apenas silencia o som temporariamente.

## Buzzer

O buzzer é acionado usando as funções `tone()` e `noTone()`.

Essa abordagem foi utilizada porque, no Wokwi, o componente buzzer/piezo pode não emitir som corretamente apenas com `digitalWrite(HIGH)`.

Lógica principal:

```cpp
bool deveTocar = codigoAlerta >= 3 && !buzzerSilenciado;
buzzerAtivo = deveTocar;

if (deveTocar) {
  tone(BUZZER_PIN, 1000);
} else {
  noTone(BUZZER_PIN);
}
```

O buzzer toca quando:

* o código de alerta é 3, ou seja, situação ALTO;
* ou o código de alerta é 4, ou seja, situação EMERGÊNCIA;
* e o buzzer não está silenciado pelo botão.

## Comunicação

O projeto utiliza comunicação via Wi-Fi.

Para o Wokwi, a rede configurada é:

```cpp
const char* SECRET_SSID = "Wokwi-GUEST";
const char* SECRET_PW = "";
```

Para rodar em uma placa ESP32 fisica, troque pelo nome e senha da sua rede:

```cpp
const char* SECRET_SSID = "NOME_DA_REDE";
const char* SECRET_PW = "SENHA_DA_REDE";
```

Com a conexão Wi-Fi, o ESP32 hospeda um WebServer local e disponibiliza uma API REST com endpoints JSON.

## Protocolo Utilizado

O protocolo escolhido para o projeto foi:

* WebServer local no ESP32;
* API REST;
* endpoints JSON;
* envio HTTP para ThingSpeak.

MQTT não foi utilizado neste projeto porque o requisito da disciplina permite o uso de WebServer, API REST e/ou MQTT.

Neste MVP, a API REST foi escolhida por facilitar os testes, a documentação e a demonstração diretamente pelo navegador.

## Dashboard HTTP

O ESP32 hospeda uma página web local com os principais dados do protótipo.

O dashboard exibe:

* temperatura;
* umidade;
* nível da água;
* score de risco;
* status de risco;
* mensagem de alerta;
* LED ativo;
* status do buzzer;
* status do Wi-Fi;
* IP do dispositivo.

No Wokwi for VS Code, o dashboard pode ser acessado por:

```text
http://localhost:8181
```

Caso a porta esteja ocupada, altere ela no arquivo:

```text
orbitguard-station/wokwi.toml
```

Exemplo:

```toml
[[net.forward]]
from = "localhost:8182"
to = "target:80"
```

Nesse caso, o dashboard será acessado por:

```text
http://localhost:8182
```

## API REST

A API REST do ESP32 disponibiliza os seguintes endpoints principais:

| Método | Endpoint         | Descrição                                       |
| ------ | ---------------- | ----------------------------------------------- |
| GET    | `/api`           | Lista os endpoints disponíveis                  |
| GET    | `/api/leituras`  | Retorna temperatura, umidade e nível da água    |
| GET    | `/api/risco`     | Retorna score, código, tipo e mensagem de risco |
| GET    | `/api/atuadores` | Retorna o estado dos LEDs e do buzzer           |
| GET    | `/api/status`    | Retorna informações de Wi-Fi, IP, MAC e uptime  |

## Exemplos de Respostas JSON

### GET `/api/leituras`

```json
{
  "dispositivo": "OrbitGuard Station",
  "temperatura": 31.5,
  "umidade": 60.0,
  "nivelAgua": 76,
  "unidadeNivelAgua": "%",
  "atualizadoEmMs": 213279
}
```

O campo `unidadeNivelAgua` indica que o nível da água é representado em porcentagem.

### GET `/api/risco`

```json
{
  "risco": "ALTO",
  "score": 82,
  "codigoAlerta": 3,
  "tipoAlerta": "RISCO DE ENCHENTE",
  "mensagem": "Nivel da agua acima do limite seguro. Monitorar e preparar resposta."
}
```

### GET `/api/atuadores`

```json
{
  "ledAtivo": "VERMELHO",
  "ledVerde": false,
  "ledAmarelo": false,
  "ledVermelho": true,
  "buzzerAtivo": true,
  "buzzerSilenciado": false
}
```

### GET `/api/status`

```json
{
  "dispositivo": "OrbitGuard Station",
  "wifiConectado": true,
  "ssid": "Wokwi-GUEST",
  "ip": "10.10.0.2",
  "mac": "AA:BB:CC:DD:EE:FF",
  "uptimeSegundos": 120,
  "thingspeakConfigurado": true,
  "dashboard": "http://localhost:8181"
}
```

## ThingSpeak

O projeto envia os dados para um canal do ThingSpeak com 5 campos:

| Field   | Informação       |
| ------- | ---------------- |
| Field 1 | Temperatura      |
| Field 2 | Umidade          |
| Field 3 | Nível da água    |
| Field 4 | Score de risco   |
| Field 5 | Código do alerta |

Valores do campo de código do alerta:

| Valor | Status     |
| ----: | ---------- |
|     0 | Normal     |
|     1 | Atenção    |
|     2 | Moderado   |
|     3 | Alto       |
|     4 | Emergência |

O dashboard local mostra os dados em tempo real.

O ThingSpeak mostra a evolução histórica dos dados em gráficos.


## Como Executar

### 1. Instalar extensões no VS Code

Instale as extensões:

* PlatformIO IDE
* Wokwi Simulator

### 2. Abrir o projeto

Abra no VS Code a pasta raiz do projeto, onde está o arquivo:

```text
platformio.ini
```

### 3. Compilar

No PlatformIO, execute:

```text
Project Tasks > orbitguard-station > General > Build
```

A compilação deve finalizar com:

```text
SUCCESS
```

### 4. Rodar no Wokwi

Abra o arquivo:

```text
orbitguard-station/diagram.json
```

Clique em Play no Wokwi Simulator.

### 5. Acessar o dashboard

Com a simulação rodando, acesse:

```text
http://localhost:8181
```

### 6. Testar a API

Acesse os endpoints pelo navegador:

```text
http://localhost:8181/api
http://localhost:8181/api/leituras
http://localhost:8181/api/risco
http://localhost:8181/api/atuadores
http://localhost:8181/api/status
```

## Configuração de Wi-Fi

Para rodar no Wokwi, mantenha:

```cpp
const char* SECRET_SSID = "Wokwi-GUEST";
const char* SECRET_PW = "";
```

Para rodar em uma placa ESP32 física, troque pelo nome e senha da sua rede:

```cpp
const char* SECRET_SSID = "NOME_DA_REDE";
const char* SECRET_PW = "SENHA_DA_REDE";
```

## Como Testar

### Nível da Água

Mova o potenciômetro no Wokwi.

O valor será convertido para porcentagem, de 0% a 100%.

Com o aumento do nível da água:

* abaixo de 50%, o sistema fica normal ou em atenção;
* a partir de 50%, o LED amarelo acende;
* a partir de 75%, o LED vermelho acende e o buzzer toca;
* a partir de 88%, o sistema entra em emergência.

---
### Temperatura

Altere a temperatura do DHT22.

Se a temperatura chegar a 35°C ou mais, o sistema entra em risco moderado.

O dashboard e o display OLED são atualizados com o novo valor.

---

### Umidade

Altere a umidade do DHT22.

Se a umidade ficar abaixo de 35%, ela contribui para o aumento do score de risco.

O valor será exibido no dashboard, no display OLED e enviado ao ThingSpeak.

---
### Buzzer

Para testar o buzzer, aumente o nível da água pelo potenciômetro até passar de 75%.

Quando o sistema entrar em risco ALTO:

* o LED vermelho acende;
* o buzzer toca;
* o dashboard mostra o buzzer como ativo;
* o endpoint `/api/atuadores` retorna `"buzzerAtivo": true`.

---

### Botão

Pressione o botão no Wokwi.

O botão silencia o buzzer por 15 segundos.

Durante esse tempo:

* o buzzer fica desligado;
* o dashboard mostra o buzzer como silenciado;
* o LED vermelho continua ligado caso o risco ainda esteja alto.

## Resultados Parciais

O protótipo entrega uma simulação funcional de IoT com:

* circuito no Wokwi;
* leitura de sensores;
* cálculo de score de risco;
* classificação automática de risco;
* interface local OLED;
* dashboard HTTP local;
* API REST com endpoints JSON;
* envio para ThingSpeak;
* alerta visual com LEDs;
* alerta sonoro com buzzer;
* botão para silenciamento temporário;
* console serial organizado para demonstração.

Esses resultados demonstram a viabilidade inicial do OrbitGuard Station como uma estação IoT de monitoramento ambiental para áreas de risco.



## Integrantes do Grupo

- Enzo Monteiro Maciel - RM563734
- Gabriel Cabral Mendes - RM563230
- Matheus de Almeida Sousa - RM563557
