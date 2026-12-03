# Resonanz-Violão (VST3 · Windows)

Instrumento virtual de violão de cordas de aço com **Physical Modeling Synthesis**
(guia de onda digital / Karplus-Strong estendido + banco modal de ressonâncias do corpo).

## Modelos e presets
**Taylor** (brilhante, articulado): 814ce Studio, Sparkle Strum, Fingerstyle Íntimo, Baby Parlor, Hall Shimmer
**Martin** (grave profundo, quente): D-28 Dreadnought, HD-28 Bluegrass, 000-18 Vintage, OM Fingerpicker, Deep Ballad

> Sons inspirados no caráter tonal desses violões; Taylor e Martin são marcas de seus respectivos donos.

## Síntese
- 2 polarizações de corda por nota (leve desafinação = chorus natural)
- Atraso fracionário por allpass (afinação precisa), allpass de dispersão (rigidez do aço)
- Filtro de perda ajustável (brilho) e T60 dependente da nota (sustain)
- Excitação por ruído filtrado (ataque da palheta) + filtro pente (posição da palheta)
- Corpo: 6 ressonâncias modais por modelo (ar, tampo, fundo, brilho), escaláveis (tamanho)
- Ambiência (reverb) e saturação suave na saída

## Compilar no GitHub
1. Crie um repositório e envie o conteúdo deste zip (incluindo a pasta `.github`).
2. A Action **Build Windows VST3** roda automaticamente (ou em *Actions → Run workflow*).
3. Baixe o artefato `Resonanz-Violao-VST3-Windows` e copie `Resonanz-Violao.vst3` para
   `C:\Program Files\Common Files\VST3\`.

## Compilar localmente (Windows)
Abra um terminal de desenvolvedor do Visual Studio (x64), com CMake e Ninja disponíveis:
```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```
Requer CMake 3.22+, Ninja e Visual Studio 2022 com o workload **Desenvolvimento para desktop com C++**. O JUCE é baixado automaticamente.
