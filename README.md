# IoT Mesh Resiliente

Sistema IoT baseado em ESP32, Wi-Fi, MQTT, LoRa e Meshtastic.

## 1. OBJETIVO

O projeto tem como objetivo criar uma infraestrutura IoT resiliente para coleta, transmissão e armazenamento de dados.

A comunicação principal utiliza Wi-Fi e MQTT.

Quando a conexão com a Internet estiver indisponível, o sistema deverá utilizar LoRa/Meshtastic como mecanismo de comunicação de contingência.

Arquitetura:

    SENSOR
       |
       v
    ESP32
       |
       +------ Wi-Fi ------> MQTT ------> CLOUD
       |
       +------ LoRa -------> MESH ------> GATEWAY
                                             |
                                             v
                                           MQTT
                                             |
                                             v
                                           CLOUD

## 2. FUNCIONAMENTO

### Modo ONLINE

Quando existe conexão com a Internet:

    Sensor
       |
       v
    ESP32
       |
       v
    Wi-Fi
       |
       v
    MQTT Broker
       |
       v
    Aplicação / Cloud

O ESP32 coleta os dados dos sensores, cria uma mensagem JSON e publica a telemetria no broker MQTT.

### Modo DEGRADADO

Se o Wi-Fi estiver disponível, mas o broker MQTT estiver indisponível:

    ESP32
       |
       v
    Wi-Fi
       |
       X
    MQTT indisponível
       |
       v
    Estado DEGRADED

Nesta situação, o firmware mantém o monitoramento da conexão e prepara o sistema para utilização do canal de contingência.

### Modo MESH

Quando a conexão convencional estiver indisponível:

    NODE
      |
      v
    LoRa
      |
      v
    NODE VIZINHO
      |
      v
    NODE VIZINHO
      |
      v
    GATEWAY
      |
      v
    MQTT
      |
      v
    CLOUD

O objetivo é permitir que os dados alcancem um gateway através da rede LoRa.

### Recuperação

Quando a Internet voltar:

    MESH
      |
      v
    GATEWAY
      |
      v
    Wi-Fi
      |
      v
    MQTT
      |
      v
    CLOUD

O sistema deverá posteriormente sincronizar mensagens que ficaram armazenadas durante a interrupção.

## 3. MÁQUINA DE ESTADOS

    STARTUP
       |
       v
    WIFI_CONNECTING
       |
       v
    ONLINE
       |
       | falha
       v
    DEGRADED
       |
       | perda de conectividade
       v
    MESH_ONLY
       |
       | gateway disponível
       v
    RECOVERY
       |
       v
    ONLINE

## 4. ARQUITETURA DE HARDWARE

Plataforma planejada:

    +---------------------------+
    |        ESP32              |
    |                           |
    | Wi-Fi                     |
    | LoRa                      |
    | GPS/GNSS                  |
    | GPIO                      |
    +-------------+-------------+
                  |
          +-------+-------+
          |               |
        Sensor          SX1262
          |               |
        BME280          LoRa
                          |
                         Mesh

Hardware planejado:

- ESP32
- LILYGO T-Beam ou variante compatível
- SX1262
- GPS/GNSS
- BME280
- bateria 18650
- controlador de carga
- painel solar
- sensores adicionais

A variante exata da placa deverá ser confirmada antes da definição definitiva da pinagem.

## 5. ALIMENTAÇÃO

Arquitetura energética planejada:

    PAINEL SOLAR
          |
          v
    CONTROLADOR SOLAR
          |
          v
      BATERIA
          |
          v
    GERENCIAMENTO
          |
          v
        ESP32

O painel solar não deve ser conectado diretamente à célula Li-ion.

O projeto deverá possuir posteriormente:

- monitoramento de tensão;
- monitoramento de corrente;
- estimativa de carga;
- proteção contra descarga excessiva;
- gerenciamento de consumo;
- Light Sleep;
- Deep Sleep;
- operação solar.

## 6. TELEMETRIA

O ESP32 deverá produzir mensagens JSON.

Exemplo:

{
  "node_id": "NODE-001",
  "sequence": 1,
  "uptime_ms": 30000,
  "network": {
    "wifi": true,
    "mqtt": true,
    "rssi": -60
  },
  "mesh": {
    "enabled": false
  }
}

## 7. MQTT

Estrutura planejada:

    iot/
      nodes/
        NODE-001/
          telemetry
          status
          command

        NODE-002/
          telemetry
          status
          command

## 8. IDENTIDADE DOS NÓS

Cada dispositivo terá um identificador único.

Exemplo:

    NODE-001
    NODE-002
    NODE-003

As mensagens utilizarão:

- node_id
- sequence
- timestamp
- estado da rede
- dados dos sensores

## 9. PERSISTÊNCIA

Uma etapa futura adicionará armazenamento local.

Objetivo:

    SENSOR
       |
       v
    ESP32
       |
       v
    DADO
       |
       +---- Internet disponível ---> MQTT
       |
       +---- Internet indisponível --> FILA LOCAL
                                          |
                                          v
                                        LoRa
                                          |
                                          v
                                       GATEWAY
                                          |
                                          v
                                        MQTT

Isso evita perda de dados durante interrupções.

## 10. DETECÇÃO DE DUPLICIDADE

Cada mensagem terá um sequence number.

Exemplo:

    NODE-001 / 000001
    NODE-001 / 000002
    NODE-001 / 000003

O gateway poderá identificar mensagens repetidas.

## 11. LOOPS DE COMUNICAÇÃO

O firmware possui três responsabilidades principais:

1. manter a conectividade;
2. processar MQTT;
3. produzir telemetria.

Fluxo:

    LOOP
      |
      +--> verificar Wi-Fi
      |
      +--> verificar MQTT
      |
      +--> processar MQTT
      |
      +--> produzir telemetria
      |
      +--> verificar estado
      |
      +--> repetir

## 12. SEGURANÇA

A versão de produção deverá utilizar:

- MQTT sobre TLS;
- autenticação;
- identificação individual dos dispositivos;
- controle de acesso;
- validação das mensagens;
- proteção de credenciais;
- armazenamento seguro de chaves.

Senhas reais não deverão ser armazenadas no GitHub.

## 13. OBSERVABILIDADE

O sistema deverá monitorar:

- uptime;
- memória disponível;
- estado Wi-Fi;
- RSSI;
- estado MQTT;
- estado LoRa;
- SNR;
- bateria;
- temperatura;
- número de mensagens;
- mensagens perdidas;
- mensagens retransmitidas;
- reinicializações.

## 14. ROADMAP

### V1.0

- Estrutura PlatformIO
- ESP32
- Wi-Fi
- MQTT
- JSON
- identificação do nó
- sequence number
- máquina de estados
- telemetria básica

### V1.1

- BME280
- temperatura
- umidade
- pressão
- monitoramento da bateria
- GPS

### V1.2

- fila local
- armazenamento persistente
- recuperação após reboot
- detecção de duplicidade
- sincronização

### V1.3

- SX1262
- LoRa
- Meshtastic
- nós vizinhos
- RSSI
- SNR
- Hop Limit

### V1.4

- failover automático
- Wi-Fi para LoRa
- LoRa para Wi-Fi
- gateway
- ACK
- sincronização

### V1.5

- bateria
- economia de energia
- Light Sleep
- Deep Sleep
- painel solar
- controlador solar

### V1.6

- MQTT TLS
- autenticação
- gerenciamento de identidade
- atualização OTA

### V2.0

- Backend
- API
- banco de dados
- dashboard
- monitoramento remoto
- gerenciamento dos nós
- testes 24/7

## 15. ESTRUTURA DO PROJETO

    iot-mesh/
    |
    +-- README.md
    |
    +-- platformio.ini
    |
    +-- include/
    |   |
    |   +-- config.h
    |
    +-- src/
    |   |
    |   +-- main.cpp
    |
    +-- .gitignore

## 16. TECNOLOGIAS

- ESP32
- Arduino Framework
- PlatformIO
- Wi-Fi
- MQTT
- JSON
- LoRa
- Meshtastic
- SX1262
- GPS/GNSS
- BME280

## 17. APLICAÇÕES

A arquitetura poderá ser utilizada em:

- monitoramento ambiental;
- agricultura;
- logística;
- telemetria;
- veículos;
- sensores distribuídos;
- infraestrutura;
- áreas com baixa conectividade;
- sistemas IoT resilientes.

## 18. STATUS

PROJETO EM DESENVOLVIMENTO

Versão atual:

V1.0 - Base Wi-Fi/MQTT.

## 19. AUTOR

José Henrique Jardim

Projeto experimental de engenharia de software, sistemas embarcados, IoT, LoRa e arquitetura de sistemas resilientes.
