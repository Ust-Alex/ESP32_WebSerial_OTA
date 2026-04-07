/**
 * @file wifi_ota.cpp
 * @brief Реализация модуля Wi-Fi и OTA
 * 
 * Обеспечивает подключение к Wi-Fi и беспроводное обновление прошивки.
 */

#include <Arduino.h>  // ОБЯЗАТЕЛЬНО!
#include "wifi_ota.h"
#include "config.h"
#include "blink.h"

#include <WiFi.h>
#include <ESPmDNS.h>
#include <WiFiUdp.h>
#include <ArduinoOTA.h>

// ============================================================
// РЕАЛИЗАЦИЯ ФУНКЦИЙ
// ============================================================

void setupWiFi() {
  // Устанавливаем режим станции (клиента, а не точки доступа)
  WiFi.mode(WIFI_STA);

// ========== НАСТРОЙКА СТАТИЧЕСКОГО IP (если включено) ==========
#ifdef STATIC_IP_ENABLED
  if (!WiFi.config(staticIP, gateway, subnet)) {
    Serial.println("❌ Ошибка: не удалось применить статический IP!");
    Serial.println("   Проверьте настройки в config.h");
  } else {
    Serial.print("✅ Статический IP настроен: ");
    Serial.println(staticIP);
  }
#endif

  // ========== ПОДКЛЮЧЕНИЕ К Wi-Fi ==========
  Serial.print("Подключение к Wi-Fi \"");
  Serial.print(ssid);
  Serial.print("\"");

  WiFi.begin(ssid, password);

  // Ждём подключения (максимум 20 секунд)
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(500);
    Serial.print(".");
    blinkOnce();  // Моргаем при каждой попытке
    attempts++;
  }

  // Проверяем результат
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ Wi-Fi подключен!");
    Serial.print("   IP-адрес: ");
    Serial.println(WiFi.localIP());
    Serial.print("   Уровень сигнала: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
  } else {
    Serial.println("\n❌ Не удалось подключиться к Wi-Fi!");
    Serial.println("   Проверьте ssid и password в config.h");
  }
}

void setupOTA() {
  // ========== НАСТРОЙКА ОБРАБОТЧИКОВ СОБЫТИЙ ==========

  /// @brief Начало обновления
  ArduinoOTA.onStart([]() {
    String type;
    if (ArduinoOTA.getCommand() == U_FLASH) {
      type = "прошивка (sketch)";
    } else {
      type = "файловая система (spiffs)";
    }
    Serial.println("\n🔵 Начинается OTA обновление: " + type);
    blinkTwice();  // Сигнал о начале обновления
  });

  /// @brief Завершение обновления
  ArduinoOTA.onEnd([]() {
    Serial.println("\n✅ OTA обновление успешно завершено!");
    Serial.println("   ESP32 перезагрузится...");
  });

  /// @brief Прогресс обновления (выводит проценты)
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    static unsigned int lastPercent = 0;
    unsigned int percent = (progress / (total / 100));
    if (percent != lastPercent) {
      Serial.printf("Прогресс: %u%%\n", percent);  // \n вместо \r
      lastPercent = percent;
    }
  });
  
  /// @brief Обработка ошибок
  ArduinoOTA.onError([](ota_error_t error) {
    String errMsg;
    switch (error) {
      case OTA_AUTH_ERROR:
        errMsg = "Ошибка аутентификации (неверный пароль)";
        break;
      case OTA_BEGIN_ERROR:
        errMsg = "Ошибка начала обновления (недостаточно места?)";
        break;
      case OTA_CONNECT_ERROR:
        errMsg = "Ошибка подключения";
        break;
      case OTA_RECEIVE_ERROR:
        errMsg = "Ошибка приема данных";
        break;
      case OTA_END_ERROR:
        errMsg = "Ошибка завершения обновления";
        break;
      default:
        errMsg = "Неизвестная ошибка";
        break;
    }
    Serial.printf("\n❌ Ошибка OTA: %s\n", errMsg.c_str());
  });

// ========== УСТАНОВКА ПАРОЛЯ (если задан) ==========
#ifdef OTA_PASSWORD
  ArduinoOTA.setPassword(OTA_PASSWORD);
  Serial.println("🔐 OTA защищён паролем");
#endif

  // ========== ЗАПУСК OTA-СЕРВИСА ==========
  ArduinoOTA.begin();
  Serial.println("✅ OTA готов к работе!");
  Serial.println("   Для обновления: Инструменты -> Порт -> выбрать IP-адрес");
}

void handleOTA() {
  // Эта функция должна вызываться в loop() постоянно
  ArduinoOTA.handle();
}

int getWiFiRSSI() {
  return WiFi.RSSI();
}