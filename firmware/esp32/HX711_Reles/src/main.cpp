/**
 * @file main.cpp
 * @brief Programa de prueba para Fase 4: HX711 + Relés K1..K5
 *
 * Proyecto: RSA-PPP-2026-13 — Multiplexor Geotécnico 24 Canales
 * Hardware: Placa acople_esp32 + ESP32 Dev Module (WROOM)
 */

#include <Arduino.h>
#include "DriverHX711.h"
#include "ControladorReles.h"

// Pines asignados en placa de acople para ESP32 clasico
#define PIN_HX711_DOUT   4    // GPIO 4  (IO4 / DT)
#define PIN_HX711_SCK    33   // GPIO 33 (A5 / SCK_)

// Factores de calibración (Actividad 5: actualizado tras regresión lineal experimental R² = 0.99978)
#define ESCALA_DEFORMACION   193.70f   // Cuentas por gramo (193.70 LSB/g)
#define ESCALA_TEMPERATURA   1.0f      // Cuentas por cada °C

// Selección de resistencia interna en placa puente_reles:
//   SENSOR_TIPO_1 → K5=0 (R2 ≈ 40 Ω)
//   SENSOR_TIPO_2 → K5=1 (R3 ≈ 90.7 Ω)
#define TIPO_SENSOR_ACTIVO   SENSOR_TIPO_2

DriverHX711       hx711(PIN_HX711_DOUT, PIN_HX711_SCK);
ControladorReles  reles;

static int32_t offsetDeformacion = 0;
static int32_t offsetTemperatura = 0;

static void imprimirResultado(const char* etiqueta, const char* unidad,
                              int32_t raw, int32_t offset, float escala) {
    Serial.print("  ");
    Serial.print(etiqueta);
    Serial.print(" : ");
    if (raw == INT32_MIN) {
        Serial.println("ERROR de lectura");
        return;
    }
    if (raw == 8388607 || raw == -8388608) {
        Serial.print(raw == 8388607 ? "[SATURADO +] " : "[SATURADO -] ");
        Serial.print("(RAW: ");
        Serial.print(raw);
        Serial.println(")");
        return;
    }
    int32_t cuentas = raw - offset;
    float valor = (float)cuentas / escala;
    Serial.print(valor, 2);
    Serial.print(" ");
    Serial.print(unidad);
    Serial.print(" | Cuentas netas: ");
    Serial.print(cuentas);
    Serial.print(" | (RAW: ");
    Serial.print(raw);
    Serial.println(")");
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n======================================");
    Serial.println("  RSA-PPP-2026-13 — PROYECTO HX711_Reles");
    Serial.println("  Fase 4: Driver HX711 + Relés K1..K5");
    Serial.println("======================================\n");

    // 1. Relés en estado seguro
    Serial.println("[SETUP] Asegurando relés...");
    reles.estadoSeguro();

    // 2. Inicializar el convertidor HX711
    Serial.println("[SETUP] Inicializando HX711...");
    if (!hx711.iniciar()) {
        Serial.println("[SETUP] ¡ALERTA! El HX711 no responde.");
        Serial.println("  -> Revisa conexión en GPIO 4 (DT) y GPIO 33 (SCK).");
        Serial.println("  -> Revisa alimentación de 5V y GND.");
        while (true) {
            delay(1000);
        }
    }

    // 3. Tarar / calibrar offset independiente para cada modo en reposo
    Serial.println("[SETUP] Calculando tara de Deformación...");
    reles.iniciarMedicionDeformacion(TIPO_SENSOR_ACTIVO);
    hx711.tarar(15);
    offsetDeformacion = hx711.getOffset();
    reles.detenerMedicion();

    Serial.println("[SETUP] Calculando tara de Temperatura...");
    reles.iniciarMedicionTemperatura(TIPO_SENSOR_ACTIVO);
    hx711.tarar(15);
    offsetTemperatura = hx711.getOffset();
    reles.detenerMedicion();

    Serial.println("[SETUP] Inicialización completada. Iniciando ciclo...\n");
}

void loop() {
    static uint32_t ciclo = 0;
    ciclo++;

    Serial.print("\n=== Ciclo #");
    Serial.print(ciclo);
    Serial.println(" ==============================");

    // -------------------------------------------------------------
    // 1. Medición de Deformación Mecánica (Modo 11)
    // -------------------------------------------------------------
    Serial.println(">>> Modo DEFORMACION (µε)");
    reles.iniciarMedicionDeformacion(TIPO_SENSOR_ACTIVO);
    int32_t rawDeformacion = hx711.leerMediana(5, 2);
    reles.detenerMedicion();

    // -------------------------------------------------------------
    // 2. Medición de Temperatura Interna (Modo 00)
    // -------------------------------------------------------------
    Serial.println(">>> Modo TEMPERATURA (°C)");
    reles.iniciarMedicionTemperatura(TIPO_SENSOR_ACTIVO);
    int32_t rawTemperatura = hx711.leerMediana(5, 2);
    reles.detenerMedicion();

    // -------------------------------------------------------------
    // 3. Reporte de Datos
    // -------------------------------------------------------------
    Serial.println("--- Resultados ---");
    imprimirResultado("Deformacion", "µε", rawDeformacion, offsetDeformacion, ESCALA_DEFORMACION);
    imprimirResultado("Temperatura", "°C", rawTemperatura, offsetTemperatura, ESCALA_TEMPERATURA);
    Serial.println("-------------------\n");

    delay(3000);
}