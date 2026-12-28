# BPCB Studio 0.6.5 · Primeira simulação

[Compilação no Linux](README.md#compilar-no-linux) · [English](#english) · [Español](#español)

## Português brasileiro

1. Na raiz do projeto, abra `./trabalho/build/bpcb_studio`.
2. Carregue [UART_Quadro.bpcb](examples/Laboratorio/UART_Quadro.bpcb).
   Mantenha a simulação selecionada e deixe o adaptador desconectado.
3. Clique em **Simular teste**. O quadro de exemplo contém a temperatura de **25 °C**,
   a tensão de **3,3 V** e o estado **1**. A etapa usa o campo `temperature`.
4. Selecione o teste e clique em **Depurar** para acompanhar as variáveis.
   Se alterou os dados do exemplo, reabra o original sem gravar as alterações.

Para repetir a leitura no [BPCB](https://github.com/IcaroRamosDM/BPCB), use
o [formato JSON](examples/Laboratorio/UART_Quadro.formato.json) e os bytes
`AA 55 C4 09 E4 0C 01 BD`. Veja o [guia do depurador](docs/WORKBENCH.md).

## English

Follow the [Linux build instructions](README.md) and run `./trabalho/build/bpcb_studio`.
Select English in the language menu. Open [UART_Quadro.bpcb](examples/Laboratorio/UART_Quadro.bpcb) in simulation mode.
Leave the adapter disconnected. Select **Simulate test** to simulate the sample and
**Debug** to inspect variables. Expect **25 °C** in `temperature`. The frame
also contains **3.3 V** and status **1**. Reopen the original to discard edits.

## Español

Sigue las [instrucciones para Linux](README.md) y abre `./trabalho/build/bpcb_studio`.
Elige español en el menú de idiomas. Carga [UART_Quadro.bpcb](examples/Laboratorio/UART_Quadro.bpcb) en modo de simulación.
Deja el adaptador desconectado. Pulsa **Simular prueba** y luego **Depurar** para ver las
variables. Espera **25 °C** en `temperature`. La trama también contiene **3,3 V**
y estado **1**. Abre de nuevo el original para descartar los cambios.
