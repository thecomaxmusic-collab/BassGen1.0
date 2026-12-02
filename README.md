# BassGen1.0
bass midi generation vst
BassGen VST3 / AU — сборка (macOS)

1) Установи Xcode Command Line Tools:   xcode-select --install
2) Установи CMake:                       brew install cmake
3) В папке проекта:
     cmake -B build -DCMAKE_BUILD_TYPE=Release
     cmake --build build --config Release
   (первый запуск скачивает JUCE, нужен интернет)
4) Плагин скопируется в ~/Library/Audio/Plug-Ins/VST3/BassGen.vst3
5) Live → Settings → Plug-ins → включи «Use VST3 System Folders» → Rescan.
   Если Live плагин не видит:
     codesign --force --deep -s - ~/Library/Audio/Plug-Ins/VST3/BassGen.vst3
