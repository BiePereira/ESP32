#include <SPI.h> // comunicação SPI
#include <MFRC522.h> // comandos do RC522

#include <Wire.h> // comunicação I2C
#include <LiquidCrystal_I2C.h> //comandos do LCD

//WiFi
#include <WiFi.h> // conexão WiFi
#include <WiFiClientSecure.h>

//Websocket para conectar a outras WiFi
#include <WiFiManager.h>
#include <Preferences.h>

//Conexões HTTP e timestamp
#include <HTTPClient.h>
#include <time.h> // biblioteca de data e hora

#define SIMULADOR 1

#define PINO_SS 5 //SDA do leitor
#define PINO_RST 27
#define PINO_LED 2 //Led fazendo papel bobo da trava por hora
#define PINO_BUZZER 32

MFRC522 rfid(PINO_SS, PINO_RST);

//lista provisória de testes para autorizados
String listaAutorizados = "";

LiquidCrystal_I2C lcd(0x27, 16, 2);
Preferences memoria;

//login e senha da WiFi
const char* SSID = "Velxio-GUEST";
const char* SENHA = "";
const char* URL = "https://script.google.com/macros/s/AKfycbw0NckthXj2L0GAjWw4fUfywqj-qwOCLimufbTGwMQFs5kBiN3o26zfR4edRGkyLUvK/exec";
const String TOKEN = "PosUFSM";

unsigned long ultimoEnvio = 0;
unsigned long ultimaLista = 0;

/* -------------- funções automáticas da ESP32 -------------- */

void setup() {
  Serial.begin(115200);

  //tela
  Wire.begin(21, 22); // SDA e SCL (tela)
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Trava RFID");

  //pino teste da ESP32
  pinMode(PINO_LED, OUTPUT);
  pinMode(PINO_BUZZER, OUTPUT);
  
  //RFID
  SPI.begin(18, 19, 23, PINO_SS); //SCK, MISO, MOSI, SS
  rfid.PCD_Init(); //Inicializa o leitor
  delay(2000);

  //Trabalha com a memória
  carregarLista();

  //WiFi
  conectaWiFi();

  delay(3000);
  atualizarLista();
  informaStandbyLCD();

  //Data e Hora
  configTzTime("<-03>3", "a.st1.ntp.br", "pool.ntp.org"); //Fuso, Server1, ServerBackup
  
}

void loop() {
  manutencao(); //busca atualizar as pendências ou a lista de autorizações
  // sem cartão novo, ou leitura falhou: volta ao começo
  if(!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
    return;
  }
  String uid = lerUID();
  Serial.println("UID: " + uid);
  String horario = obterHorario();
  Serial.println("Horário: " + horario);
  if(estaAutorizado(uid)){
    Serial.println("Acesso liberado.");
    informaSucessoAudio();
    informaSucessoLCD();
    digitalWrite(PINO_LED, HIGH);
    delay(3000);
    digitalWrite(PINO_LED, LOW);
    enviarOuGuardar(uid, "liberado", horario);
  }
  else{
    informaFracassoAudio();
    informaFracassoLCD();
    Serial.println("Acesso negado.");
    delay(2000);
    enviarOuGuardar(uid, "negado", horario);
  }
  informaStandbyLCD();
  rfid.PICC_HaltA(); //encerra a comunicação com o cartão atual
}

/* -------------- Funções programadas -------------- */

void salvarLista(){
  memoria.begin("trava", false); //memória nomeada "trava", "false" permite escrita
  memoria.putString("lista", listaAutorizados); //etiqueta "lista" para o texto
  memoria.end();
}

void carregarLista(){
  memoria.begin("trava", false);
  listaAutorizados = memoria.getString("lista", ""); // "" é reserva (caso nada esteja gravado)
  memoria.end();
}

//Conecta a uma rede WiFi ou abre a opção de conectar
void conectaWiFi(){
  WiFiManager wm;
  WiFi.mode(WIFI_STA);

  //Não é um if dentro da lógica, é um IF que decide caminho antes de rodar
  #if SIMULADOR
    WiFi.begin("Velxio-GUEST", "");
  #else
    //wm.resetSettings(); // Para teste, remover no final
    WiFi.begin();
  #endif

  lcd.setCursor(0, 1);
  int contador = 1;
  int tentativas = 0;
  while(WiFi.status() != WL_CONNECTED && tentativas < 30){
    String texto_conexao = "Conectando";
    delay(500);
    lcd.setCursor(0, 1);
    switch(contador){
      case 3:
        texto_conexao = texto_conexao + ".";
      case 2:
        texto_conexao = texto_conexao + ".";
      case 1:
        texto_conexao = texto_conexao + ".";
    }
    Serial.print(".");
    lcd.print(texto_conexao);
    lcd.print("  "); //Apaga os pontos que sobraram, se sobraram
    contador++;
    if(contador > 3){
      contador = 1;
    }
    tentativas++;
  }

  if(WiFi.status() != WL_CONNECTED){ //se não conseguiu conectar
    wm.setAPCallback(avisaPortal);
    wm.setConfigPortalTimeout(180);
    wm.startConfigPortal("TravaRFID", "roboticaiot");
  }

  lcd.clear();
  if(WiFi.status() == WL_CONNECTED){
    lcd.print("WiFi Conectada");
    lcd.setCursor(0, 1);
    lcd.print("Sistema OK.");
  }
  else{
    lcd.print("Sem WiFi");
  }
}

//Informa na tela que o portal de conexão WiFi foi aberto
void avisaPortal(WiFiManager *wm){
  lcd.clear();
  lcd.print("Configure WiFi");
  lcd.setCursor(0, 1);
  lcd.print("Rede: TravaRFID");
}

//Busca na planilha e atualiza a lista de chaves UID autorizadas
void atualizarLista(){
  WiFiClientSecure cliente;
  cliente.setInsecure();
  HTTPClient http;
  http.begin(cliente, String(URL) + "?token=" + TOKEN);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

  int codigo = http.GET();
  if(codigo == 200){
    String resposta = http.getString();
    if(resposta != "negado" && !resposta.startsWith("<")){
      if(resposta != listaAutorizados){
        listaAutorizados = resposta;
        salvarLista();
         Serial.println("Lista de autorizações atualizada.");
      }
    }
  }
  else{
    Serial.println("Falha na lista: " + String(codigo));
  }
  http.end();
}

//Decide entre guardar na memória um acesso (sem rede) ou enviar para a planilha
void enviarOuGuardar(String uid, String resultado, String horario){
  if(registrarAcesso(uid, resultado, horario)){ // se conseguiu registrar, não precisa memorizar
    return;
  }
  memoria.begin("trava", false);
  String fila = memoria.getString("fila", "");
  fila = fila + horario + ";" + uid + ";" + resultado + "\n";
  if(fila.length() < 3500){
    memoria.putString("fila", fila);
    Serial.println("Guardado na fila:\n" + fila);
  }
  else{
    Serial.println("Fila cheia!");
  }
  memoria.end();
}

//Organiza tráfego de informações com a planilha e registra nova leitura de tag
bool registrarAcesso(String uid, String resultado, String horario){
  if(WiFi.status() != WL_CONNECTED){
    return false;
  }
  WiFiClientSecure cliente;
  cliente.setInsecure();
  HTTPClient http;
  http.begin(cliente, URL);
  http.addHeader("Content-Type", "application/json");
  String json = "{\"token\":\"" + TOKEN +
    "\",\"uid\":\"" + uid +
    "\",\"resultado\":\"" + resultado + 
    "\",\"horario\":\"" + horario + "\"}";
  int codigo = http.POST(json);
  Serial.println("Resposta: " + String(codigo));
  http.end();
  return codigo == 302; //retorna true se deu certo (código 302 do http)
}

//Pega o timestamp atual
String obterHorario(){
  struct tm t;
  if(!getLocalTime(&t)){
    return "";
  }
  char texto[20];
  strftime(texto, sizeof(texto), "%Y-%m-%d %H:%M:%S", &t);
  return String(texto);
  //TODO escrever no println também
}

void enviarPendente(){
  memoria.begin("trava", false);
  String fila = memoria.getString("fila", "");
  memoria.end();

  int fim = fila.indexOf('\n'); //fim da primeira linha
  if(fim < 0){ //fila vazia
    return;
  }
  String linha = fila.substring(0, fim);
  int p1 = linha.indexOf(';');
  int p2 = linha.indexOf(';', p1 + 1);

  String horario = linha.substring(0, p1);
  String uid = linha.substring(p1 + 1, p2);
  String resultado = linha.substring(p2 + 1);

  if(registrarAcesso(uid, resultado, horario)){
    memoria.begin("trava", false);
    memoria.putString("fila", fila.substring(fim + 1));
    memoria.end();
    Serial.println("Pendente enviado.");
  }
}

void manutencao(){
  if(millis() - ultimoEnvio >= 10000){ //10 segundos
    ultimoEnvio = millis();
    if(WiFi.status() == WL_CONNECTED){
      enviarPendente();
    }
    else{
      WiFi.reconnect();
    }
    if(millis() - ultimaLista >= 600000) //10 minutos
      ultimaLista = millis();
      if(WiFi.status() == WL_CONNECTED){
        atualizarLista();
      }
  }
}

//Faz a leitura do cartão/tag através do RFID
String lerUID(){
  String uid = "";
  for(byte i = 0; i < rfid.uid.size; i++){
    if(i > 0){
      uid = uid + " ";
    }
    if(rfid.uid.uidByte[i] < 0x10){
      uid = uid + "0";
    }
    uid = uid + String(rfid.uid.uidByte[i], HEX); 
  }
  uid.toUpperCase();
  return uid;
}

//Busca na lista e retorna (se existe) o index
bool estaAutorizado(String uid){
  String lista = "," + listaAutorizados + ",";
  return lista.indexOf("," + uid + ",") >= 0;
}

void informaSucessoLCD(){
  lcd.clear();
  lcd.print("Bem-vindo");
  lcd.setCursor(0,1);
  lcd.print("Acesso Liberado");
}

void informaFracassoLCD(){
  lcd.clear();
  lcd.print("Acesso");
  lcd.setCursor(0,1);
  lcd.print("Negado");
}

void informaStandbyLCD(){
  lcd.clear();
  lcd.print("Aproxime");
  lcd.setCursor(0,1);
  lcd.print("a tag");
}

void informaSucessoAudio(){
  tone(PINO_BUZZER, 523, 70);   // "blu" (Dó5)
  delay(80);
                      // Pequena pausa entre as notas
  tone(PINO_BUZZER, 659, 70);   // "bu" (Mi5)
  delay(80);
  
  tone(PINO_BUZZER, 1047, 180); // "up!" (Dó6 - nota final mais longa)
  delay(200);
  
  noTone(PINO_BUZZER);
}

void informaFracassoAudio(){

  tone(PINO_BUZZER, 220, 150);  // "pom" (Grave curto)
  delay(180);                  // Pequena pausa
  
  tone(PINO_BUZZER, 130, 400);  // "dóóm" (Muito grave e longo)
  delay(420);
  
  noTone(PINO_BUZZER);          // Garante que o som desligou
}
