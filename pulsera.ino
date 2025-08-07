#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "SdFat.h"

#define SPI_SPEED SD_SCK_MHZ(4)
#define CS_PIN 10  // Pin de Chip Select
#define MOSI_PIN 9 // Pin MOSI modificado
#define PLAY_PAUSE_BUTTON 2
#define NEXT_BUTTON 3
#define PREV_BUTTON 4
#define BUZZER_PIN 11

// Pantalla OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Variables de la melodía
SdFat sd;
File musicFile;
bool isPlaying = false;
unsigned long lastButtonPress = 0;
int melodyIndex = 0;
String melodyFiles[10]; // Para almacenar los nombres de archivo (max 10 melodías)
int melodyCount = 0;

void setup() {
  // Configuración de la pantalla OLED
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  
  // Configuración de la tarjeta SD
  Serial.begin(115200);
  if (!sd.begin(CS_PIN, SPI_SPEED, MOSI_PIN)) {  // Se especifica el pin MOSI modificado
    display.println(F("SD initialization failed."));
    display.display();
    while (true);
  }
  
  // Listar los archivos de melodía en la tarjeta SD
  File root = sd.open("/");
  melodyCount = 0;
  while (true) {
    File entry = root.openNextFile();
    if (!entry) break;
    if (!entry.isDirectory()) {
      melodyFiles[melodyCount++] = entry.name();
      if (melodyCount >= 10) break;  // Limitar a 10 melodías
    }
    entry.close();
  }

  // Configuración de los botones como entradas
  pinMode(PLAY_PAUSE_BUTTON, INPUT_PULLUP);
  pinMode(NEXT_BUTTON, INPUT_PULLUP);
  pinMode(PREV_BUTTON, INPUT_PULLUP);
  
  display.println(F("Listo para reproducir"));
  display.display();
  delay(2000); // Espera para que se vea el mensaje
}

void loop() {
  unsigned long currentMillis = millis();

  // Leer botones
  if (digitalRead(PLAY_PAUSE_BUTTON) == LOW && currentMillis - lastButtonPress > 200) {
    lastButtonPress = currentMillis;
    togglePlayPause();
  }

  if (digitalRead(NEXT_BUTTON) == LOW && currentMillis - lastButtonPress > 200) {
    lastButtonPress = currentMillis;
    nextTrack();
  }

  if (digitalRead(PREV_BUTTON) == LOW && currentMillis - lastButtonPress > 200) {
    lastButtonPress = currentMillis;
    prevTrack();
  }

  // Reproducir la melodía si está en reproducción
  if (isPlaying) {
    playMelody();
  }

  // Actualizar la pantalla OLED con la información actual
  display.clearDisplay();
  display.setCursor(0, 0);
  if (isPlaying) {
    display.println(F("Reproduciendo"));
  } else {
    display.println(F("Pausa"));
  }
  display.print(F("Pista: "));
  display.println(melodyIndex + 1); // Muestra la pista actual (1, 2, 3)
  display.display();
}

void togglePlayPause() {
  if (isPlaying) {
    noTone(BUZZER_PIN); // Pausar la melodía
  } else {
    playMelody();
    isPlaying = true;
  }
}

void nextTrack() {
  melodyIndex = (melodyIndex + 1) % melodyCount; // Siguiente melodía
  if (isPlaying) {
    noTone(BUZZER_PIN); // Detener la melodía antes de cambiarla
    playMelody();
  }
}

void prevTrack() {
  melodyIndex = (melodyIndex - 1 + melodyCount) % melodyCount; // Pista anterior
  if (isPlaying) {
    noTone(BUZZER_PIN); // Detener la melodía antes de cambiarla
    playMelody();
  }
}

void playMelody() {
  musicFile = sd.open(melodyFiles[melodyIndex]);
  
  if (musicFile) {
    String note;
    unsigned long duration;
    while (musicFile.available()) {
      note = musicFile.readStringUntil(',');
      duration = musicFile.parseInt();
      
      int frequency = note.toInt(); // Convertir la nota a frecuencia
      tone(BUZZER_PIN, frequency, duration); // Reproducir la nota con su duración
      delay(duration + 50); // Esperar antes de la siguiente nota
    }
    musicFile.close();
  } else {
    display.println(F("Error leyendo archivo"));
    display.display();
  }
}
