# BPCB Studio 0.7.0

[Português brasileiro](#português-brasileiro) · [English](#english) · [Español](#español)

## Português brasileiro

### Primeira simulação

1. [Compile no Linux](README.md#compilar-no-linux) e abra `./trabalho/build/bpcb_studio`. Deixe a placa e o adaptador desconectados.
2. Em **Idioma**, no alto à direita, selecione **Português (BR)**. O Studio lembra a escolha. Selecione **Abrir exemplo** para criar o divisor no idioma atual.
3. Use **Salvar** para escolher onde guardar o projeto `.bpcb`. Em **Testes e etapas**, selecione **Resistência por divisor** e use **Simular teste**.
4. Confirme a preparação com **Continuar**. Informe `5` V na entrada e `2.5` V no centro. A resistência calculada deve ser **1.000 Ω**, dentro da tolerância de **±50 Ω**.
5. Use **Depurar** para ver a sequência antes da primeira etapa. Clique em **Avançar etapa** para executar só uma etapa. **Continuar** retoma até um ponto de parada ou até o fim.

### Salvar, exportar e recuperar

**Editar notas** registra ligações e instruções. **Aplicar** atualiza o rascunho. **Salvar** grava no disco. Em **Ferramentas**, **Manual em PDF** gera o documento no idioma atual. **Criar backup verificado** guarda o projeto com os documentos. **Conferir e restaurar backup** mostra as diferenças e restaura a cópia em uma pasta nova.

Use **Validar** antes de **Exportar .bancada**. Conserve o `.bpcb` editável. Abra o pacote no [BPCB](https://github.com/IcaroRamosDM/BPCB) da mesma plataforma. Mudar o idioma preserva os textos e valores que o autor salvou.

### Experimentar UART

Este projeto já foi gravado em português. Seus textos, inclusive os nomes das etapas, acompanham o arquivo em qualquer idioma.

Abra [UART_Quadro.bpcb](examples/Laboratorio/UART_Quadro.bpcb) em simulação. **Simular teste** decodifica `AA 55 C4 09 E4 0C 01 BD`. Espere **25 °C** na variável associada ao campo `temperature`. O quadro inclui **3,3 V** e estado **1**. Para repetir a leitura no BPCB, use o [formato JSON](examples/Laboratorio/UART_Quadro.formato.json). Consulte o [guia do depurador](docs/WORKBENCH.md).

No terminal, `./trabalho/build/studio_cli --lang pt-BR --help` mostra os comandos. A opção vale só para a execução atual.

## English

### First simulation

1. [Build on Linux](README.md#english) and run `./trabalho/build/bpcb_studio`. Leave the board and adapter disconnected.
2. Select **English** from **Idioma** at the top right. Studio remembers your choice. Select **Open example** to create the divider in this language.
3. Choose **Save** and pick a location for your `.bpcb` file. Under **Tests and steps**, select **Resistor divider** and choose **Simulate test**.
4. Select **Continue** to confirm the setup. Enter `5` V for the input and `2.5` V for the midpoint. Expect **1,000 Ω**, within the **±50 Ω** tolerance.
5. Select **Debug** to pause before the first step. **Step** executes one step. **Continue** runs to a breakpoint or the end.

### Save, export and recover

Use **Edit notes** for wiring instructions. **Apply** updates the draft. **Save** writes it to disk. Under **Tools**, choose **PDF manual** to generate a document in the current language. **Create verified backup** includes the project and documents. **Check and restore backup** previews differences and restores into a new folder.

Choose **Validate** before **Export .bancada**. Keep the editable `.bpcb` file. Install the package in [BPCB](https://github.com/IcaroRamosDM/BPCB) on the same platform. Changing languages preserves the text and values saved by the author.

### Try UART

This project was saved in Portuguese. Its content, including the names of the steps, remains in Portuguese in every language.

Open [UART_Quadro.bpcb](examples/Laboratorio/UART_Quadro.bpcb) in simulation mode. Choose **Simulate test** to decode `AA 55 C4 09 E4 0C 01 BD`. Expect **25 °C** in the variable linked to `temperature`. The frame also contains **3.3 V** and status **1**. Use the [JSON format](examples/Laboratorio/UART_Quadro.formato.json) to repeat the reading in BPCB. See the [debugger guide](docs/WORKBENCH.md#english).

Run `./trabalho/build/studio_cli --lang en --help` for terminal commands. The option affects only the current invocation.

## Español

### Primera simulación

1. [Compila en Linux](README.md#español) y abre `./trabalho/build/bpcb_studio`. Deja la placa y el adaptador desconectados.
2. Selecciona **Español** en **Idioma**, arriba a la derecha. Studio recuerda la selección. Pulsa **Abrir ejemplo** para crear el divisor en este idioma.
3. Pulsa **Guardar** y elige una ubicación para el archivo `.bpcb`. En **Pruebas y pasos**, selecciona **Resistencia por divisor** y pulsa **Simular prueba**.
4. Pulsa **Continuar** para confirmar la preparación. Introduce `5` V en la entrada y `2.5` V en el punto medio. El resultado debe ser **1.000 Ω**, dentro de la tolerancia de **±50 Ω**.
5. Pulsa **Depurar** para detenerte antes del primer paso. **Avanzar** ejecuta un paso. **Continuar** ejecuta hasta un punto de parada o hasta el final.

### Guardar, exportar y recuperar

Usa **Editar notas** para indicar las conexiones. **Aplicar** actualiza el borrador. **Guardar** lo escribe en disco. En **Herramientas**, **Manual en PDF** genera un documento en el idioma actual. **Crear copia verificada** incluye el proyecto y sus documentos. **Verificar y restaurar copia** muestra las diferencias y restaura en una carpeta nueva.

Pulsa **Validar** antes de **Exportar .bancada**. Conserva el `.bpcb` editable. Instala el paquete en [BPCB](https://github.com/IcaroRamosDM/BPCB) en la misma plataforma. Cambiar el idioma conserva los textos y valores guardados por el autor.

### Probar UART

Este proyecto se guardó en portugués. Su contenido, incluidos los nombres de los pasos, se conserva en portugués en todos los idiomas.

Abre [UART_Quadro.bpcb](examples/Laboratorio/UART_Quadro.bpcb) en simulación. **Simular prueba** decodifica `AA 55 C4 09 E4 0C 01 BD`. Espera **25 °C** en la variable asociada a `temperature`. La trama contiene además **3,3 V** y estado **1**. Usa el [formato JSON](examples/Laboratorio/UART_Quadro.formato.json) para repetir la lectura en BPCB. Consulta la [guía del depurador](docs/WORKBENCH.md#español).

Ejecuta `./trabalho/build/studio_cli --lang es --help` para ver los comandos. La opción solo afecta a la ejecución actual.
