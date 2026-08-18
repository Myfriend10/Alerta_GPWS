# Matriz de cobertura MC/DC

Cada linha abaixo identifica uma decisão composta em `src/gpws.c`. `T` e `F`
indicam o valor de cada condição atômica. Um par marcado demonstra que somente a
condição indicada muda enquanto o resultado da decisão muda.

## Decisões de alerta

| Decisão | Expressão | Vetores requeridos | Independência | Caso de teste |
|---|---|---|---|---|
| D-PROC-01 | `low && excessive` | TT→T, TF→F, FT→F | C1: TT/FT; C2: TT/TF | `test_decision_low_and_excessive_mcdc` |
| D-PROC-02 | `excessive && agl < 1000` | TT→T, FT→F, TF→F | C1: TT/FT; C2: TT/TF | `test_decision_excessive_and_caution_altitude_mcdc` |
| D-PROC-03 | `trend && agl < 2000` | TT→T, FT→F, TF→F | C1: TT/FT; C2: TT/TF | `test_decision_trend_and_altitude_mcdc` |
| D-LEVEL-01 | `low && excessive` | TT→T, TF→F, FT→F | C1: TT/FT; C2: TT/TF | `test_determine_alert_level_and_null` |

## Validação de sensores

| Decisão | Condições | Vetores/pares | Caso de teste |
|---|---|---|---|
| D-VAL-01 | `agl < min || agl > max` | TF→T, FT→T, FF→F | `test_sensor_validation_altitude_mcdc` |
| D-VAL-02 | `!finite(rate) || rate < -100 || rate > 100` | TFF→T, FTF→T, FFT→T, FFF→F | `test_sensor_validation_descent_rate_mcdc` |
| D-VAL-03 | `!finite(vertical) || vertical < -100 || vertical > 100` | TFF→T, FTF→T, FFT→T, FFF→F | `test_sensor_validation_vertical_rate_mcdc` |
| D-VAL-04 | `terrain < min || terrain > max` | TF→T, FT→T, FF→F | `test_sensor_validation_other_ranges`, `test_sensor_validation_other_boundaries` |

## API e auto-teste

| Decisão | Expressão | Vetores requeridos | Caso de teste |
|---|---|---|---|
| D-API-01 | `gpws != NULL && alarm` | TT→T, TF→F, F-→F | `test_getters_and_acknowledgement` |
| D-BIT-01 | `initialized && index < 10 && count <= 10` | TTT→T, F--→F, TF-→F, TTF→F | `test_self_test_mcdc` |

Decisões simples e operadores condicionais também são exercitados nos dois
resultados. A comprovação definitiva deve ser extraída do relatório instrumentado;
esta matriz registra a intenção e a rastreabilidade dos dados de teste.
