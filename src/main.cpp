#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>

#define SENSOR_LINHA_FRONTAL_ESQ 27 // SL1
#define SENSOR_LINHA_FRONTAL_DIR 12 // SL3
//   14    SL2
//   13    SL4

// 36 pullup SD1
// 39 pullup SD2
// 34 pullup SD3
#define SENSOR_DIST_ESQ 32         // SD5 
#define SENSOR_DIST_FRONTAL_ESQ 26 // SD8 
#define SENSOR_DIST_CENTRAL 33     // SD6 
#define SENSOR_DIST_FRONTAL_DIR 25 // SD7 
#define SENSOR_DIST_DIR 35       // SD4

#define LED 2

#define SERVICE_UUID "32ffd2cd-04bb-4547-a453-30c9182fd680"
#define CHARACTERISTIC_UUID "43363e80-f9a6-405a-baa8-0d73ac57615d"

int linha_dir = 0;
int linha_esq = 0;
int distancia_front_esq = 0;
int distancia_front_dir = 0;
int distancia_esq = 0;
int distancia_dir = 0;
int distancia_cent = 0;
int velmotor = 0;
int parametro = 0;
int timerMilis = 0;

void leituraSensoresLinha();
void leituraSensoresDistancia();

std::string comando = "p";

#define bleRobo "SKOLL"

bool deviceConnected = false;
bool oldDeviceConnected = false;
bool bleBool = false;

BLEServer *pServer = NULL;

BLECharacteristic bleComCharacteristics("9295411b-0868-4655-9b84-ec3a4c74e258", BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
BLEDescriptor bleComDescriptor(BLEUUID((uint16_t)0x2902));

BLECharacteristic bleLinhaCharacteristics("cba1d466-344c-4be3-ab3f-189f80dd7518", BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
BLEDescriptor bleLinhaDescriptor(BLEUUID((uint16_t)0x2902));

BLECharacteristic bleDistanciaCharacteristics("ca73b3ba-39f6-4ab3-91ae-186dc9577d99", BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
BLEDescriptor bleDistanciaDescriptor(BLEUUID((uint16_t)0x2902));

class MyServerCallbacks : public BLEServerCallbacks
{
  void onConnect(BLEServer *pServer)
  {
    deviceConnected = true;
    Serial.println("CONECTADO");
  };
  void onDisconnect(BLEServer *pServer)
  {
    deviceConnected = false;
    pServer->startAdvertising();
    Serial.println("DESCONECTADO");
  }
};

class MyCallbacks : public BLECharacteristicCallbacks
{
  void onWrite(BLECharacteristic *pCharacteristic)
  {
    std::string value = pCharacteristic->getValue();
    comando = value;
    Serial.println(value.c_str());

    if (value.substr(0, 3) == "vel")
    {
      velmotor = std::stoi(value.substr(3, 7));
    }

    if (value.substr(0, 3) == "par")
    {
      parametro = std::stoi(value.substr(3, 7));
    }
  }
};

void enviaDist()
{
  leituraSensoresDistancia();
  std::string sensores = "LE:";
  sensores.append(std::to_string(distancia_esq));
  sensores.append(" FE:");
  sensores.append(std::to_string(distancia_front_esq));
  sensores.append(" C:");
  sensores.append(std::to_string(distancia_cent));
  sensores.append(" FD:");
  sensores.append(std::to_string(distancia_front_dir));
  sensores.append(" LD:");
  sensores.append(std::to_string(distancia_dir));
  bleDistanciaCharacteristics.setValue(sensores);
  bleDistanciaCharacteristics.notify();
  delay(100);
}

void enviaLinha()
{
  leituraSensoresLinha();
  std::string sensores = "LINHAESQ:";
  sensores.append(std::to_string(linha_esq));
  sensores.append(" LINHADIR:");
  sensores.append(std::to_string(linha_dir));
  bleLinhaCharacteristics.setValue(sensores);
  bleLinhaCharacteristics.notify();
  delay(100);
}

void setup()
{
  pinMode(SENSOR_LINHA_FRONTAL_ESQ, INPUT);
  pinMode(SENSOR_LINHA_FRONTAL_DIR, INPUT);

  pinMode(SENSOR_DIST_FRONTAL_ESQ, INPUT_PULLDOWN);
  pinMode(SENSOR_DIST_FRONTAL_DIR, INPUT_PULLDOWN);
  pinMode(SENSOR_DIST_ESQ, INPUT_PULLUP);
  pinMode(SENSOR_DIST_DIR, INPUT_PULLUP);
  pinMode(SENSOR_DIST_CENTRAL, INPUT_PULLUP);

  pinMode(LED, OUTPUT);

  Serial.begin(9600);

  BLEDevice::init(bleRobo);
  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);

  BLECharacteristic *pCharacteristic = pService->createCharacteristic(
      CHARACTERISTIC_UUID,
      BLECharacteristic::PROPERTY_READ |
          BLECharacteristic::PROPERTY_WRITE |
          BLECharacteristic::PROPERTY_NOTIFY);

  pService->addCharacteristic(&bleDistanciaCharacteristics);
  bleDistanciaDescriptor.setValue("bleDist");
  bleDistanciaCharacteristics.addDescriptor(&bleDistanciaDescriptor);

  pService->addCharacteristic(&bleLinhaCharacteristics);
  bleLinhaDescriptor.setValue("Linha");
  bleLinhaCharacteristics.addDescriptor(&bleLinhaDescriptor);

  pCharacteristic->setCallbacks(new MyCallbacks());

  pCharacteristic->setValue("ENVIAR CMD");
  pService->start();

  BLEAdvertising *pAdvertising = pServer->getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pServer->getAdvertising()->start();
  pAdvertising->start();
}

void piscar_led()
{
  digitalWrite(LED, HIGH);
  delay(500);
  digitalWrite(LED, LOW);
  delay(500);
}

// Atualizar leitura dos sensores de linha e distancia

void leituraSensoresLinha()
{
  linha_esq = analogRead(SENSOR_LINHA_FRONTAL_ESQ);
  Serial.print(analogRead(SENSOR_LINHA_FRONTAL_ESQ));

  linha_dir = analogRead(SENSOR_LINHA_FRONTAL_DIR);
  Serial.print(analogRead(SENSOR_LINHA_FRONTAL_DIR));
}
void leituraSensoresDistancia()
{
  distancia_esq = digitalRead(SENSOR_DIST_ESQ);
  Serial.println(digitalRead(SENSOR_DIST_ESQ));

  distancia_front_esq = digitalRead(SENSOR_DIST_FRONTAL_ESQ);
  Serial.println(digitalRead(SENSOR_DIST_FRONTAL_ESQ));

  distancia_front_dir = digitalRead(SENSOR_DIST_FRONTAL_DIR);
  Serial.println(digitalRead(SENSOR_DIST_FRONTAL_DIR));

  distancia_dir = digitalRead(SENSOR_DIST_DIR);
  Serial.println(digitalRead(SENSOR_DIST_DIR));

  distancia_cent = digitalRead(SENSOR_DIST_CENTRAL);
  Serial.println(digitalRead(SENSOR_DIST_CENTRAL));
}

void loop()
{
  if (deviceConnected)
  {
    enviaDist();
    enviaLinha();
    delay(5);
  }

  if (!deviceConnected && oldDeviceConnected)
  {
    delay(500);
    pServer->startAdvertising();
    oldDeviceConnected = deviceConnected;
  }

  if (deviceConnected && !oldDeviceConnected)
  {
    oldDeviceConnected = deviceConnected;
  }

  if (comando == "led")
  {
    piscar_led();
    Serial.print("LED: ");
    Serial.println(digitalRead(LED));
    delay(1000);
  }
}