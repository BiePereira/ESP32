#include <SPI.h> // comunicação SPI
#include <MFRC522.h> // comandos do RC522

#define PINO_SS 5 //SDA do leitor
#define PINO_RST 27

MFRC522 rfid(PINO_SS, PINO_RST);

void setup() {
  Serial.begin(115200);
  SPI.begin(18, 19, 23, PINO_SS); //SCK, MISO, MOSI, SS
  rfid.PCD_Init(); //Inicializa o leitor
  delay(100);

  byte versao = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  Serial.print("Versão do leitor: 0x");
  Serial.println(versao, HEX);
}

void loop() {
  //So far, so good...
}