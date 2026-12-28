# BPCB Studio

[![Checks](https://github.com/IcaroRamosDM/BPCB-Studio/actions/workflows/checks.yml/badge.svg)](https://github.com/IcaroRamosDM/BPCB-Studio/actions/workflows/checks.yml)

Editor de projetos de testes para PCBs. Produz arquivos `.bancada` que são instalados e executados pelo [BPCB](https://github.com/IcaroRamosDM/BPCB).

Na versão 0.7.0, escolha **Português (BR)**, **English** ou **Español** no seletor **Idioma**, no alto da janela. A escolha vale para os formulários, os avisos, o depurador e o manual em PDF. O Studio lembra a escolha ao reabrir. Títulos, notas, identificadores e fórmulas de um projeto existente permanecem como o autor os escreveu.

[Primeira simulação](HOW_TO_USE.md) · [English](#english) · [Español](#español) · [Direitos e contato](LICENSE.txt)

Ao comparar bytes, o programa informa resultado inconclusivo se os dados esperados, os recebidos ou a máscara contiverem um caractere nulo no meio do texto. Confira o campo completo antes de repetir a simulação.

As margens de tolerância incluem os valores exatamente sobre o limite. O programa preserva a diferença entre leituras de sinais opostos mesmo quando uma delas é muito pequena diante da outra.

## Criar e conferir o divisor resistivo

Escolha o idioma antes de clicar em **Abrir exemplo**. Depois clique em **Salvar**. Escolha uma pasta para o projeto `.bpcb`. Em **Testes e etapas**, selecione **Resistência por divisor** e clique em **Simular teste**. A entrada de 5 V e a leitura central de 2,5 V devem resultar em **1.000 Ω**.

![BPCB Studio com o exemplo do divisor aberto e as instruções de simulação](docs/divisor.png)

**Editar notas** permite registrar a preparação e as conexões. **Exportar .bancada** cria o pacote para abrir no BPCB. Guarde também o `.bpcb` para continuar editando.

## Compilar no Linux

Requer Python 3.12+, CMake 3.20+, compiladores C17/C++17 e as bibliotecas de
desenvolvimento listadas no instalador. Em Debian/Ubuntu, revise e execute:

```sh
bash scripts/instalar-dependencias.sh
bash scripts/compilar.sh
./trabalho/build/bpcb_studio
```

O primeiro build baixa FLTK 1.4.5 de sua publicação oficial e confere SHA-256.
Dependências e builds ficam em pastas locais ignoradas pelo Git. Para uso offline,
coloque `fltk-1.4.5-source.tar.gz` oficial em `dependencias/downloads/` antes do build.

Para usar uma instalação FLTK 1.4 existente:

```sh
cmake -S . -B trabalho/build -DFLTK_DIR=/caminho/share/fltk -DCMAKE_BUILD_TYPE=Debug
cmake --build trabalho/build -j2
ctest --test-dir trabalho/build --output-on-failure -j1
```

## Montar uma sequência

Abra um projeto em `examples/`, confira as entradas e as unidades e rode a simulação. O depurador mostra as variáveis antes de cada etapa. Para repetir a simulação no BPCB, exporte o pacote e instale-o no executor.

[Etapas de comunicação](docs/COMUNICACAO.md) · [Exemplos do laboratório](docs/LABORATORIO.md) · [Depurador de sequências](docs/WORKBENCH.md)

## English

In 0.7.0, select **English** from **Idioma** in the upper right. The setting applies to forms, diagnostics, the debugger and PDF manuals. Studio remembers it on restart. Existing project titles, notes, identifiers and formulas stay as written.

On Debian or Ubuntu, review the dependencies in `scripts/instalar-dependencias.sh` before running `bash scripts/instalar-dependencias.sh` and `bash scripts/compilar.sh` from the project root. The build script verifies the FLTK download, compiles the application and runs the offline tests.

BPCB Studio is an editor and simulator for electronic board tests. Keep your editable `.bpcb` file and export a `.bancada` package for [BPCB](https://github.com/IcaroRamosDM/BPCB).

Run `./trabalho/build/bpcb_studio`. Choose English in the language selector, click **Open example** and **Save** the project. Select the resistor divider test and click **Simulate test**. With a 5 V input and a 2.5 V midpoint, the expected result is **1,000 Ω**. **Debug** lets you inspect each step. See the [UART example](HOW_TO_USE.md#english) to try a different sequence.

![English editor with the four steps of the resistor divider test](docs/divider-en.png)

An embedded NUL in the expected bytes, received bytes or mask makes the comparison inconclusive. Review the complete fields before retrying. Values exactly on the tolerance boundary are accepted.

[Communication](docs/COMUNICACAO.md#english) · [Lab](docs/LABORATORIO.md#english) · [Debugger](docs/WORKBENCH.md#english) · [Rights and permissions](LICENSE.txt)

## Español

En la versión 0.7.0, elige **Español** en **Idioma**, arriba a la derecha. Los formularios, los avisos, el depurador y el manual en PDF usan esta opción. Studio recuerda la selección al volver a abrirse. Se conservan los títulos, las notas, los identificadores y las fórmulas de proyectos existentes.

En Debian o Ubuntu, revisa las dependencias en `scripts/instalar-dependencias.sh`. Desde la raíz del proyecto, ejecuta `bash scripts/instalar-dependencias.sh` y después `bash scripts/compilar.sh`. El proceso verifica la descarga de FLTK, compila el programa y ejecuta las pruebas sin hardware.

BPCB Studio permite editar y simular pruebas de placas electrónicas. Conserva el proyecto editable `.bpcb` y exporta un paquete `.bancada` para [BPCB](https://github.com/IcaroRamosDM/BPCB).

Abre `./trabalho/build/bpcb_studio`. Selecciona español en el menú de idiomas, pulsa **Abrir ejemplo** y **Guardar**. Elige la prueba del divisor y pulsa **Simular prueba**. Con 5 V de entrada y 2,5 V en el punto central, el resultado esperado es **1.000 Ω**. **Depurar** permite examinar cada paso. Prueba también el [ejemplo UART](HOW_TO_USE.md#español).

![Editor en español con los cuatro pasos de la prueba del divisor](docs/divisor-es.png)

Un carácter NUL interno en los bytes esperados, recibidos o en la máscara deja la comparación sin conclusión. Revisa los campos completos antes de repetir la prueba. Se aceptan valores que coincidan exactamente con el límite de tolerancia.

[Comunicación](docs/COMUNICACAO.md#español) · [Laboratorio](docs/LABORATORIO.md#español) · [Depurador](docs/WORKBENCH.md#español) · [Derechos y permisos](LICENSE.txt)

## Autor

**Icaro Ramos Rodrigues dos Santos**<br>
Engenheiro Eletrônico

Embedded Systems | Firmware | C | C++ | Python | Dart | Assembly | Hardware Design | PCB Design | STM32 | ARM Cortex-M | Linux | Windows | RISC-V | Verilog | SystemVerilog | UVM | Design Verification | Instrumentation | Signal Processing | Qt | FLTK

GitHub: [IcaroRamosDM](https://github.com/IcaroRamosDM)<br>
LinkedIn: [icaro-ramos-r](https://www.linkedin.com/in/icaro-ramos-r/)<br>
[icaroelt@gmail.com](mailto:icaroelt@gmail.com)
