# Compatibilidade BPCB

Em 01/10/2026, a cópia privada do Studio recebeu os módulos `common`, `model`,
`packages`, `browse`, `pdf`, `assessment` e `windows_compat` do BPCB 0.8.0.
O cabeçalho preserva a interface do Studio, com as declarações de plataforma.
`jobs.c` mantém a execução usada pelo Studio, adaptada para processos Windows.
Não foram incorporados histórico de resultados, calibração ou aquisição Rigol.

A exportação mantém `axtor.bancada`, schema 1 e API 2. Pacotes Windows usam
`windows-x86_64`, executores `.exe` e suas DLLs verificadas por SHA-256.
A saída de diagnóstico do processo Windows usa um canal separado do protocolo
JSONL, impedindo que mensagens de bibliotecas prejudiquem o encerramento.
O despertar da interface é dirigido por eventos; não há temporizador em repouso.

Esta é uma cópia independente: alterações aqui não modificam o projeto BPCB.

## Avaliação de medições em 27/12/2026

Na versão 0.6.2, somente o módulo `assessment.c` foi atualizado a partir do
[BPCB 0.16.1](https://github.com/IcaroRamosDM/BPCB/blob/v0.16.1/core/assessment.c).
As duas aplicações usam os mesmos critérios para comparar bytes e tratar
limites numéricos. A cópia dos módulos de comunicação permanece independente.

Na versão 0.6.3, o [avaliador do BPCB 0.16.2](https://github.com/IcaroRamosDM/BPCB/blob/v0.16.2/core/assessment.c)
exige o texto completo dos bytes e da máscara. A cópia de comunicação e seus
identificadores de integridade permanecem os mesmos.

Na versão 0.6.4, o [avaliador do BPCB 0.16.3](https://github.com/IcaroRamosDM/BPCB/blob/v0.16.3/core/assessment.c)
preserva diferenças pequenas na comparação com a margem absoluta e inclui os
valores exatamente no limite da tolerância percentual.
