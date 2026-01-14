#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include <DHT.h>
#include <Stepper.h>


#include <WiFi.h>
#include <PubSubClient.h>

// Cấu hình Step motor
#define STEPS_PER_REV 2048  // Cho 28BYJ-48
Stepper myStepper(STEPS_PER_REV, 14, 12, 13, 27);

// Cấu hình WiFi + MQTT
const char* ssid = "nubia Neo 2";                 // Thay bằng WiFi của bạn
const char* password = "123123123";               // Thay bằng mật khẩu WiFi
const char* mqtt_server = "demo.thingsboard.io";  // Hoặc IP nếu bạn dùng bản cài đặt cục bộ
const char* TOKEN = "hUTidkpDqzDu6Cu4kdwv";       // Token từ thiết bị trên ThingsBoard

WiFiClient espClient;
PubSubClient client(espClient);


// ---------------------- Định nghĩa chân ----------------------
#define SERVO_PIN 26         // Servo motor
#define WATER_SENSOR_PIN 18  // Cảm biến nước (digital)
#define DHT_PIN 4            // DHT11
#define DHT_TYPE DHT11

// ---------------------- Khởi tạo đối tượng ----------------------
Servo myServo;
DHT dht(DHT_PIN, DHT_TYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);  // Địa chỉ I2C phổ biến là 0x27

void setup_wifi() {
  Serial.print("Dang ket noi WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("OK");
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Dang ket noi ThingsBoard MQTT...");
    if (client.connect("ESP32Client", TOKEN, NULL)) {
      Serial.println("Da ket noi!");
    } else {
      Serial.print("That bai, thu lai sau 5s. Code: ");
      Serial.println(client.state());
      delay(5000);
    }
  }
}


void setup() {
  Serial.begin(115200);

  setup_wifi();
  client.setServer(mqtt_server, 1883);

  // Khởi tạo cảm biến và thiết bị
  pinMode(WATER_SENSOR_PIN, INPUT);
  myServo.attach(SERVO_PIN);
  dht.begin();
  lcd.init();
  lcd.backlight();  // Bật đèn nền LCD

  myServo.write(0);

  lcd.setCursor(0, 0);
  lcd.print("Khoi dong...");
  delay(2000);
  lcd.clear();

  myStepper.setSpeed(10);

  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // Mặc định relay tắt

  Serial.println("Khoi dong hoan tat!");
}
}


void loop() {
  int lightValue = analogRead(LIGHT_SENSOR_PIN);

  if (!client.connected()) reconnect();
  client.loop();

  int waterState = digitalRead(WATER_SENSOR_PIN);
  float temp = dht.readTemperature();
  float humi = dht.readHumidity();

  // Serial Monitor
  Serial.print("Nhiet do: ");
  Serial.print(temp);
  Serial.print(" *C, Do am: ");
  Serial.print(humi);
  Serial.println(" %");

  if (waterState == HIGH) {
    Serial.println("Co nuoc! Mo servo");
    myServo.write(90);
    delay(1000);
  } else {
    Serial.println("Khong co nuoc! Dong servo");
    myServo.write(0);
    delay(1000);
  }

  // LCD
  lcd.setCursor(0, 0);
  lcd.print("T:");
  lcd.print(temp, 1);
  lcd.print((char)223);
  lcd.print("C H:");
  lcd.print(humi, 0);
  lcd.print("%");

  lcd.setCursor(0, 1);
  if (waterState == HIGH) {
    lcd.print("Trang thai: Co nuoc ");
  } else {
    lcd.print("Trang thai: Ko nuoc ");
  }

  Serial.print("Gia tri anh sang: ");
  Serial.println(lightValue);

  if (lightValue < LIGHT_THRESHOLD) {
    Serial.println("Toi! Bat relay.");
    digitalWrite(RELAY_PIN, HIGH);  // Bật relay
  } else {
    Serial.println("Sang! Tat relay.");
    digitalWrite(RELAY_PIN, LOW);   // Tắt relay
  }

  delay(1000); // Đọc mỗi giây
}

}


  // Xác định trạng thái cửa
  String doorState = (waterState == HIGH) ? "open" : "closed";

  // Gửi dữ liệu lên ThingsBoard
  String payload = "{";
  payload += "\"temperature\":" + String(temp, 1) + ",";
  payload += "\"humidity\":" + String(humi, 1) + ",";
  payload += "\"rainDetected\":" + String(waterState == HIGH ? "true" : "false") + ",";
  payload += "\"doorState\":\"" + doorState + "\"";
  payload += "}";

  Serial.println("Dang gui: " + payload);
  client.publish("v1/devices/me/telemetry", (char*)payload.c_str());


  Serial.println("Dang gui: " + payload);
  client.publish("v1/devices/me /telemetry", (char*)payload.c_str());

  delay(2000);
}