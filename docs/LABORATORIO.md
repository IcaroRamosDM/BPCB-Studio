# Laboratório · BPCB Studio 0.7.0

[Português brasileiro](../HOW_TO_USE.md) · [English](#english) · [Español](#español)

Para começar, siga o [exemplo sem placa](../HOW_TO_USE.md). Consulte o
[guia atual](WORKBENCH.md) para os mapas e quadros UART disponíveis desde 0.6.0.

## Referência histórica da versão 0.5.0

Use o Studio para editar o projeto `.bpcb` e exportar o pacote `.bancada`. Os blocos do laboratório exigem o executor BPCB 0.15 ou posterior.

## Criar uma sequência

1. Cadastre placa, conexões e teste. Comece em simulação. Ative comunicação no teste.
2. Se usar um barramento, selecione os adaptadores permitidos e limites. Para vários, escolha multicanal e edite até oito canais nomeados no editor estruturado.
3. Adicione uma etapa de comunicação: bytes brutos, componente IoT ou protocolo UART. Escolha canal, componente, endereço, ação e grandeza. O formulário apresenta opções compatíveis com o componente. Selecione unidade/critério adequados na etapa de resultado; não utilize os exemplos como especificação universal da placa.
4. Para IoT: BME280/BMP280, INA219, MPU6050 e OLED SSD1306. INA219 requer shunt real e LSB; MPU permite faixas; OLED requer confirmação visual além do ACK. Inicializar/medir escreve configurações, ler preserva-as quando aplicável.
5. Para UART: AT (eco, sucesso, mensagens espontâneas), resposta delimitada/fixa ou Modbus RTU funções 1/2/3/4/5/6/15/16. Modbus confere CRC, endereço, função, exceções e eco de escrita. RS-485 requer transceptor apropriado e conferência física de temporização.
6. Defina nome da variável, valor simulado e se a resposta simulada é válida. Um valor digitado é identificado como exemplo declarado, sem leitura física. Resultados inválidos falham mesmo com valor numericamente aceitável.
7. Opcionalmente importe captura/trace JSON para a etapa, escolha falha e índice. A captura é incorporada ao .bpcb e ao pacote; não importe dados que não queira distribuir. Reprodução utiliza tempo virtual e nunca abre hardware. Timeout, corrupção, truncamento e desconexão podem fazer a simulação falhar deliberadamente. Limpar captura/retirar reprodução é explícito.
8. Valide, simule, confira leituras/unidades/gráficos e exporte para a plataforma correta. Instale no BPCB, associe cada canal ao adaptador real e confira novamente conexões. Simulação não qualifica hardware.

## Versões e compatibilidade

Projetos novos usam **.bpcb schema 2** para impedir descarte silencioso dos campos novos em editores anteriores. Studio 0.5 lê schemas 1 e 2. Projetos antigos simples mantêm schema 1; ao adicionar recurso do laboratório/multicanal, a gravação/exportação marca schema 2. Mantenha uma cópia original ao voltar a uma versão antiga. O .bancada permanece schema 1 e API de execução 2. Pacotes antigos conservam mínimo BPCB 0.11; blocos brutos requerem 0.14; laboratório/multicanal requerem **0.15**. Exportações Linux e Windows contêm executores distintos: exporte na plataforma de destino.

## Desempenho e segurança

Todas as operações são validadas antes da primeira transferência. O executor prepara uma cópia privada das operações por índice de etapa, reaproveitada em laços; argumentos entregues ao transporte são cópias para impedir alteração do cache. Cada resposta e limite de execução continuam conferidos. Falhas interrompem a sequência e tentam os comandos de encerramento previstos; isso não comprova o estado físico das saídas.

## English

### Build a lab test

1. Create the board, connections and test in simulation mode. Enable communication. For one bus, specify the allowed adapters and limits. For multiple buses, define up to eight named channels in the structured editor.
2. Add a communication step and choose raw bytes, a component or a UART protocol. Set the channel, part, address, action and quantity. Choose the unit and acceptance limits for the actual board. The [examples](../examples/Laboratorio) illustrate the workflow.
3. For BME280, BMP280, INA219, MPU6050 and SSD1306, review the configuration before measuring. Enter the actual shunt and LSB for INA219 and select the MPU6050 range. Check the OLED visually even if the bus returns an ACK. Initialization and measurement may write settings.
4. For UART, choose AT, fixed-length or delimited responses, or Modbus RTU functions 1, 2, 3, 4, 5, 6, 15 or 16. Modbus checks the CRC, address, function, exceptions and write echo. RS-485 needs a suitable transceiver and a timing check.
5. Enter the variable name, simulated value and validity of the example response. An invalid response fails the test even when its value falls within limits.
6. To replay a capture, import a JSON trace and choose a fault and an index. **The capture is stored in the project and the exported package.** Remove sensitive content before importing. Replay uses virtual time and never opens an adapter. A timeout, corruption, truncation or disconnection can intentionally fail the test. Clear the capture explicitly to stop replay.
7. Validate and simulate. Review readings, units and plots before exporting for the target platform. In BPCB, match each channel to its adapter and check the wiring. Simulation alone cannot qualify the board.

### Compatibility and limits

Keep the original project before using an older editor. Lab and multichannel data require at least project schema 2 and BPCB 0.15. [Maps and frames](WORKBENCH.md#english) require schema 3 and BPCB 0.16. Simple older packages can require as little as BPCB 0.11. Raw transfers require 0.14. The package uses schema 1 and API 2. Linux and Windows use different executors.

The executor validates operations before transfer, caches a private copy for loops and checks responses and execution limits every time. A failure stops the sequence and attempts the configured shutdown actions. Confirm the physical state of the outputs separately.

## Español

### Crear una prueba de laboratorio

1. Registra la placa, las conexiones y la prueba en simulación. Activa la comunicación. Para un bus, indica los adaptadores y los límites permitidos. Para varios buses, define hasta ocho canales con nombre en el editor estructurado.
2. Añade un paso de comunicación y elige bytes sin procesar, un componente o un protocolo UART. Indica el canal, el componente, la dirección, la acción y la magnitud. Usa la unidad y los límites de aceptación de la placa real. Los [ejemplos](../examples/Laboratorio) ilustran el procedimiento.
3. Para BME280, BMP280, INA219, MPU6050 y SSD1306, revisa la configuración antes de medir. Introduce la resistencia de derivación real y el LSB del INA219 y elige el rango del MPU6050. Comprueba la pantalla OLED visualmente aunque el bus devuelva ACK. La inicialización y la medición pueden escribir ajustes.
4. Para UART, elige AT, respuesta fija o delimitada, o Modbus RTU con las funciones 1, 2, 3, 4, 5, 6, 15 o 16. Modbus comprueba el CRC, la dirección, la función, las excepciones y el eco de escritura. RS-485 requiere un transceptor adecuado y la verificación de los tiempos.
5. Indica el nombre de la variable, el valor simulado y la validez de la respuesta de ejemplo. Una respuesta no válida hace fallar la prueba aunque el valor esté dentro de los límites.
6. Para reproducir una captura, importa una traza JSON y selecciona el fallo y su índice. **La captura queda en el proyecto y en el paquete exportado.** Elimina los datos privados antes de importar. La reproducción usa tiempo virtual y nunca abre un adaptador. Se puede provocar un fallo por tiempo agotado, corrupción, datos incompletos o desconexión. Borra la captura para detener la reproducción.
7. Valida y simula. Revisa las lecturas, las unidades y los gráficos antes de exportar para la plataforma de destino. En BPCB, asigna cada canal a su adaptador y comprueba las conexiones. La simulación por sí sola no certifica la placa.

### Compatibilidad y límites

Conserva el proyecto original antes de usar versiones anteriores. Los datos del laboratorio y los canales múltiples requieren el esquema 2 o superior y BPCB 0.15. Los [mapas y tramas](WORKBENCH.md#español) requieren el esquema 3 y BPCB 0.16. Los paquetes antiguos sencillos pueden requerir solo BPCB 0.11. Las transferencias de bytes requieren 0.14. El paquete usa el esquema 1 y la API 2. Linux y Windows utilizan ejecutores distintos.

El ejecutor valida las operaciones antes de transferir datos, guarda una copia privada para los bucles y comprueba las respuestas y los límites en cada ejecución. Si hay un fallo, detiene la secuencia e intenta ejecutar las acciones de cierre indicadas. Comprueba por separado el estado físico de las salidas.
