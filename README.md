# Clarity by Halcyon

Spletna stran izdelka **Clarity**, razširitve brskalnika podjetja **Halcyon**, ki na YouTubu zamegli AI slop posnetke. Projektna naloga pri predmetu Uvod v umetno inteligenco.

**Spletna stran:** https://slogin144.github.io/clarity-halcyon/

## Vsebina

```
index.html, styles.css, script.js   spletna stran
images/, fonts/                     slike in pisave
demo/clarity.html                   C++ demo, preveden v WebAssembly
demo/shell.html                     predloga strani za Emscripten
program/clarity.cpp                 izvorna koda demo programa (raylib)
program/resources/                  pisave za program
```

## Prevajanje programa

Windows (MSYS2 UCRT64 z raylib), v mapi `program`:

```
g++ -O2 -std=c++17 clarity.cpp -o clarity.exe -static-libgcc -static-libstdc++ -lraylib -lglfw3 -lopengl32 -lgdi32 -lwinmm
```

Splet (Emscripten + raylib za splet), v mapi `program`:

```
em++ clarity.cpp -o ../demo/clarity.html -I<raylib>/include <raylib>/lib/libraylib.a -DPLATFORM_WEB -s USE_GLFW=3 -s ASYNCIFY -s TOTAL_MEMORY=67108864 -s ALLOW_MEMORY_GROWTH=1 -Os -s SINGLE_FILE=1 --embed-file resources --shell-file ../demo/shell.html
```
