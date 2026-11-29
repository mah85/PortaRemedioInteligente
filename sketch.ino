
#include <ESP32Servo.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "HX711.h"

const char* ssid = "Wokwi-GUEST";
const char* password = "";

const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;

WiFiClient espClient;
PubSubClient client(espClient);

Servo meuServo;

const int pinoServo = 18;
const int pinoPIR = 27;
const int pinoLED = 26;
const int pinoBuzzer = 25;
HX711 balanca;

const int pinoDT = 32;
const int pinoSCK = 33;

float pesoInicial = 0;
float pesoAtual = 0;
unsigned long ultimaLeitura = 0;
void conectarWiFi() {
    Serial.print("Conectando ao WiFi");

    WiFi.begin(ssid, password);

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println(WiFi.localIP());
}

void reconectarMQTT() {
  while (!client.connected()) {
    Serial.print("Conectando ao HiveMQ...");

    if (client.connect("PortaRemediosESP32")) {
      Serial.println(" conectado!");
      client.publish("portaremedios/status", "ESP32 conectado ao HiveMQ");
    } else {
      Serial.print(" Falha. Codigo: ");
      Serial.println(client.state());
      delay(3000);
    }
  }
}

void setup() {

    Serial.begin(115200);

    delay(500);

    // Inicialização da balança HX711
    Serial.println("Inicializando balanca...");

    balanca.begin(pinoDT, pinoSCK);

    balanca.set_scale(1.0);

    balanca.tare();

    Serial.println("Balanca pronta!");

    // Inicialização dos componentes
    pinMode(pinoLED, OUTPUT);
    digitalWrite(pinoLED, LOW);

    pinMode(pinoPIR, INPUT);

    pinMode(pinoBuzzer, OUTPUT);

    meuServo.attach(pinoServo);
    meuServo.write(0);

    // Conexão WiFi
    conectarWiFi();

    // Conexão MQTT
    client.setServer(mqtt_server, mqtt_port);

    reconectarMQTT();

    Serial.println("Porta-remedios iniciado!");

}

void loop() {
    if (!client.connected()) {
    reconectarMQTT();
  }
  client.loop();
  int movimento = digitalRead(pinoPIR);
  // Leitura da celula de carga
if (balanca.is_ready() && millis() - ultimaLeitura >= 1000) {

  ultimaLeitura = millis();

  pesoAtual = balanca.get_units(5);

  Serial.print("Peso detectado: ");
  Serial.println(pesoAtual);
}

  if (movimento == HIGH) {
    tone(pinoBuzzer, 1000);
    digitalWrite(pinoLED, HIGH);
    Serial.println("Acesso detectado!");

    client.publish("portaremedios/sensor", "Acesso detectado");

    meuServo.write(90);

} else {
    noTone(pinoBuzzer);
    digitalWrite(pinoLED, LOW);
    Serial.println("Nenhum acesso detectado.");

    client.publish("portaremedios/sensor", "Nenhum acesso detectado");

    meuServo.write(0);
}

  delay(500);
}
