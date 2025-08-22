//https://simplecircuitslol.blogspot.com/2025/03/rfid-based-car-parking-system-using.html link do projecto original

#include <Wire.h>                // Bibliotecă pentru comunicația I2C
#include <LiquidCrystal_I2C.h>   // Bibliotecă pentru afișajul LCD I2C
#include <Servo.h>               // Bibliotecă pentru controlul servomotorului
#include <SPI.h>                 // Bibliotecă pentru comunicația SPI
#include <MFRC522.h>             // Bibliotecă pentru modulul cititor RFID MFRC522

#define SS_PIN 10                // Pin de selecție pentru MFRC522
#define RST_PIN 9                // Pin de resetare pentru MFRC522
#define servoPin 5               // Pin de control pentru servomotor

String UID = "EF 67 BF DE";      // UID-ul cardului RFID autorizat

MFRC522 rfid(SS_PIN, RST_PIN);   // Inițializare modul RFID
Servo myservo;                   // Crearea obiectului pentru servomotor
LiquidCrystal_I2C lcd(0x27, 16, 2); // Inițializarea afișajului LCD cu adresa I2C 0x27 și dimensiunea 16x2

int IR1 = 4; // Senzor infraroșu pentru intrare
int IR2 = 3; // Senzor infraroșu pentru ieșire

int Slot = 4; // Numărul curent de locuri disponibile (Slot = număr de locuri)
const int MaxSlots = 4; // Numărul maxim de locuri disponibile

bool carEntering = false; // Variabilă care urmărește dacă o mașină intră
bool carExiting = false;  // Variabilă care urmărește dacă o mașină iese

void setup() {
  Serial.begin(9600);       // Inițializarea comunicației seriale
  lcd.init();               // Inițializarea afișajului LCD
  lcd.backlight();          // Activarea iluminării de fundal a LCD-ului
  pinMode(IR1, INPUT);      // Setarea pinului IR1 ca intrare
  pinMode(IR2, INPUT);      // Setarea pinului IR2 ca intrare
  myservo.attach(servoPin); // Atașarea servomotorului la pinul specificat
  myservo.write(100);       // Poziționare inițială a porții la 100° (închisă)
  lcd.setCursor(0, 0);
  lcd.print("    ARDUINO    ");
  lcd.setCursor(0, 1);
  lcd.print("SISTEM DE PARCARE");
  delay(3000);
  lcd.clear();

  SPI.begin();              // Inițializarea comunicației SPI
  rfid.PCD_Init();          // Inițializarea modulului RFID
}

void loop() {
  // Verifică dacă o mașină intră (IR1 detectează înaintea IR2)
  if (digitalRead(IR1) == LOW && !carEntering && !carExiting) {
    carEntering = true;
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Masina detectata!");
    delay(1000);

    if (Slot > 0) {
      int pass = rfunc(); // Scanare card RFID
      if (pass == 1) {
        smoothOpenGate(); // Deschidere lină a porții
        Slot--; // Decrementarea numărului de locuri disponibile
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Poarta deschisa!");
        delay(2000);

        // Așteaptă ca mașina să treacă de senzorul IR2
        while (digitalRead(IR2) == HIGH) {
          delay(100);
        }

        // Așteaptă ca mașina să părăsească complet senzorul IR2
        while (digitalRead(IR2) == LOW) {
          delay(100);
        }

        delay(2000); // Pauză de 2 secunde înainte de închiderea porții
        smoothCloseGate(); // Închidere lină a porții
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Poarta Inchisa!");
        delay(2000);
      }
    } else {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("NE PARE RAU :(    ");
      lcd.setCursor(0, 1);
      lcd.print("Parcarea e plina");
      delay(3000);
      lcd.clear();
    }
    carEntering = false;
  }

  // Verifică dacă o mașină iese (IR2 detectează înaintea IR1)
  if (digitalRead(IR2) == LOW && !carExiting && !carEntering) {
    if (Slot == MaxSlots) {
      // Dacă toate locurile sunt disponibile, afișează mesajul "Nicio mașină!"
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Nicio masina!");
      delay(3000);
      lcd.clear();
    } else {
      carExiting = true;
      smoothOpenGate(); // Deschide poarta lin
      if (Slot < MaxSlots) {
        Slot++; // Incrementează numărul de locuri disponibile
      }
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Masina iese...");
      delay(2000);

      // Așteaptă ca mașina să treacă de senzorul IR1
      while (digitalRead(IR1) == HIGH) {
        delay(100);
      }

      // Așteaptă ca mașina să părăsească complet senzorul IR1
      while (digitalRead(IR1) == LOW) {
        delay(100);
      }

      delay(2000); // Așteaptă 2 secunde înainte de închiderea porții
      smoothCloseGate(); // Închide poarta lin
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Poarta Inchisa!");
      delay(2000);
      carExiting = false;
    }
  }

  // Afișează numărul de locuri disponibile
  lcd.setCursor(0, 0);
  lcd.print("    BUN VENIT!    ");
  lcd.setCursor(0, 1);
  lcd.print("Locuri libere: ");
  lcd.print(Slot);
}

// Funcție pentru deschiderea lină a porții
void smoothOpenGate() {
  for (int pos = 100; pos >= 0; pos -= 1) { // De la 100° la 0°
    myservo.write(pos);
    delay(10); // Întârziere pentru mișcare lină
  }
}

// Funcție pentru închiderea lină a porții
void smoothCloseGate() {
  for (int pos = 0; pos <= 100; pos += 1) { // De la 0° la 100°
    myservo.write(pos);
    delay(10); // Întârziere pentru mișcare lină
  }
}

// Funcție pentru scanarea și verificarea cardului RFID
int rfunc() {
  lcd.clear();
  lcd.setCursor(4, 0);
  lcd.print("Bun venit!");
  lcd.setCursor(1, 1);
  lcd.print("Apropie cardul");
  delay(100);

  while (true) {
    if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
      break;
    }
    delay(300);
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Scanare");

  String ID = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    lcd.print(".");
    ID.concat(String(rfid.uid.uidByte[i] < 0x10 ? " 0" : " "));
    ID.concat(String(rfid.uid.uidByte[i], HEX));
    delay(300);
  }

  ID.toUpperCase();

  if (ID.substring(1) == UID) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Card acceptat.");
    delay(1500);
    lcd.clear();
    return 1;
  } else {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Card respins!");
    delay(1500);
    lcd.clear();
    return 0;
  }
}
