# Mix-R Verb — Windows VST3 source project

JUCE/C++ source for a Windows x64 stereo convolution reverb plugin.

## Sta je ukljuceno
- Tamno-plavi/cyan interfejs sa pet kontrola: MIX, DECAY, PRE-DELAY, DAMPING i OUTPUT.
- Radijalni prikaz cestica koji reaguje na nivo levog i desnog ulaza.
- Ucitavanje IR audio fajla, naziv fajla, prikaz talasnog oblika i CLEAR kontrola.
- Konvolucioni wet signal, predelay, dodatni feedback rep, damping, mix i output.

## Vazno: status
Ovo je izvorni projekat, **nije vec kompajliran niti testiran VST3**. DSP je razvojna prva verzija. Posebno treba proveriti ponasanje DECAY kontrole, ucitavanje/brisanje IR-a, bezbednost pristupa iz audio i GUI niti, cuvanje IR-a i ponasanje u Studio One 8. Ne koristiti kao zavrsni/mastering alat dok se ne testira.

## Potrebno na Windows 10/11 x64
1. Visual Studio 2022 sa workload-om **Desktop development with C++**.
2. CMake 3.22 ili noviji.
3. JUCE 8 (JUCE source paket).

## Kompajliranje
1. Raspakuj JUCE, na primer u `C:\JUCE`.
2. Proveri da postoji `C:\JUCE\extras\Build\CMake\JUCEConfig.cmake`.
3. Pokreni `BUILD-WINDOWS.bat` dvoklikom.
4. Ako je JUCE na drugoj lokaciji, pre pokretanja podesi promenljivu `JUCE_DIR` na folder koji sadrzi `JUCEConfig.cmake` (folder `extras\Build\CMake`).
5. Skripta kompajlira Release VST3 i kopira paket u korisnicki VST3 folder:
   `%LOCALAPPDATA%\Programs\Common\VST3`.
6. Zatvori i ponovo pokreni Studio One 8, pa proveri Plug-in Manager.

Skripta ne preuzima niti instalira JUCE, CMake ili Visual Studio. Te komponente moraju biti instalirane pre pokretanja.

## Rucne CMake komande (alternativa)
```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DJUCE_DIR="C:\JUCE\extras\Build\CMake"
cmake --build build --config Release --target MixRVerb_VST3
```

## Izlaz
Ocekivana putanja nakon uspesnog build-a:
`build\MixRVerb_artefacts\Release\VST3\Mix-R Verb.vst3`
