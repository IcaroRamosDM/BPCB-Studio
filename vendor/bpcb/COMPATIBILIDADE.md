# Compatibilidade BPCB

[English](#english) · [Español](#español)

O BPCB Studio 0.7.0 traduz a interface e os diagnósticos para português brasileiro, inglês e espanhol. A mudança de idioma conserva os identificadores, as unidades e os textos já salvos no projeto. O arquivo [de integridade](COMMUNICATION-SNAPSHOT.json) identifica os módulos de comunicação incorporados ao editor.

Em 01/10/2026, o Studio recebeu os módulos `common`, `model`,
`packages`, `browse`, `pdf`, `assessment` e `windows_compat` do BPCB 0.8.0.
O cabeçalho preserva a interface do Studio, com as declarações de plataforma.
`jobs.c` mantém a execução usada pelo Studio, adaptada para processos Windows.
Não foram incorporados histórico de resultados, calibração ou aquisição Rigol.

A exportação mantém o pacote `.bancada` no schema 1 e a API 2. Pacotes Windows usam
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

## English

Studio 0.7.0 provides the interface and diagnostics in Brazilian Portuguese, English and Spanish. Changing languages preserves the project's identifiers, units and saved text. The `.bancada` package retains schema 1 and API 2.

Studio uses an independent copy of the BPCB modules. The [integrity file](COMMUNICATION-SNAPSHOT.json) lists the communication sources and their hashes. The executor keeps diagnostic output separate from JSONL messages on Windows. Windows packages include an executable and its DLLs with SHA-256 checks.

Studio 0.6.2 adopted measurement comparison from BPCB 0.16.1. Version 0.6.3 requires complete byte and mask strings as in BPCB 0.16.2. Version 0.6.4 adopted the percentage boundary checks from BPCB 0.16.3. Changing the language of a diagnostic preserves these rules.

## Español

Studio 0.7.0 ofrece la interfaz y los diagnósticos en portugués de Brasil, inglés y español. El cambio de idioma conserva los identificadores, las unidades y los textos guardados en el proyecto. El paquete `.bancada` conserva el esquema 1 y la API 2.

Studio utiliza una copia independiente de los módulos de BPCB. El [archivo de integridad](COMMUNICATION-SNAPSHOT.json) enumera los archivos de comunicación y sus huellas. En Windows, el ejecutor separa los diagnósticos de los mensajes JSONL. El paquete contiene el ejecutable y sus DLL con comprobaciones SHA-256.

Studio 0.6.2 adoptó los criterios de comparación de BPCB 0.16.1. La versión 0.6.3 requiere las cadenas completas de bytes y máscara, como BPCB 0.16.2. La versión 0.6.4 incorporó las comprobaciones de los límites porcentuales de BPCB 0.16.3. Cambiar el idioma de los diagnósticos conserva estas reglas.
