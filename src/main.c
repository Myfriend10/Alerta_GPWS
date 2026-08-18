/*
 * Exemplo de uso do GPWS - Ground Proximity Warning System
 * Demonstra como usar o sistema em uma aplicação aviônica
 */

#include <stdio.h>
#include <inttypes.h>
#include "gpws.h"

/**
 * Imprime uma mensagem legível sobre o estado do sistema
 */
static void print_gpws_status(const gpws_system_t *gpws) {
    printf("\n=== GPWS STATUS ===\n");
    printf("Estado do Sistema: ");
    
    switch (gpws->output.system_state) {
        case GPWS_STATE_INIT:
            printf("INICIALIZANDO\n");
            break;
        case GPWS_STATE_STANDBY:
            printf("PRONTO (sem alerta)\n");
            break;
        case GPWS_STATE_WARNING:
            printf("ALERTA ATIVO\n");
            break;
        case GPWS_STATE_CRITICAL:
            printf("*** ALERTA CRÍTICO ***\n");
            break;
        case GPWS_STATE_FAULT:
            printf("FALHA DO SISTEMA\n");
            break;
    }
    
    printf("Nível de Alerta: ");
    switch (gpws->output.alert_level) {
        case GPWS_ALERT_NONE:
            printf("Nenhum\n");
            break;
        case GPWS_ALERT_WARNING:
            printf("Alerta\n");
            break;
        case GPWS_ALERT_CAUTION:
            printf("Precaução\n");
            break;
        case GPWS_ALERT_CRITICAL:
            printf("Crítico\n");
            break;
    }
    
    printf("Motivo: ");
    switch (gpws->output.alert_reason) {
        case GPWS_REASON_NONE:
            printf("N/A\n");
            break;
        case GPWS_REASON_LOW_ALTITUDE:
            printf("Altitude muito baixa\n");
            break;
        case GPWS_REASON_EXCESSIVE_DESCENT_RATE:
            printf("Taxa de descida excessiva\n");
            break;
        case GPWS_REASON_TERRAIN_AHEAD:
            printf("Terreno à frente\n");
            break;
        case GPWS_REASON_COMBINED:
            printf("Combinação (baixa altitude + descida rápida)\n");
            break;
        case GPWS_REASON_SENSOR_FAULT:
            printf("Falha no sensor\n");
            break;
    }
    
    printf("Alarme Ativo: %s\n", gpws->output.alarm_active ? "SIM (🔔)" : "NÃO");
    printf("Altura acima terreno: %" PRId32 " m\n", gpws->output.height_above_terrain);
    printf("Limite descida permitida: %.2f m/s\n", gpws->output.descent_rate_limit);
    printf("Contador de alertas: %" PRIu32 "\n", gpws->output.alert_counter);
}

/**
 * Cenário 1: Voo normal em cruzeiro
 */
static void scenario_normal_flight(void) {
    printf("\n╔════════════════════════════════════════════════════════════════╗\n");
    printf("║ CENÁRIO 1: Voo Normal em Cruzeiro (10.000 pés)                ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n");
    
    gpws_system_t gpws;
    gpws_init(&gpws);
    
    gpws_sensor_data_t sensor_data = {
        .altitude_feet = 10000,
        .altitude_above_ground = 3048,        /* 10.000 pés ≈ 3.048 m */
        .descent_rate_mps = -0.5f,            /* Descida lenta */
        .vertical_velocity_mps = -0.5f,
        .airspeed_knots = 400,
        .aircraft_phase = 2,                  /* Voo em cruzeiro */
        .landing_gear_down = false,
        .flaps_deployed = false,
        .terrain_altitude_feet = 0
    };
    
    gpws_process(&gpws, &sensor_data);
    print_gpws_status(&gpws);
}

/**
 * Cenário 2: Descida controlada para pouso
 */
static void scenario_controlled_descent(void) {
    printf("\n╔════════════════════════════════════════════════════════════════╗\n");
    printf("║ CENÁRIO 2: Descida Controlada para Pouso                      ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n");
    
    gpws_system_t gpws;
    gpws_init(&gpws);
    
    /* Simula descida em etapas */
    int32_t altitudes[] = {5000, 3000, 1500, 500, 100};
    
    for (uint8_t i = 0; i < 5; i++) {
        gpws_sensor_data_t sensor_data = {
            .altitude_feet = altitudes[i],
            .altitude_above_ground = (altitudes[i] * 3048) / 10000,
            .descent_rate_mps = -2.0f,                /* Descida controlada */
            .vertical_velocity_mps = -2.0f,
            .airspeed_knots = 150,
            .aircraft_phase = 3,                      /* Aproximação */
            .landing_gear_down = true,
            .flaps_deployed = true,
            .terrain_altitude_feet = 0
        };
        
        printf("\n→ Altitude: %" PRId32 " pés\n", altitudes[i]);
        gpws_process(&gpws, &sensor_data);
        print_gpws_status(&gpws);
    }
}

/**
 * Cenário 3: Alerta de baixa altitude
 */
static void scenario_low_altitude_warning(void) {
    printf("\n╔════════════════════════════════════════════════════════════════╗\n");
    printf("║ CENÁRIO 3: Alerta de Baixa Altitude (300 pés)                 ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n");
    
    gpws_system_t gpws;
    gpws_init(&gpws);
    
    gpws_sensor_data_t sensor_data = {
        .altitude_feet = 300,
        .altitude_above_ground = 100,         /* Muito baixo! */
        .descent_rate_mps = -1.0f,
        .vertical_velocity_mps = -1.0f,
        .airspeed_knots = 120,
        .aircraft_phase = 4,                  /* Pouso */
        .landing_gear_down = true,
        .flaps_deployed = true,
        .terrain_altitude_feet = 0
    };
    
    gpws_process(&gpws, &sensor_data);
    print_gpws_status(&gpws);
}

/**
 * Cenário 4: Alerta crítico - Descida rápida demais!
 */
static void scenario_excessive_descent(void) {
    printf("\n╔════════════════════════════════════════════════════════════════╗\n");
    printf("║ CENÁRIO 4: ALERTA CRÍTICO - Descida Excessiva (STALL!)         ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n");
    
    gpws_system_t gpws;
    gpws_init(&gpws);
    
    gpws_sensor_data_t sensor_data = {
        .altitude_feet = 5000,
        .altitude_above_ground = 1500,
        .descent_rate_mps = -15.0f,           /* Descida MUITO rápida! */
        .vertical_velocity_mps = -15.0f,
        .airspeed_knots = 80,                 /* Velocidade baixa demais! */
        .aircraft_phase = 2,
        .landing_gear_down = true,
        .flaps_deployed = true,
        .terrain_altitude_feet = 0
    };
    
    gpws_process(&gpws, &sensor_data);
    print_gpws_status(&gpws);
    
    printf("\n⚠️  SITUAÇÃO CRÍTICA! Piloto deve agir imediatamente!\n");
}

/**
 * Cenário 5: Falha no sensor
 */
static void scenario_sensor_fault(void) {
    printf("\n╔════════════════════════════════════════════════════════════════╗\n");
    printf("║ CENÁRIO 5: Falha no Sensor de Altitude                        ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n");
    
    gpws_system_t gpws;
    gpws_init(&gpws);
    
    /* Dados inválidos para simular falha */
    gpws_sensor_data_t sensor_data = {
        .altitude_feet = -50000,              /* Inválido! */
        .altitude_above_ground = -1000,
        .descent_rate_mps = 999.0f,           /* Inválido! */
        .vertical_velocity_mps = 999.0f,
        .airspeed_knots = 600,
        .aircraft_phase = 0,
        .landing_gear_down = false,
        .flaps_deployed = false,
        .terrain_altitude_feet = 0
    };
    
    gpws_process(&gpws, &sensor_data);
    print_gpws_status(&gpws);
    
    printf("\n🔧 FALHA DETECTADA! Sistema entra em modo seguro (alarme crítico).\n");
}

/**
 * Teste de operações básicas
 */
static void test_basic_operations(void) {
    printf("\n╔════════════════════════════════════════════════════════════════╗\n");
    printf("║ TESTE: Operações Básicas do GPWS                             ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n");
    
    gpws_system_t gpws;
    gpws_init(&gpws);
    
    printf("\n[1] Teste de auto-inicialização...\n");
    if (gpws_get_state(&gpws) == GPWS_STATE_STANDBY) {
        printf("    ✓ Sistema inicializado corretamente (STANDBY)\n");
    } else {
        printf("    ✗ Erro na inicialização\n");
    }
    
    printf("\n[2] Teste de validação de altitude baixa...\n");
    if (gpws_check_low_altitude(250)) {
        printf("    ✓ 250m detectado como baixo\n");
    } else {
        printf("    ✗ Falha na detecção\n");
    }
    
    if (!gpws_check_low_altitude(500)) {
        printf("    ✓ 500m não detectado como crítico\n");
    } else {
        printf("    ✗ Falha na detecção\n");
    }
    
    printf("\n[3] Teste de auto-teste do sistema...\n");
    if (gpws_self_test(&gpws)) {
        printf("    ✓ Auto-teste PASSOU\n");
    } else {
        printf("    ✗ Auto-teste FALHOU\n");
    }
    
    printf("\n[4] Teste de reconhecimento de alerta...\n");
    gpws_inject_fault(&gpws, 0xFF);
    if (gpws_is_alarm_active(&gpws)) {
        printf("    ✓ Alarme injetado com sucesso\n");
        gpws_acknowledge_alert(&gpws);
        if (!gpws_is_alarm_active(&gpws)) {
            printf("    ✓ Alarme reconhecido (silenciado)\n");
        }
    }
}

/**
 * Função principal
 */
int main(void) {
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════════╗\n");
    printf("║        GPWS - Ground Proximity Warning System (SIMULATOR)      ║\n");
    printf("║         Sistema de Alerta de Proximidade ao Solo              ║\n");
    printf("║                    Aviônica Critical-Safe                     ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n");
    
    /* Executa cenários */
    scenario_normal_flight();
    scenario_controlled_descent();
    scenario_low_altitude_warning();
    scenario_excessive_descent();
    scenario_sensor_fault();
    
    /* Executa testes */
    test_basic_operations();
    
    printf("\n╔════════════════════════════════════════════════════════════════╗\n");
    printf("║                   FIM DA DEMONSTRAÇÃO                          ║\n");
    printf("╚════════════════════════════════════════════════════════════════╝\n\n");
    
    return 0;
}
