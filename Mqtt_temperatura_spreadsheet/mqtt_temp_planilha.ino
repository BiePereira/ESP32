//biblioteca de Wifi
#include <WiFi.h>
//Cliente MQTT: conectar, assinar e receber
#include <PubSubClient.h>

WiFiClient wifi; //Objeto de conexão com rede
PubSubClient mqtt(wifi); //Cliente MQTT usa a conexão de rede

//Chama essa função quando uma mensagem é recebida
/* topico: assunto;
   dados: conteúdo;
   tamanho: número de bytes
*/
void receber(char* topico, byte* dados, unsigned int tamanho){
  String mensagem = "";
  //Converte os bytes recebidos em um texto
  for(unsigned int i = 0; i < tamanho; i++){
    mensagem += (char)dados[i];
  }

  Serial.print("Comando recebido: ");
  Serial.println(mensagem);

  if(mensagem == "LIGAR"){
    digitalWrite(23, HIGH);
  }
  else if(mensagem == "DESLIGAR"){
    digitalWrite(23, LOW);
  }
  else{
    Serial.println("Mensagem desconhecida.");
  }
}

/* ---------- Funções padrões Arduino/Esp ---------- */
void setup() {
  pinMode(23, OUTPUT);
  digitalWrite(23, LOW);
  Serial.begin(115200);

  WiFi.begin("Velxio-GUEST");
  while(WiFi.status() != WL_CONNECTED){
    delay(500);
  }

  Serial.println("Wi-Fi conectado!");

  //Define o broker e a função de que recebe mensagens
  mqtt.setServer("broker.hivemq.com", 1883);
  mqtt.setCallback(receber);
}

void loop() {
  /*Entra no bloco apenas quando não há conexão MQTT
    Conectar ou reconectar
  */
  if(!mqtt.connected()){
    if(mqtt.connect("esp32-bie-piloto-2112")){
      mqtt.subscribe("mariarocha/profbie/piloto31/led");
      Serial.println("MQTT conectado!");
    }
    else{
      delay(3000);
    }
  }

  //Processa mensagens recebidas
  mqtt.loop();
}