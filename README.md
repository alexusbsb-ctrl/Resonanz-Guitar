# Resonanz-Guitar

Instrumento VST3 de guitarra elétrica baseado em **Physical Modeling Synthesis** (guia de onda digital / Karplus-Strong estendido), feito com JUCE 8 + CMake.

## Modelo físico
- Excitação por ruído filtrado com filtro pente de **posição da palheta**
- Linha de atraso fracionária (corda) com filtro de perda (**amortecimento**) e allpass de **dispersão** (rigidez da corda)
- Filtro pente de **posição do captador**
- Ressonância de **corpo**, saturação de amplificador (**drive**), **tom** e reverb (**room**)
- 8 vozes polifônicas, pitch bend ±2 semitons

## Compilar no GitHub (Windows)
1. Crie um repositório e envie o conteúdo desta pasta.
2. O workflow `.github/workflows/build-windows.yml` roda automaticamente (ou em *Actions → Run workflow*).
3. Baixe o artefato **Resonanz-Guitar-VST3-Windows** e copie `Resonanz-Guitar.vst3` para `C:\Program Files\Common Files\VST3`.

## Compilar localmente
```
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```
