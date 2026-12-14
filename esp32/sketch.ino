// Poliklinika elektron navbati. 1 soniya = 1 daqiqa.
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <queue>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// Tugmalar: oddiy talon, shoshilinch talon, 1-shifokor, 2-shifokor
const int TUGMA[4] = {13, 14, 27, 26};
const int BUZZER = 25;

struct Bemor { char tur; int raqam; unsigned long keldi; };

std::queue<Bemor> oddiy, shoshilinch;   // FIFO navbatlar
char xona[2][5] = {"---", "---"};       // shifokorlardagi talonlar
int oddiyRaqam = 0, shRaqam = 0;
long jamiKutish = 0;
int qabulQilingan = 0;

int holat[4] = {HIGH, HIGH, HIGH, HIGH};
unsigned long ozgardi[4];
unsigned long xabarVaqti = 0;
bool xabarBor = false;

void yoz(const char* a, const char* b) {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print(a);
  lcd.setCursor(0, 1); lcd.print(b);
}

void xabar(const char* a, const char* b) {   // 2.5 soniya turadi
  yoz(a, b);
  xabarBor = true;
  xabarVaqti = millis();
}

void asosiyEkran() {
  char a[17], b[17];
  snprintf(a, sizeof(a), "1:%s  2:%s", xona[0], xona[1]);
  snprintf(b, sizeof(b), "Navbatda: %d", (int)(oddiy.size() + shoshilinch.size()));
  yoz(a, b);
  xabarBor = false;
}

void talonBer(bool tez) {
  if (oddiy.size() + shoshilinch.size() >= 50) { xabar("Navbat to'la", "Biroz kuting"); return; }
  Bemor bemor = { tez ? 'S' : 'A', tez ? ++shRaqam : ++oddiyRaqam, millis() };
  int oldinda = tez ? shoshilinch.size() : shoshilinch.size() + oddiy.size();
  (tez ? shoshilinch : oddiy).push(bemor);

  char a[17], b[17];
  snprintf(a, sizeof(a), "Talon: %c%03d", bemor.tur, bemor.raqam);
  snprintf(b, sizeof(b), "Oldinda: %d kishi", oldinda);
  xabar(a, b);
  tone(BUZZER, 1500, 100);
  Serial.printf("Keldi: %c%03d, oldinda %d kishi, taxminan %d daq\n",
                bemor.tur, bemor.raqam, oldinda, (oldinda * 3 + 1) / 2);
}

void chaqir(int d) {
  std::queue<Bemor>& q = !shoshilinch.empty() ? shoshilinch : oddiy;
  if (q.empty()) {
    strcpy(xona[d], "---");
    xabar("Navbat bo'sh", "");
    return;
  }
  Bemor bemor = q.front();
  q.pop();
  int kutdi = (millis() - bemor.keldi) / 1000;
  jamiKutish += kutdi;
  qabulQilingan++;
  snprintf(xona[d], sizeof(xona[d]), "%c%03d", bemor.tur, bemor.raqam);

  char a[17], b[17];
  snprintf(a, sizeof(a), "Talon %s", xona[d]);
  snprintf(b, sizeof(b), "%d-xonaga kiring", d + 1);
  xabar(a, b);
  tone(BUZZER, 1000, 200); delay(250); tone(BUZZER, 1300, 300);
  Serial.printf("%d-xona: %s, kutdi: %d daq, o'rtacha: %.1f daq\n",
                d + 1, xona[d], kutdi, (float)jamiKutish / qabulQilingan);
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 4; i++) pinMode(TUGMA[i], INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);
  lcd.init();
  lcd.backlight();
  xabar("Poliklinika", "Xush kelibsiz!");
}

void loop() {
  for (int i = 0; i < 4; i++) {
    int hozir = digitalRead(TUGMA[i]);
    if (hozir != holat[i] && millis() - ozgardi[i] > 50) {
      holat[i] = hozir;
      ozgardi[i] = millis();
      if (hozir == LOW) {
        if (i < 2) talonBer(i == 1);
        else chaqir(i - 2);
      }
    }
  }
  if (xabarBor && millis() - xabarVaqti > 2500) asosiyEkran();
  delay(5);
}
