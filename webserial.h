/**
 * @file webserial.h
 * @brief Заголовочный файл модуля WebSerial
 * 
 * Обеспечивает удалённый доступ к консоли ESP32 через веб-браузер.
 * Позволяет отправлять команды и видеть вывод.
 */

#ifndef WEBSERIAL_H
#define WEBSERIAL_H

#include <stdarg.h>  // Для va_list в webSerialPrintf

/**
 * @brief Инициализация WebSerial и веб-сервера
 * 
 * Создаёт веб-сервер на порту 80 и регистрирует эндпоинт /webserial.
 * Должна вызываться после setupWiFi().
 * После вызова сервер запускается и готов принимать подключения.
 */
void setupWebSerial();

/**
 * @brief Отправка сообщения в WebSerial (с переводом строки)
 * @param msg Текст сообщения
 */
void webSerialPrintln(const char* msg);

/**
 * @brief Отправка сообщения в WebSerial (без перевода строки)
 * @param msg Текст сообщения
 */
void webSerialPrint(const char* msg);

/**
 * @brief Отправка форматированного сообщения (аналог printf)
 * @param format Строка формата
 * @param ... Аргументы для форматирования
 * @example webSerialPrintf("Температура: %d°C", 25);
 */
void webSerialPrintf(const char* format, ...);

#endif  // WEBSERIAL_H