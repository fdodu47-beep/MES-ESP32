#pragma once
#include <stdbool.h>

/* Startet HTTP-Server (Port 80) mit Oberfläche, /api/state und WebSocket /ws */
void web_server_start(void);
/* Text an alle verbundenen WebSocket-Clients senden (Thread-sicher) */
void web_broadcast(const char *msg);

/* Binäre bzw. Text-Nachricht an einen WebSocket-Client (fd). web_send_binary übernimmt buf (wird nach dem
 * Senden freigegeben, auch bei false) und ruft danach done() auf (darf NULL sein). false = nicht in der Warteschlange. */
#include <stddef.h>
bool web_send_binary(int fd, void *buf, size_t len, void (*done)(void));
void web_send_text(int fd, const char *msg);

/* true, sobald der Webserver läuft (für die Bestätigung einer neuen Firmware) */
bool web_server_running(void);
