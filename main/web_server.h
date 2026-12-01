#pragma once

/* Startet HTTP-Server (Port 80) mit Oberfläche, /api/state und WebSocket /ws */
void web_server_start(void);
/* Text an alle verbundenen WebSocket-Clients senden (Thread-sicher) */
void web_broadcast(const char *msg);
