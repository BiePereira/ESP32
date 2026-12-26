#include <SPI.h> // comunicação SPI
#include <MFRC522.h> // comandos do RC522

#include <Wire.h> // comunicação I2C
#include <LiquidCrystal_I2C.h> //comandos do LCD

#define PINO_SS 5 //SDA do leitor
#define PINO_RST 27
#define PINO_LED 2 //Led fazendo papel bobo da trava por hora
#define PINO_BUZZER 25

MFRC522 rfid(PINO_SS, PINO_RST);

//lista provisória de testes para autorizados
String autorizados[] ={"C1 92 3D 5B", "64 08 E3 7A", "D6 D2 94 04"};
const int TOTAL = sizeof(autorizados) / sizeof(autorizados[0]);

LiquidCrystal_I2C lcd(0x27, 16, 2);

/* --- funções automáticas da ESP32 --- */

void setup() {
  Serial.begin(115200);

  Wire.begin(21, 22); // SDA e SCL (tela)
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Trava RFID");
  lcd.setCursor(0, 1);
  lcd.print("Aproxime a tag");

  pinMode(PINO_LED, OUTPUT);
  pinMode(PINO_BUZZER, OUTPUT);
  
  SPI.begin(18, 19, 23, PINO_SS); //SCK, MISO, MOSI, SS
  rfid.PCD_Init(); //Inicializa o leitor
  delay(2000);

  Serial.println("Aproxime o cartao...");
}

void loop() {
  // sem cartão novo, ou leitura falhou: volta ao começo
  if(!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;

  String uid = lerUID();
  Serial.println("UID: " + uid);
  if(estaAutorizado(uid)){
    Serial.println("Acesso liberado.");
    informaSucessoAudio();
    informaSucessoLCD();
    digitalWrite(PINO_LED, HIGH);
    delay(3000);
    digitalWrite(PINO_LED, LOW);
  }
  else{
    informaFracassoAudio();
    informaFracassoLCD();
    Serial.println("Acesso negado.");
    delay(2000);

  }
  informaStandbyLCD();
  rfid.PICC_HaltA(); //encerra a comunicação com o cartão atual
}

/* --- Funções programadas --- */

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

bool estaAutorizado(String uid){
  for(int i = 0; i < TOTAL; i++){
    if(uid == autorizados[i]){
      return true;
    }
  }
  return false;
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
