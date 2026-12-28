# Comunicação · BPCB Studio 0.7.0

[Português brasileiro](../HOW_TO_USE.md) · [English](#english) · [Español](#español)

Este guia cobre os recursos introduzidos na versão 0.4.0.
Para experimentar sem equipamento, siga o [exemplo de simulação](../HOW_TO_USE.md).

O Studio continua separado do BPCB. Ele edita projetos `.bpcb`, simula e exporta
`.bancada`; o BPCB escolhe o adaptador e executa na placa. O botão **Simular** e o
CLI `simulate-samples` não acessam USB/I²C/SPI/UART/JTAG.

## Criar um teste

1. No cadastro do teste, ative **Usar comunicação selecionável?**.
2. Escolha I²C, SPI, UART ou JTAG; um barramento por teste. Indique os adaptadores
   permitidos, a faixa de clock, o máximo de bytes e de timeout. Não há porta salva
   nem consentimento persistente no projeto. Para usar CH347, configure seu modo
   físico e selecione a interface correspondente no BPCB.
3. Adicione a ação **Transferência I²C / SPI / UART / JTAG**. Configure o barramento
   igual ao teste, dados hex/ASCII, leitura exata, comparação/máscara opcional e
   uma resposta simulada do mesmo comprimento. UART pode acrescentar LF/CR/CRLF
   à escrita. SPI lê o mesmo comprimento que escreve; informe esse tamanho.
4. Em JTAG configure IR/DR/reset/idle, bits, ciclos e prefixo IR opcional antes de DR.
   Reset/Idle não recebem dados; o campo de leitura fica em zero. IR/DR têm leitura
   `ceil(bits/8)` e bits altos de escrita não usados em zero. A sessão é mantida
   durante o teste, preservando a instrução IR entre etapas.
5. A variável recebe quantidade de bytes ou inteiro u8/u16/u32, big/little endian;
   s16 é aceito em ambos os endians. A evidência guarda todos os bytes, máscara,
   configuração efetiva e origem. Resposta diferente é registrada e para o teste.
6. Valide e simule antes de exportar. Até 64 blocos de comunicação e 512 etapas por
   teste; os limites globais de fluxo, tempo e repetições continuam valendo.

Os blocos usam leitura **exata** para testes determinísticos. Para respostas com
comprimento variável, explore o protocolo primeiro no terminal UART do BPCB e
adapte o teste ao enquadramento real. O Studio não adivinha respostas AT nem o
transporte de um módulo por ser “Bluetooth”, “Wi-Fi” ou “IoT”.

## Dispositivos I²C e sinais existentes

TCA9534A, MCP4728, ADS7924 e registradores genéricos podem usar o transporte
**Adaptador I²C escolhido no BPCB**. Cada teste que os acessa deve habilitar I²C
selecionável e publicar limites suficientes (por exemplo, MCP4728 lê 24 bytes).
Não misture o transporte legado com o selecionável no mesmo teste. Diagnósticos
individuais gerados para esses dispositivos também publicam o contrato I²C.

Os transportes antigos continuam disponíveis. CH341 legado usa 20 kHz e passa
pela sessão comum, rejeitando múltiplos dispositivos e mantendo sua identidade.
Linux I²C requer `/dev/i2c-N` exato e um dispositivo de caracteres, sem links.

Os comandos de encerramento dos sinais cadastrados continuam sendo tentados na
ordem definida. Um bloco de bytes arbitrários não define um comando inverso ou
comprova descarga: cadastre controle por sinais e encerramento conforme a placa.
Cancelamento/falha não garante estado elétrico; não há reconexão automática.

## Exportação e compatibilidade

Os novos projetos publicam no manifesto `communication` por teste, com API 1,
barramento, adaptadores, limites e operações. BPCB 0.14.0 ou posterior é necessário.
O BPCB e o executor validam o contrato antes de transmitir. O executor mantém uma
sessão no adaptador selecionado e informa sua identidade efetiva ao BPCB.

Projetos antigos sem estes recursos conservam `min_app: 0.11.0`. Os pacotes continuam
específicos da plataforma: exporte no Studio Windows para BPCB Windows; exporte no
Studio Linux para BPCB Linux. O executor e suas DLLs não podem ser separados.

A cópia de comunicação em `vendor/bpcb/communication/` é independente, com hashes
em `COMMUNICATION-SNAPSHOT.json`; não usa links para a pasta de fontes do BPCB.

## Exemplos

Em `examples/Comunicacao/` há quatro projetos editáveis, inicialmente em simulação:

- `I2C.bpcb`: consulta chip ID do BME280 em 0x76; não inicializa nem compensa o sensor.
- `SPI.bpcb`: sequência ilustrativa de loopback A5 5A, a adaptar à montagem real.
- `UART.bpcb`: AT + CRLF e exemplo OK + CRLF, sem eco, para estudo de ESP-AT/Bluetooth.
- `JTAG.bpcb`: leitura bruta DR de 32 bits após reset TAP, resposta apenas ilustrativa.

Valide, simule, exporte e instale um desses exemplos em dados isolados. Para hardware,
edite conscientemente o modo do teste, as ligações, limites e respostas; no BPCB,
selecione o adaptador e confira as conexões. Nenhum desses exemplos aprova uma PCB.

O BPCB 0.14 também oferece mapas de TCA9534A, ADS7924, BME/BMP280, MPU-6050, INA219,
MCP4728 e comandos SSD1306, além de terminal UART e JTAG/OpenOCD para STM32/ESP32/FPGA.
OpenOCD é uma ferramenta externa opcional, escolhida e revisada pelo operador.

## English

### Simulate one bus

1. Open a test, enable **Allow adapter selection?** and choose I²C, SPI, UART or JTAG. Declare adapters, clock range, byte limit and timeout. Studio saves neither a port nor permission to use one. Select the matching physical mode on a CH347 and the corresponding interface in BPCB.
2. Add **I²C / SPI / UART / JTAG transfer**. Select the same bus. Enter hexadecimal or ASCII data, exact read length, optional expected bytes and mask, and a simulated reply of that length. UART can append LF, CR or CRLF. For SPI the read and write lengths must match.
3. For JTAG, choose IR, DR, reset or idle. Set the bit count, cycles and optional IR prefix before DR. Reset and idle read zero bytes. IR and DR read `ceil(bits/8)` bytes. Clear unused high write bits. The session preserves the IR between steps.
4. Store the byte count or a decoded integer in a variable. Use u8, u16, u32 or s16, with the correct byte order for multibyte values. Evidence includes the bytes, mask, settings and source. A mismatch stops the test.
5. Validate and simulate before export. Each test accepts up to 64 communication blocks and 512 steps, subject to the sequence time and repetition limits. Neither **Simulate test** nor `simulate-samples` accesses hardware.

For variable-length replies, inspect the framing in BPCB's UART terminal first or use a [lab protocol](LABORATORIO.md#english). In [the communication examples](../examples/Comunicacao), I²C reads the BME280 chip ID at 0x76, SPI illustrates an A5 5A loopback, UART shows AT and OK with CRLF and no echo, and JTAG reads 32 DR bits after TAP reset. All start in simulation.

### Devices and export

For TCA9534A, MCP4728, ADS7924 and generic registers, select the I²C adapter in BPCB and declare sufficient limits for every test. MCP4728 reads 24 bytes. Keep legacy and selectable transports in separate tests. Legacy CH341 uses 20 kHz and rejects multiple devices. Linux I²C expects an exact character device path such as `/dev/i2c-1` without a symlink.

Configure the shutdown signals in the required order. Arbitrary bytes do not define an inverse command. A cancellation or failure does not guarantee the electrical state. There is no automatic reconnection.

Raw transfers require BPCB 0.14 or later. The per-test `communication` entry uses API 1 and declares adapters, limits and operations. BPCB and the executor validate the settings before transmitting. Keep the executor with its libraries and export on the destination platform. See [the first simulation](../HOW_TO_USE.md#english) for an offline walkthrough.

## Español

### Simular un bus

1. Abre una prueba, activa **¿Permitir elegir el adaptador?** y elige I²C, SPI, UART o JTAG. Indica los adaptadores, el intervalo de reloj, el límite de bytes y el tiempo de espera. Studio no guarda el puerto ni la autorización para usarlo. Selecciona el modo físico adecuado en el CH347 y la interfaz correspondiente en BPCB.
2. Añade una transferencia I²C, SPI, UART o JTAG. Usa el mismo bus. Indica datos hexadecimales o ASCII, la longitud exacta de lectura, los bytes esperados y la máscara opcional, y una respuesta simulada de esa longitud. UART puede añadir LF, CR o CRLF. En SPI la lectura y la escritura deben tener la misma longitud.
3. Para JTAG, selecciona IR, DR, reinicio o reposo. Indica los bits, ciclos y el prefijo IR opcional antes de DR. El reinicio y el reposo leen cero bytes. IR y DR leen `ceil(bits/8)` bytes. Pon a cero los bits altos de escritura que no se utilicen. La sesión conserva la instrucción IR entre pasos.
4. Guarda la cantidad de bytes o un entero en una variable. Usa u8, u16, u32 o s16, con el orden correcto de bytes para valores multibyte. El registro incluye bytes, máscara, configuración y origen. Una discrepancia detiene la prueba.
5. Valida y simula antes de exportar. Cada prueba admite hasta 64 bloques de comunicación y 512 pasos, dentro de los límites de tiempo y repeticiones. **Simular prueba** y `simulate-samples` funcionan sin acceder al hardware.

Para respuestas de longitud variable, examina primero la trama en el terminal UART de BPCB o usa un [protocolo de laboratorio](LABORATORIO.md#español). En [los ejemplos de comunicación](../examples/Comunicacao), I²C lee el identificador del BME280 en 0x76, SPI ilustra un bucle de retorno A5 5A, UART muestra AT y OK con CRLF sin eco, y JTAG lee 32 bits DR tras reiniciar el TAP. Todos se abren en simulación.

### Dispositivos y exportación

Para TCA9534A, MCP4728, ADS7924 y registros genéricos, elige el adaptador I²C en BPCB y define límites suficientes en cada prueba. MCP4728 lee 24 bytes. Usa pruebas distintas para el transporte anterior y el seleccionable. El CH341 anterior usa 20 kHz y rechaza varios dispositivos simultáneos. I²C en Linux requiere la ruta exacta de un dispositivo de caracteres, por ejemplo `/dev/i2c-1`, sin enlaces simbólicos.

Configura las señales de cierre en el orden adecuado. Una transferencia arbitraria no define un comando inverso. Una cancelación o un fallo no garantizan el estado eléctrico. No hay reconexión automática.

Las transferencias de bytes requieren BPCB 0.14 o posterior. La entrada `communication` de cada prueba usa la API 1 y declara adaptadores, límites y operaciones. BPCB y el ejecutor validan la configuración antes de transmitir. Conserva el ejecutor con sus bibliotecas y exporta en la plataforma de destino. Consulta la [primera simulación](../HOW_TO_USE.md#español) para practicar sin equipo.
