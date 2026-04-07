/**
 * @file webserial.cpp
 * @brief Реализация модуля WebSerial
 * 
 * Создаёт веб-интерфейс для удалённого управления ESP32.
 * Поддерживает систему команд и вывод отладочной информации.
 * 
 * @note Особенность WebSerialLite: очередь WebSocket ограничена (~8 сообщений).
 *       При быстрой отправке нескольких сообщений подряд последние могут обрезаться.
 *       Решение: использовать небольшие задержки (delay(5)) между сообщениями
 *       или объединять несколько строк в одно сообщение.
 */

#include <Arduino.h>  // ОБЯЗАТЕЛЬНО! Без этого не работают delay(), millis() и др.
#include "webserial.h"
#include "config.h"
#include "wifi_ota.h"

#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <WebSerialLite.h>

// ============================================================
// СТАТИЧЕСКИЕ ПЕРЕМЕННЫЕ
// ============================================================

/// @brief Веб-сервер на порту 80 (стандартный HTTP-порт)
static AsyncWebServer server(80);

// ============================================================
// ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ДЛЯ ОТПРАВКИ
// ============================================================

/**
 * @brief Отправка строки в WebSerial (без перевода строки)
 * @param msg Текст сообщения
 */
static void _webSerialPrint(const char* msg) {
    WebSerial.print(msg);
}

/**
 * @brief Отправка строки в WebSerial (с переводом строки)
 * @param msg Текст сообщения
 * 
 * @note Функция использует delay(5) после отправки, чтобы дать
 *       WebSocket-очереди время освободиться и избежать обрезания
 *       последующих сообщений. Это особенно важно при выводе
 *       больших блоков текста (например, справки help).
 */
static void _webSerialPrintln(const char* msg) {
    WebSerial.println(msg);
    delay(5);  // КРИТИЧНО! Без задержки сообщения могут обрезаться
               // WebSocket очередь имеет ограниченный размер (~8 сообщений)
}

/**
 * @brief Отправка форматированной строки в WebSerial (с переводом строки)
 * @param format Строка формата (как в printf)
 * @param ... Аргументы для форматирования
 * 
 * @note Работает как printf + автоматическая задержка
 */
static void _webSerialPrintf(const char* format, ...) {
    char buffer[256];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    WebSerial.println(buffer);
    delay(5);  // Задержка для стабильности WebSocket
}

// ============================================================
// ФУНКЦИЯ ОБРАБОТКИ ВХОДЯЩИХ КОМАНД
// ============================================================

/**
 * @brief Обработчик сообщений от веб-клиента
 * 
 * Вызывается каждый раз, когда пользователь отправляет команду
 * через веб-интерфейс WebSerial.
 * 
 * @param data Указатель на полученные данные
 * @param len Длина полученных данных в байтах
 * 
 * @note Все команды регистронезависимые (приводятся к нижнему регистру)
 */
static void handleReceivedMessage(uint8_t *data, size_t len) {
    // Преобразуем байты в строку и убираем лишние пробелы/переводы строк
    String received = String((char*)data);
    received.trim();
    
    // Дублируем команду в обычный Serial (для отладки по USB)
    Serial.print("📩 Получено от веб-клиента: ");
    Serial.println(received);
    
    // Приводим команду к нижнему регистру (регистронезависимость)
    String cmd = received;
    cmd.toLowerCase();
    
    // ============================================================
    // ОБРАБОТКА КОМАНД
    // ============================================================
    
    // ---------- КОМАНДА HELP (справка) ----------
    if (cmd == "help" || cmd == "h" || cmd == "?") {
        // ВАЖНО: при выводе больших блоков текста задержки уже встроены
        // в функцию _webSerialPrintln, поэтому дополнительные delay() не нужны
        _webSerialPrintln("\n╔═══════════════════════════════════════════════════════════════╗");
        _webSerialPrintln("║                    ДОСТУПНЫЕ КОМАНДЫ                          ║");
        _webSerialPrintln("╠═══════════════════════════════════════════════════════════════╣");
        _webSerialPrintln("║ help, h, ?          — показать эту справку                    ║");
        _webSerialPrintln("║ info, i             — информация об устройстве                ║");
        _webSerialPrintln("║ status, st          — статус системы                          ║");
        _webSerialPrintln("║ led_on              — включить встроенный светодиод           ║");
        _webSerialPrintln("║ led_off             — выключить встроенный светодиод          ║");
        _webSerialPrintln("║ led_toggle, lt      — переключить светодиод                   ║");
        _webSerialPrintln("║ restart, reboot     — перезагрузить ESP32                     ║");
        _webSerialPrintln("║ clear, cls          — очистить экран WebSerial                ║");
        _webSerialPrintln("║ echo [текст]        — повторить текст (эхо)                   ║");
        _webSerialPrintln("║ ping                — проверка связи (pong)                   ║");
        _webSerialPrintln("║ uptime, up          — время работы с последней перезагрузки   ║");
        _webSerialPrintln("╚══════════════════════════════════════════════════════════════╝");
        _webSerialPrintln("");
    }
    
    // ---------- КОМАНДА INFO (информация об устройстве) ----------
    else if (cmd == "info" || cmd == "i") {
        _webSerialPrintln("\n═══════════════════════════════════════════════");
        _webSerialPrintln("            ИНФОРМАЦИЯ ОБ УСТРОЙСТВЕ");
        _webSerialPrintln("═══════════════════════════════════════════════");
        
        // Wi-Fi информация
        _webSerialPrintf("📶 Wi-Fi сеть:       %s", ssid);
        _webSerialPrintf("🌐 IP-адрес:        %s", WiFi.localIP().toString().c_str());
        _webSerialPrintf("📊 Уровень сигнала: %d dBm", getWiFiRSSI());
        _webSerialPrintf("🖥️  MAC-адрес:       %s", WiFi.macAddress().c_str());
        
        // Системная информация
        _webSerialPrintf("💾 Свободно памяти: %u байт", ESP.getFreeHeap());
        _webSerialPrintf("📀 Размер прошивки: %u байт", ESP.getSketchSize());
        _webSerialPrintf("🔄 Версия ядра:     %s", ESP.getSdkVersion());
        _webSerialPrintf("🚀 Частота CPU:     %u MHz", ESP.getCpuFreqMHz());
        
        // Время работы (uptime)
        unsigned long uptimeSec = millis() / 1000;
        _webSerialPrintf("⏱️  Время работы:    %lu дней, %02lu:%02lu:%02lu", 
            uptimeSec / 86400,
            (uptimeSec % 86400) / 3600,
            (uptimeSec % 3600) / 60,
            uptimeSec % 60);
        
        _webSerialPrintln("═══════════════════════════════════════════════");
    }
    
    // ---------- КОМАНДА STATUS (статус системы) ----------
    else if (cmd == "status" || cmd == "st") {
        _webSerialPrintln("\n═══════════════════ СТАТУС ═══════════════════");
        
        // Статус Wi-Fi
        if (WiFi.status() == WL_CONNECTED) {
            _webSerialPrintln("✅ Wi-Fi:            ПОДКЛЮЧЁН");
        } else {
            _webSerialPrintln("❌ Wi-Fi:            НЕТ ПОДКЛЮЧЕНИЯ");
        }
        
        // Статус светодиода
        _webSerialPrintf("💡 Светодиод:       %s", digitalRead(ledPin) ? "ВКЛЮЧЁН" : "ВЫКЛЮЧЁН");
        
        // Статус OTA
        _webSerialPrintln("🔄 OTA:             ГОТОВ (обновления по Wi-Fi)");
        
        // Статус WebSerial
        _webSerialPrintf("🌐 WebSerial:       http://%s/webserial", WiFi.localIP().toString().c_str());
        
        _webSerialPrintln("════════════════════════════════════════════════════════");
    }
    
    // ---------- КОМАНДЫ УПРАВЛЕНИЯ СВЕТОДИОДОМ ----------
    else if (cmd == "led_on") {
        digitalWrite(ledPin, HIGH);
        _webSerialPrintln("✅ Светодиод ВКЛЮЧЁН");
        _webSerialPrintln("   Для выключения введите: led_off");
    }
    else if (cmd == "led_off") {
        digitalWrite(ledPin, LOW);
        _webSerialPrintln("✅ Светодиод ВЫКЛЮЧЁН");
        _webSerialPrintln("   Для включения введите: led_on");
    }
    else if (cmd == "led_toggle" || cmd == "lt") {
        bool newState = !digitalRead(ledPin);
        digitalWrite(ledPin, newState);
        _webSerialPrintln(newState ? "🔄 Светодиод ВКЛЮЧЁН" : "🔄 Светодиод ВЫКЛЮЧЁН");
    }
    
    // ---------- КОМАНДА RESTART (перезагрузка) ----------
    else if (cmd == "restart" || cmd == "reboot") {
        _webSerialPrintln("🔄 Перезагрузка ESP32 через 1 секунду...");
        _webSerialPrintln("   WebSerial отключится, обновите страницу через 5-10 секунд");
        delay(1000);
        ESP.restart();
    }
    
    // ---------- КОМАНДА CLEAR (очистка экрана) ----------
    else if (cmd == "clear" || cmd == "cls") {
        // WebSerialLite поддерживает HTML-теги для форматирования
        _webSerialPrintln("<div style='clear: both;'></div>");
        _webSerialPrintln("<hr>");
        _webSerialPrintln("🧹 Экран очищен");
        _webSerialPrintln("---");
    }
    
    // ---------- КОМАНДА ECHO (повторить текст) ----------
    else if (cmd.startsWith("echo ")) {
        String text = received.substring(5);  // Убираем "echo "
        _webSerialPrintf("🔊 Эхо: %s", text.c_str());
    }
    
    // ---------- КОМАНДА PING (проверка связи) ----------
    else if (cmd == "ping") {
        _webSerialPrintln("🏓 pong!");
        _webSerialPrintf("   ⏱️  Время с запуска: %lu мс", millis());
    }
    
    // ---------- КОМАНДА UPTIME (время работы) ----------
    else if (cmd == "uptime" || cmd == "up") {
        unsigned long uptimeSec = millis() / 1000;
        _webSerialPrintf("⏱️  Время работы: %lu дней, %02lu:%02lu:%02lu", 
            uptimeSec / 86400,
            (uptimeSec % 86400) / 3600,
            (uptimeSec % 3600) / 60,
            uptimeSec % 60);
    }
    
    // ---------- НЕИЗВЕСТНАЯ КОМАНДА ----------
    else if (received.length() > 0) {
        _webSerialPrintf("❌ Неизвестная команда: \"%s\"", received.c_str());
        _webSerialPrintln("   Введите 'help' для списка доступных команд");
    }
}

// ============================================================
// ПУБЛИЧНЫЕ ФУНКЦИИ
// ============================================================

/**
 * @brief Инициализация WebSerial и веб-сервера
 * 
 * Создаёт веб-сервер на порту 80 и регистрирует эндпоинт /webserial.
 * Должна вызываться после setupWiFi().
 * 
 * @note Для предотвращения обрезания вывода в WebSerial используется
 *       задержка delay(5) после каждого сообщения. Это связано с
 *       ограничением очереди WebSocket (~8 сообщений).
 */
void setupWebSerial() {
    // Инициализируем WebSerial с нашим сервером
    WebSerial.begin(&server);
    
    // Регистрируем обработчик входящих сообщений
    WebSerial.onMessage(handleReceivedMessage);
    
    // Запускаем веб-сервер
    server.begin();
    
    // ========== ВЫВОД ПРИВЕТСТВИЯ ==========
    // ВАЖНО: после каждого вызова _webSerialPrintln встроена задержка delay(5)
    // Это решает проблему обрезания сообщений при быстрой отправке
    _webSerialPrintln("\n╔══════════════════════════════════════════════════════════════╗");
    _webSerialPrintln("║                    ESP32 WebSerial Console                    ║");
    _webSerialPrintln("║                         ВЕРСИЯ 1.0                            ║");
    _webSerialPrintln("╠══════════════════════════════════════════════════════════════╣");
    _webSerialPrintln("║  Введите 'help' для списка всех доступных команд             ║");
    _webSerialPrintln("║  Введите 'info' для информации об устройстве                 ║");
    _webSerialPrintln("║  Введите 'status' для проверки статуса системы               ║");
    _webSerialPrintln("╚══════════════════════════════════════════════════════════════╝");
    _webSerialPrintln("");
    
    _webSerialPrintf("✅ Система инициализирована!");
    _webSerialPrintf("📡 IP-адрес: %s", WiFi.localIP().toString().c_str());
    _webSerialPrintf("📶 Сигнал Wi-Fi: %d dBm", getWiFiRSSI());
    _webSerialPrintln("────────────────────────────────────────────────────────────────");
    
    // Дублируем в Serial Monitor (без задержек, там проблем с обрезанием нет)
    Serial.print("🌐 WebSerial доступен по адресу: http://");
    Serial.print(WiFi.localIP());
    Serial.println("/webserial");
}

/**
 * @brief Отправка сообщения в WebSerial (с переводом строки)
 * @param msg Текст сообщения
 */
void webSerialPrintln(const char* msg) {
    WebSerial.println(msg);
}

/**
 * @brief Отправка сообщения в WebSerial (без перевода строки)
 * @param msg Текст сообщения
 */
void webSerialPrint(const char* msg) {
    WebSerial.print(msg);
}

/**
 * @brief Отправка форматированного сообщения (аналог printf)
 * @param format Строка формата
 * @param ... Аргументы для форматирования
 * 
 * @example webSerialPrintf("Температура: %d°C", 25);
 */
void webSerialPrintf(const char* format, ...) {
    char buffer[256];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    WebSerial.print(buffer);
}