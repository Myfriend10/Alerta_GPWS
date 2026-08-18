# Requisitos do simulador GPWS

## Escopo e premissas

Este é um simulador educacional executado em host. Ele demonstra práticas de C
embarcado e cobertura estrutural; não é um GPWS certificado nem deve ser usado em
uma aeronave. Todos os limites são requisitos do exemplo, não valores normativos.

`altitude_above_ground` (AGL, metros) alimenta a lógica de alerta.
`altitude_feet` e `terrain_altitude_feet` são altitudes MSL em pés e servem apenas
para calcular `height_above_terrain`.

## Requisitos funcionais

| ID | Requisito | Verificação |
|---|---|---|
| REQ-001 | `gpws_init` deve produzir um sistema inicializado em STANDBY, sem alerta ou falha. | Teste unitário |
| REQ-002 | Ponteiros nulos não devem causar acesso inválido. | Teste + sanitizadores |
| REQ-003 | Uma entrada fora das faixas declaradas em `gpws.h`, ou taxa não finita, deve levar a FAULT/CRITICAL com alarme. | Testes de limite e MC/DC |
| REQ-004 | AGL menor ou igual a 300 m deve ser classificada como baixa altitude. | Testes 300/301 m |
| REQ-005 | O limite de descida deve ser 2, 3, 4 ou 5 m/s nas faixas `<300`, `<600`, `<1000` e `>=1000` m. | Testes de fronteira |
| REQ-006 | Baixa altitude e descida excessiva devem gerar CRITICAL/COMBINED. | D-PROC-01 |
| REQ-007 | Apenas baixa altitude deve gerar WARNING/LOW_ALTITUDE. | D-PROC-01 |
| REQ-008 | Descida excessiva abaixo de 1000 m deve gerar CAUTION/EXCESSIVE_DESCENT_RATE. | D-PROC-02 |
| REQ-009 | Queda maior que 20 m entre amostras consecutivas, abaixo de 2000 m, deve gerar CAUTION. | D-PROC-03 |
| REQ-010 | Fora dos envelopes anteriores, o sistema deve permanecer em STANDBY e zerar contadores transitórios. | Teste de recuperação |
| REQ-011 | O histórico deve ser circular, conter no máximo dez amostras e continuar válido apó o wrap. | Teste de wrap |
| REQ-012 | Contadores devem saturar em `UINT32_MAX`, sem overflow. | Teste de saturação + UBSan |
| REQ-013 | Reconhecer um alerta deve silenciar o alarme sem alterar seu estado/classificação. | Teste unitário |
| REQ-014 | Uma leitura válida posterior a falha de sensor deve limpar a falha e reavaliar o estado. | Teste de recuperação |

## Restrições de implementação

| ID | Restrição |
|---|---|
| NFR-001 | O código de produção não usará alocação dinâmica. |
| NFR-002 | O código de produção não usará recursão. |
| NFR-003 | Dados inteiros persistentes usarão tipos de largura definida de `stdint.h`. |
| NFR-004 | O build deve passar com avisos estritos tratados como erro. |
| NFR-005 | A unidade `src/gpws.c` deve atingir 100% de linhas, ramos e MC/DC na campanha final. |

`float`, `bool` e `enum` permanecem dependentes da implementação C. Para um alvo
embarcado real, suas representações devem ser confirmadas por asserções de compilação
ou substituídas por representações inteiras/ponto fixo apropriadas ao compilador-alvo.
