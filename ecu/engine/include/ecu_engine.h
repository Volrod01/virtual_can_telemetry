#ifndef ECU_ENGINE_H
#define ECU_ENGINE_H

// ===============================
// CAPTEURS (Entrées ECU)
// ===============================
typedef struct
{
    // Capteur de position vilebrequin
    int rpm; // tr/min
    float crank_angle; // degrés 0–720 (cycle)

    // Position arbre à cames (phasage)
    float cam_angle; // degrés

    // Papillon (TPS)
    float throttle_pos; // % 0–100

    // Débit d'air ou pression d'admission
    float maf; // g/s  (si MAF)
    float map; // kPa  (si MAP)

    // Température d'air d'admission
    float iat; // °C

    // Température coolant
    float coolant_temp; // °C

    // Sonde lambda amont (O2 primaire)
    float o2_upstream; // tension 0.1–0.9V

    // Sonde lambda aval (optionnel)
    float o2_downstream; // tension 0.1–0.9V

} ECU_Sensors;

// ===============================
// ÉTAT MOTEUR CALCULÉ PAR L'ECU
// ===============================
typedef struct
{
    float engine_load; // % 0–100
    float air_mass; // mg/cycle
    float target_lambda; // rapport air/carburant visé
    float current_lambda; // lambda calculé
    float fuel_mass; // mg/cycle
    float ignition_advance; // °BTDC

    // Température globale moteur dans une logique ECU
    float engine_temp; // °C (filtrée / calcul interne)

} ECU_Internal;

// ===============================
// ACTUATEURS (Sorties ECU)
// ===============================
typedef struct
{
    // Injecteurs
    float injection_time_ms; // durée injection en ms

    // Allumage
    float spark_advance; // °BTDC

    // Commande papillon électronique (si ETC)
    float throttle_command; // % 0–100

    // Commande de variation d’arbre à cames (VVT)
    float vvt_intake_angle; // °
    float vvt_exhaust_angle; // °

    // IAC (si papillon mécanique)
    float idle_air_valve; // %

    // EVAP (optionnel)
    float evap_duty; // %

} ECU_Actuators;

// ===============================
// STRUCTURE PRINCIPALE ECU
// ===============================
typedef struct
{
    ECU_Sensors sensors; // Capteurs en entrée
    ECU_Internal internal; // Calcul ECUs internes
    ECU_Actuators actuators; // Sorties vers actionneurs

} ECU_Engine;

#endif // ! ECU_ENGINE_H
