#ifndef MODO_AUTONOMO_H
#define MODO_AUTONOMO_H

#include <Arduino.h>

// --- Modos de operación ---
#define MODE_MANUAL 0
#define MODE_AUTO   1

// --- Variable global ---
extern bool modoAutonomoActivo;  // visible desde otros archivos

// --- Funciones principales ---
void ejecutarModoAutonomo(int modoActual);
void iniciarModoAutonomo();
void detenerModoAutonomo();
bool estaAutonomoActivo();  // ✅ faltaba esta

// --- Control de velocidad del modo autónomo ---
void setVelocidadAutonoma(int porcentaje);  // ✅ faltaba esta
int getVelocidadAutonoma();                 // ✅ faltaba esta

// --- Estado / depuración ---
String getAutonomoDebug();

#endif
