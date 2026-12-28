# BPCB Studio 0.7.0 — mapas, quadros UART e depuração

[Português brasileiro](../HOW_TO_USE.md) · [English](#english) · [Español](#español)

Recursos disponíveis desde 0.6.0. [Exemplo passo a passo](../HOW_TO_USE.md).

## Fluxo de autoria

Em **Testes e etapas**, edite o teste e cadastre seu **Mapa de conexões**.
Use um identificador único por conexão, o conector/pino da PCB, o pino do
adaptador, a função, o canal e os limites de tensão declarados. Conexões manuais
podem usar o canal manual; os demais canais devem existir na declaração do teste.
Pinos repetidos, barramentos incompatíveis e tensões acima dos limites informados
são recusados ao validar/exportar.

O mapa é específico de cada teste. É incorporado ao .bancada e às instruções
apresentadas no BPCB. Os valores não constituem medição ou aprovação elétrica.

Em uma etapa **Comunicação**, escolha **Protocolo UART** e **Quadro binário
configurável**. Abra o editor de formato para cadastrar campos, ordem dos bytes,
escala, unidade, limites e checksum. A prévia decodifica bytes em memória.
O campo escolhido alimenta a variável da etapa. Todas as leituras decodificadas
ficam na aquisição. Sem captura, a simulação decodifica o quadro de exemplo
declarado; com captura, utiliza a reprodução e suas falhas.

Os exemplos Laboratorio/UART_Quadro.bpcb e Laboratorio/Mapa_I2C.bpcb começam em
simulação. UART_Quadro.formato.json pode ser importado no editor de ambos os
programas. Adapte pinagem, comandos e níveis à documentação do dispositivo real.

## Depurar

Selecione um teste e use **Depurar** no rodapé. O executor utiliza um pacote
temporário de simulação. A aba **Depurador** mostra:

- Pontos de parada, marcados na lista de etapas.
- Próxima etapa destacada e variáveis antes da execução.
- Continuar, Avançar etapa, Pausar e Inspecionar.
- Caminho percorrido, limitado às últimas 512 visitas.

A primeira etapa inicia pausada. **Avançar etapa** executa a etapa atual e pausa
antes da próxima. **Continuar** respeita os pontos marcados, inclusive em desvios
e repetições. **Pausar** aguarda a próxima fronteira entre etapas. Confirmações
normais e medições manuais mantêm seus diálogos próprios.

Pausas do depurador não consomem o prazo do teste. Cada espera tem limite de uma
hora e a sessão tem limite de duas horas. **Interromper** cancela a execução.
Pontos de parada ficam em memória e não são exportados. A inspeção apresenta até
256 variáveis/20 KiB por parada, com aviso de truncamento. O caminho e o log
também são limitados para evitar crescimento indefinido.

O motor e o protocolo recusam depuração no modo físico. Não é um recurso para
deixar saídas energizadas enquanto se navega pelo editor.

## Formatos e compatibilidade

Projetos novos usam schema 3. Studio 0.6 lê schemas 1, 2 e 3; arquivos antigos
simples conservam sua marca ao salvar. Adotar mapas ou quadros muda a marca para
3, evitando abertura silenciosa em um editor que descarte os novos campos.
.bancada permanece schema 1/API 2. Mapas/quadros requerem BPCB 0.16; laboratório
anterior requer 0.15 e blocos brutos mantêm os mínimos anteriores.

O BPCB 0.16 também oferece preparação guiada, registro explícito de compatibilidade
e pacotes portáteis .bpcbfirmware. Consulte o WORKBENCH.md do BPCB. Firmware e
pacotes de procedimentos .bancada têm funções diferentes.

## English

### Map the wiring and read a frame

In **Tests and steps**, edit a test and open **Wiring map for this test**. Enter a unique ID for each connection, the PCB connector and pin, the adapter pin, the function, the channel and the voltage limits. Manual connections can use the manual channel. Declare all other channels in the test. Validation rejects duplicate pins, incompatible buses and values above the declared limits. The package includes the wiring instructions for BPCB. The values you enter describe the setup and do not measure a live board.

For a communication step, select **UART protocol** and **Configurable binary frame**. In the frame editor, set the fields, byte order, scale, unit, limits and checksum. Preview decodes a sample in memory. The selected field sets the step variable. All decoded readings are kept together. If you attach a capture, simulation replays its contents and any selected fault instead of using the example bytes.

Try [UART](../examples/Laboratorio/UART_Quadro.bpcb) or [I²C](../examples/Laboratorio/Mapa_I2C.bpcb) in simulation. Both applications can import the same [frame definition](../examples/Laboratorio/UART_Quadro.formato.json). Check pin numbers, commands and levels against the actual device documentation before using an adapter.

### Follow a sequence

1. Select a test and click **Debug**. Studio builds a temporary simulation package and pauses before the first step. The **Debugger** tab shows the next step and the current variables.
2. Mark breakpoints in the list. **Step** executes one step. **Continue** runs to the next breakpoint, including in branches and loops. **Pause** stops at the next boundary. Manual readings and confirmations still open their own dialogs.
3. Use **Inspect** to check up to 256 variables or 20 KiB per stop. A warning indicates truncation. The path shows the latest 512 visits. **Stop** cancels the run.

A pause does not use the test's time budget. Each wait is limited to one hour and each session to two hours. Breakpoints stay in memory. The debugger is restricted to simulation.

### Formats

Studio reads project schemas 1 to 3. New projects use schema 3. Older files keep their schema until a newer feature requires a change. Maps and frames require schema 3 and BPCB 0.16 or later. Lab features require 0.15. The test package uses `.bancada` schema 1 and API 2. Use `.bpcbfirmware` for firmware only.

## Español

### Preparar el mapa de conexiones y leer una trama

En **Pruebas y pasos**, edita una prueba y abre **Mapa de conexiones de la prueba**. Indica un identificador único por conexión, el conector y pin de la placa, el pin del adaptador, la función, el canal y los límites de tensión. Las conexiones manuales pueden usar el canal manual. Declara el resto en la prueba. La validación rechaza pines repetidos, buses incompatibles y valores superiores a los límites indicados. El paquete incluye las instrucciones para BPCB. Los valores introducidos describen el montaje y no miden la tensión de la placa.

En un paso de comunicación, selecciona **Protocolo UART** y **Trama binaria configurable**. Define los campos, el orden de bytes, la escala, la unidad, los límites y la suma de verificación. La vista previa decodifica una muestra en memoria. El campo elegido asigna el valor de la variable. Se conservan todas las lecturas decodificadas. Si adjuntas una captura, la simulación reproduce su contenido y los fallos seleccionados en lugar de utilizar los bytes de ejemplo.

Prueba [UART](../examples/Laboratorio/UART_Quadro.bpcb) o [I²C](../examples/Laboratorio/Mapa_I2C.bpcb) en simulación. Ambas aplicaciones aceptan la misma [definición de trama](../examples/Laboratorio/UART_Quadro.formato.json). Comprueba los pines, los comandos y los niveles en la documentación del dispositivo antes de conectar un adaptador.

### Seguir una secuencia

1. Selecciona la prueba y pulsa **Depurar**. Studio crea un paquete temporal de simulación y se detiene antes del primer paso. **Depurador** muestra el paso siguiente y las variables actuales.
2. Marca puntos de parada en la lista. **Avanzar** ejecuta un paso. **Continuar** ejecuta hasta el siguiente punto, incluso en saltos y bucles. **Pausa** se detiene entre dos pasos. Las lecturas manuales y las confirmaciones mantienen sus propios diálogos.
3. **Inspeccionar** permite revisar hasta 256 variables o 20 KiB por parada. Un aviso indica si faltan datos por falta de espacio. El recorrido conserva las últimas 512 visitas. **Detener** cancela la ejecución.

Las pausas no consumen el plazo de la prueba. Cada espera dura como máximo una hora y cada sesión dos horas. Los puntos de parada permanecen en memoria. La depuración solo funciona en simulación.

### Formatos

Studio lee los esquemas de proyecto 1 a 3. Los proyectos nuevos usan el esquema 3. Los anteriores conservan su esquema hasta que una función requiera otra versión. Los mapas y las tramas requieren el esquema 3 y BPCB 0.16 o posterior. El laboratorio requiere 0.15. El paquete de pruebas `.bancada` usa el esquema 1 y la API 2. Reserva `.bpcbfirmware` para el firmware.
