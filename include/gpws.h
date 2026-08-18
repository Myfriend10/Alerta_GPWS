/*
 * GPWS - Ground Proximity Warning System
 * Sistema de Alerta de Proximidade do Solo para Aviões
 * 
 * Implementação em C conforme aviônica crítica:
 * - Sem malloc (memória estática)
 * - Sem recursão
 * - Tipos de dados com tamanho fixo
 */

#ifndef GPWS_H
#define GPWS_H

#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
   CONSTANTES E DEFINIÇÕES
   ============================================================================ */

#define GPWS_LOW_ALTITUDE_M              INT32_C(300)
#define GPWS_CAUTION_ALTITUDE_M          INT32_C(1000)
#define GPWS_TREND_ALERT_ALTITUDE_M      INT32_C(2000)
#define GPWS_RAPID_TREND_DELTA_M         INT32_C(20)

/* Faixas aceitas pelo simulador. */
#define GPWS_MIN_AGL_M                   INT32_C(-100)
#define GPWS_MAX_AGL_M                   INT32_C(20000)
#define GPWS_MIN_TERRAIN_ALTITUDE_FT     INT32_C(-2000)
#define GPWS_MAX_TERRAIN_ALTITUDE_FT     INT32_C(30000)
#define GPWS_MAX_VERTICAL_RATE_MPS       100.0f
#define GPWS_MAX_AIRSPEED_KNOTS          UINT32_C(700)
#define GPWS_MAX_AIRCRAFT_PHASE          UINT8_C(4)

/* Número máximo de amostras no histórico para detecção de tendência */
#define GPWS_MAX_HISTORY_SAMPLES 10

/* ============================================================================
   TIPOS E ENUMERAÇÕES
   ============================================================================ */

/**
 * Estados do sistema GPWS
 */
typedef enum {
    GPWS_STATE_INIT = 0,        /* Inicializando */
    GPWS_STATE_STANDBY = 1,     /* Pronto (sem alerta) */
    GPWS_STATE_WARNING = 2,     /* Alerta ativo */
    GPWS_STATE_CRITICAL = 3,    /* Alerta crítico */
    GPWS_STATE_FAULT = 4        /* Falha no sistema */
} gpws_state_t;

/**
 * Níveis de alerta do GPWS
 */
typedef enum {
    GPWS_ALERT_NONE = 0,          /* Sem alerta */
    GPWS_ALERT_WARNING = 1,       /* Alerta de atenção */
    GPWS_ALERT_CAUTION = 2,       /* Alerta de precaução */
    GPWS_ALERT_CRITICAL = 3       /* Alerta crítico */
} gpws_alert_level_t;

/**
 * Razões para o alerta
 */
typedef enum {
    GPWS_REASON_NONE = 0,
    GPWS_REASON_LOW_ALTITUDE = 1,
    GPWS_REASON_EXCESSIVE_DESCENT_RATE = 2,
    GPWS_REASON_TERRAIN_AHEAD = 3,
    GPWS_REASON_COMBINED = 4,
    GPWS_REASON_SENSOR_FAULT = 5
} gpws_alert_reason_t;

/**
 * Dados de entrada do sistema aviônico
 * Simulam sensores reais da aeronave
 */
typedef struct {
    int32_t altitude_feet;              /* Altitude em pés */
    int32_t altitude_above_ground;      /* Altura acima do solo (AGL) em metros */
    float descent_rate_mps;             /* Taxa de descida em m/s (negativa = descendo) */
    float vertical_velocity_mps;        /* Velocidade vertical em m/s */
    uint32_t airspeed_knots;            /* Velocidade (nós) */
    uint8_t aircraft_phase;             /* Fase da aeronave: 0=solo, 1=decolagem, 2=voo, 3=aproximação, 4=pouso */
    bool landing_gear_down;             /* Trem de pouso abaixado? */
    bool flaps_deployed;                /* Flaps acionados? */
    int32_t terrain_altitude_feet;      /* Altitude do terreno MSL (pés) */
} gpws_sensor_data_t;

/**
 * Saída/Estado do sistema GPWS
 */
typedef struct {
    gpws_state_t system_state;          /* Estado atual do sistema */
    gpws_alert_level_t alert_level;     /* Nível do alerta ativo */
    gpws_alert_reason_t alert_reason;   /* Motivo do alerta */
    bool alarm_active;                  /* Alarme sonoro deve tocar? */
    uint32_t alert_counter;             /* Contador de ciclos em alerta */
    int32_t height_above_terrain;       /* Altura acima do terreno (metros) */
    float descent_rate_limit;           /* Limite de descida relativo à altitude */
} gpws_output_t;

/**
 * Estrutura principal do sistema GPWS
 */
typedef struct {
    gpws_sensor_data_t sensor_data;
    gpws_output_t output;
    
    /* Histórico para detecção de tendências */
    int32_t altitude_history[GPWS_MAX_HISTORY_SAMPLES];
    uint8_t history_index;
    uint8_t history_count;
    
    /* Contadores para debouncing e histerese */
    uint32_t alert_active_counter;
    uint32_t descent_rate_counter;
    
    /* Flags de inicialização e saúde */
    bool is_initialized;
    bool sensor_fault;
    uint8_t fault_code;
} gpws_system_t;

/* ============================================================================
   FUNÇÕES PÚBLICAS
   ============================================================================ */

/**
 * Inicializa o sistema GPWS
 * 
 * @param gpws Ponteiro para a estrutura do sistema
 */
void gpws_init(gpws_system_t *gpws);

/**
 * Reinicializa o sistema GPWS
 * 
 * @param gpws Ponteiro para a estrutura do sistema
 */
void gpws_reset(gpws_system_t *gpws);

/**
 * Processa uma leitura de sensores e atualiza o estado do sistema
 * 
 * @param gpws Ponteiro para a estrutura do sistema
 * @param sensor_data Dados dos sensores da aeronave
 */
void gpws_process(gpws_system_t *gpws, const gpws_sensor_data_t *sensor_data);

/**
 * Verifica se há condição de baixa altitude
 * 
 * @param altitude_agl Altura acima do solo em metros
 * @return true se altitude está perigosamente baixa
 */
bool gpws_check_low_altitude(int32_t altitude_agl);

/**
 * Verifica se a taxa de descida é excessiva
 * 
 * @param descent_rate Taxa de descida em m/s (negativa = descendo)
 * @param altitude_agl Altura acima do solo em metros
 * @return true se taxa de descida é perigosa para a altitude atual
 */
bool gpws_check_excessive_descent(float descent_rate, int32_t altitude_agl);

/**
 * Determina o nível de alerta baseado nas condições
 * 
 * @param gpws Ponteiro para o sistema
 * @return Nível de alerta apropriado
 */
gpws_alert_level_t gpws_determine_alert_level(const gpws_system_t *gpws);

/**
 * Retorna a estrutura de saída do sistema (estado, alertas, etc)
 * 
 * @param gpws Ponteiro para o sistema
 * @return Estrutura de saída com informações atualizadas
 */
gpws_output_t gpws_get_output(const gpws_system_t *gpws);

/**
 * Retorna o estado atual do sistema
 * 
 * @param gpws Ponteiro para o sistema
 * @return Estado atual
 */
gpws_state_t gpws_get_state(const gpws_system_t *gpws);

/**
 * Retorna o nível de alerta atual
 * 
 * @param gpws Ponteiro para o sistema
 * @return Nível de alerta
 */
gpws_alert_level_t gpws_get_alert_level(const gpws_system_t *gpws);

/**
 * Retorna o motivo do alerta
 * 
 * @param gpws Ponteiro para o sistema
 * @return Razão do alerta
 */
gpws_alert_reason_t gpws_get_alert_reason(const gpws_system_t *gpws);

/**
 * Verifica se o alarme está ativo
 * 
 * @param gpws Ponteiro para o sistema
 * @return true se deve tocar alarme
 */
bool gpws_is_alarm_active(const gpws_system_t *gpws);

/**
 * Limpa/silencia manualmente o alerta (simula reconhecimento do piloto)
 * 
 * @param gpws Ponteiro para o sistema
 */
void gpws_acknowledge_alert(gpws_system_t *gpws);

/**
 * Simula execução de um ciclo de testes integrais
 * 
 * @param gpws Ponteiro para o sistema
 * @return true se todos os testes passarem
 */
bool gpws_self_test(gpws_system_t *gpws);

/**
 * Simula uma falha no sistema
 * 
 * @param gpws Ponteiro para o sistema
 * @param fault_code Código de falha
 */
void gpws_inject_fault(gpws_system_t *gpws, uint8_t fault_code);

#endif /* GPWS_H */
