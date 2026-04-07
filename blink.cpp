/**
 * @file blink.cpp
 * @brief Реализация модуля управления светодиодом
 * 
 * Управляет встроенным светодиодом ESP32.
 * Поддерживает два режима: фоновое мигание и сигнальные вспышки.
 */

#include <Arduino.h>  // ОБЯЗАТЕЛЬНО! Без этого не видны pinMode, digitalWrite, millis
#include "blink.h"
#include "config.h"

// ============================================================
// СТАТИЧЕСКИЕ ПЕРЕМЕННЫЕ (видны только внутри этого файла)
// ============================================================

static unsigned long lastBlinkTime = 0;   // Время последнего переключения
static bool ledState = false;              // Текущее состояние светодиода

// ============================================================
// РЕАЛИЗАЦИЯ ФУНКЦИЙ
// ============================================================

void setupBlink() {
    // Настраиваем пин на вывод
    pinMode(ledPin, OUTPUT);
    
    // Начинаем с выключенного состояния
    digitalWrite(ledPin, LOW);
    
    // Сбрасываем таймер, чтобы мигание началось ровно через blinkInterval
    lastBlinkTime = millis();
}

void updateBlink() {
    // Получаем текущее время (количество миллисекунд с момента запуска)
    unsigned long currentMillis = millis();
    
    // Проверяем, не прошло ли нужное количество времени
    if (currentMillis - lastBlinkTime >= blinkInterval) {
        // Обновляем время последнего переключения
        lastBlinkTime = currentMillis;
        
        // Переключаем состояние
        ledState = !ledState;
        digitalWrite(ledPin, ledState);
    }
}

void blinkOnce() {
    digitalWrite(ledPin, HIGH);   // Включаем
    delay(100);                    // Ждём 100 мс
    digitalWrite(ledPin, LOW);    // Выключаем
}

void blinkTwice() {
    blinkOnce();                   // Первое мигание
    delay(100);                    // Пауза между миганиями
    blinkOnce();                   // Второе мигание
}