#include "modo_autonomo.h"
#include "motores.h"
#include "sensores.h"
#include "webserver_setup.h"
#include "servo_rele.h"
#include <Arduino.h>

bool modoAutonomoActivo = false;

// --- Parámetros ajustables ---
const int DISTANCIA_OBSTACULO = 20;   // cm
const int RETARDO_GIRO = 400;         // ms (duración de giro)
const int RETARDO_DETECCION = 150;    // ms (intervalo entre bucles)
const int BACKUP_TIME = 600;          // ms cuando retrocede para escapar
const int ESCANEO_DELAY = 140;        // ms espera tras mover servo antes de medir

// --- Nueva variable de velocidad dinámica (0–100 %) ---
int velocidadAutonomaPorcentaje = 50;

// --- Estado de la máquina ---
enum AutonoState { AS_FORWARD=0, AS_SCANNING, AS_TURNING, AS_BACKING, AS_IDLE };
static AutonoState autEstado = AS_IDLE;
static unsigned long estadoMillis = 0;
static unsigned long accionMillis = 0;

// Telemetría simple
static long lastFront = 999;
static long lastLeft = 999;
static long lastRight = 999;
static String lastAction = "idle";
// Escaneo no bloqueante
enum ScanPhase { SP_INIT = 0, SP_MOVE_LEFT, SP_WAIT_LEFT, SP_MOVE_RIGHT, SP_WAIT_RIGHT, SP_DONE };
static ScanPhase scanPhase = SP_INIT;
static unsigned long scanMillis = 0;
static long scanLeftVal = 999;
static long scanRightVal = 999;

// --- Ajuste de velocidad ---
void setVelocidadAutonoma(int porcentaje) {
  velocidadAutonomaPorcentaje = constrain(porcentaje, 0, 100);
  Serial.print("⚙️ Velocidad autónoma ajustada a: ");
  Serial.print(velocidadAutonomaPorcentaje);
  Serial.println("%");
}

int getVelocidadAutonoma() {
  return velocidadAutonomaPorcentaje;
}

String getAutonomoDebug() {
  String json = "{";
  json += "\"activo\":" + String(modoAutonomoActivo ? "1" : "0") + ",";
  json += "\"estado\":\"" + String((int)autEstado) + "\",";
  json += "\"front\":" + String(lastFront) + ",";
  json += "\"left\":" + String(lastLeft) + ",";
  json += "\"right\":" + String(lastRight) + ",";
  json += "\"accion\":\"" + lastAction + "\"";
  json += "}";
  return json;
}

// --- Lógica del modo autónomo (máquina de estados, no bloqueante) ---
void ejecutarModoAutonomo(int modoActual) {
  if (modoActual != MODE_AUTO || !modoAutonomoActivo) return;

  // usar porcentajes para las funciones de movimiento (0-100)
  int velocidadPct = velocidadAutonomaPorcentaje;

  long distFront = medirDistanciaFront();
  lastFront = distFront;

  unsigned long now = millis();

  switch (autEstado) {
    case AS_IDLE:
      // empezar a avanzar
      moverServoCentro();
      moverAdelante(velocidadPct);
      lastAction = "start_forward";
      autEstado = AS_FORWARD;
      estadoMillis = now;
      break;

    case AS_FORWARD:
      // si detecta obstáculo, pasar a escaneo
      if (distFront < DISTANCIA_OBSTACULO) {
        // seguridad: detener inmediatamente antes de escanear
        detenerMotores();
        lastAction = "obstacle_detected";
        autEstado = AS_SCANNING;
        estadoMillis = now;
      } else {
        // seguir avanzando con la velocidad autónoma configurada
        moverAdelante(velocidadPct);
        // pequeña espera implícita, la función se llama frecuentemente desde loop
      }
      break;

    case AS_SCANNING: {
      // Máquina de subestados para escaneo no bloqueante
      switch (scanPhase) {
        case SP_INIT:
          // asegurarse de haber detenido motores antes de mover servo
          detenerMotores();
          moverServoIzquierda();
          scanMillis = now;
          scanPhase = SP_WAIT_LEFT;
          lastAction = "scan_move_left";
          break;

        case SP_WAIT_LEFT:
          if (now - scanMillis >= ESCANEO_DELAY) {
            scanLeftVal = medirDistanciaFront();
            lastLeft = scanLeftVal;
            moverServoDerecha();
            scanMillis = now;
            scanPhase = SP_WAIT_RIGHT;
            lastAction = "scan_move_right";
          }
          break;

        case SP_WAIT_RIGHT:
          if (now - scanMillis >= ESCANEO_DELAY) {
            scanRightVal = medirDistanciaFront();
            lastRight = scanRightVal;
            moverServoCentro();
            // decidir acción basada en mediciones
            Serial.printf("Escaneo no bloqueante: L=%ld cm R=%ld cm\n", scanLeftVal, scanRightVal);

            if (scanLeftVal < DISTANCIA_OBSTACULO && scanRightVal < DISTANCIA_OBSTACULO) {
              lastAction = "both_blocked_backing";
              moverAtras(50); // porcentaje
              autEstado = AS_BACKING;
              accionMillis = now;
            } else {
              int turnPct = max(30, velocidadPct);
              if (scanLeftVal > scanRightVal) {
                lastAction = "turn_left";
                girarIzquierda(turnPct);
              } else {
                lastAction = "turn_right";
                girarDerecha(turnPct);
              }
              autEstado = AS_TURNING;
              accionMillis = now;
            }

            // resetear fase para el próximo escaneo
            scanPhase = SP_INIT;
          }
          break;

        default:
          // caída segura: resetear
          scanPhase = SP_INIT;
          break;
      }
    }
    break;

    case AS_BACKING:
      // retrocede un tiempo fijo, luego gira
      if (now - accionMillis >= BACKUP_TIME) {
        detenerMotores();
        // después de retroceder girar hacia el lado que tenga más espacio
        int turnPct = max(30, velocidadPct);
        if (lastLeft > lastRight) {
          lastAction = "postback_turn_left";
          girarIzquierda(turnPct);
        } else {
          lastAction = "postback_turn_right";
          girarDerecha(turnPct);
        }
        accionMillis = now;
        autEstado = AS_TURNING;
      }
      break;

    case AS_TURNING:
      // esperar un tiempo de giro y luego avanzar
      if (now - accionMillis >= RETARDO_GIRO) {
        detenerMotores();
        moverAdelante(velocidadPct);
        lastAction = "forward_after_turn";
        autEstado = AS_FORWARD;
        estadoMillis = now;
      }
      break;
  }
}

// --- Activar / detener ---
void iniciarModoAutonomo() {
  detenerMotores();
  modoAutonomoActivo = true;
  moverServoCentro();
  autEstado = AS_IDLE;
  lastAction = "started";
  Serial.println("🤖 Modo autónomo activado (state machine)");
}

void detenerModoAutonomo() {
  modoAutonomoActivo = false;
  detenerMotores();
  moverServoCentro();
  autEstado = AS_IDLE;
  lastAction = "stopped";
  Serial.println("🛑 Modo autónomo detenido");
}

bool estaAutonomoActivo() {
  return modoAutonomoActivo;
}
