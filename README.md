# Dragon Tune
Protótipo experimental de correção de afinação vocal VST3 mono para FL Studio. Controles de intensidade, velocidade, tonalidade e escala. Interface genérica JUCE. Algoritmo de autocorrelação e atraso variável; pode produzir artefatos. Não equivale ao Auto-Tune comercial.

## Compilar
No Windows, instale Visual Studio 2022 com desenvolvimento para desktop C++, CMake e Git. Na pasta do projeto:

```powershell
git clone --branch 8.0.6 --depth 1 https://github.com/juce-framework/JUCE.git JUCE
cmake -S . -B build -A x64
cmake --build build --config Release
```

Copie a pasta DragonTune.vst3 de build/DragonTune_artefacts/Release/VST3 para C:\Program Files\Common Files\VST3. No FL Studio, abra o Plugin Manager e procure plugins instalados.

Também é possível baixar o artefato DragonTune-VST3 na aba Actions após uma compilação bem-sucedida. Código ainda não validado por compilação ou teste de áudio. Verifique a licença do JUCE antes de distribuir.
