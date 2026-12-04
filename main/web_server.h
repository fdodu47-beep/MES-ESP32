#pragma once
#include <stdbool.h>

/* Startet HTTP-Server (Port 80) mit Oberfläche, /api/state und WebSocket /ws */
void web_server_start(void);
/* Text an alle verbundenen WebSocket-Clients senden (Thread-sicher) */
void web_broadcast(const char *msg);

/* true, sobald der Webserver läuft (für die Bestätigung einer neuen Firmware) */
bool web_server_running(void);
