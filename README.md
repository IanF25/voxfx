# VoxFX — rack de efectos de voz

Plugin de efectos para voz con interfaz propia. Funciona como **programa independiente** (no necesitás Ableton ni ningún DAW) y también como plugin **VST3** y **AU** (Mac).

## ⬇️ Descargar (ya compilado)

**[Bajá la última versión acá](https://github.com/IanF25/voxfx/releases/latest)**: `VoxFX-mac.zip` (Apple Silicon e Intel) o `VoxFX-windows.zip`. No hace falta compilar nada.

**Efectos:** ganancia, noise gate, low cut, de-esser, compresor, autotune (con tonalidad y velocidad), pitch ±12 semitonos, formantes, robot, drive, radio/teléfono, chorus, doblador de voz, delay y reverb. Incluye 18 presets de fábrica y podés guardar los tuyos.

---

## Compilar en Mac

Todo se hace desde la app **Terminal**.

### 1. Herramientas (solo la primera vez)

```bash
xcode-select --install
```
Instala el compilador de Apple. Si dice que ya está instalado, seguí.

```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```
Instala Homebrew. Si ya lo tenés, salteá este paso. Al terminar, Homebrew muestra un par de comandos (`echo ... >> ~/.zprofile` y `eval ...`): copialos y correlos.

```bash
brew install cmake
```

### 2. Bajar el proyecto

```bash
git clone https://github.com/IanF25/voxfx.git
cd voxfx
```

### 3. Compilar

La primera vez tarda 5–10 minutos porque descarga JUCE automáticamente.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j8
```

> Para que funcione tanto en Macs Apple Silicon como Intel, agregá `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"` al primer comando (tarda el doble).

### 4. Instalar y abrir

```bash
cp -R build/VoxFX_artefacts/Release/VST3/VoxFX.vst3 ~/Library/Audio/Plug-Ins/VST3/
cp -R build/VoxFX_artefacts/Release/AU/VoxFX.component ~/Library/Audio/Plug-Ins/Components/
cp -R build/VoxFX_artefacts/Release/Standalone/VoxFX.app /Applications/
open /Applications/VoxFX.app
```

La primera vez macOS pide permiso para usar el micrófono: tocá **Permitir**.

### 5. Actualizar a una versión nueva

```bash
cd voxfx
git pull
cmake --build build --config Release -j8
```
Y repetí el paso 4.

---

## Usar el programa

1. Abrí **VoxFX**. Arriba a la izquierda está el botón **Options** → *Audio/MIDI Settings*: elegí tu micrófono como entrada y tus auriculares como salida.
2. **Usá auriculares**: con parlantes el micrófono capta la salida y se acopla.
3. Elegí un preset en **PRESET** o mové las perillas a mano.
   - Doble clic en una perilla la vuelve a su valor por defecto.
   - **GUARDAR** guarda tu configuración como preset propio (quedan en `Documentos/VoxFX/Presets`).
   - **MIC** apaga/prende el micrófono; **BYPASS** compara con la voz original.
4. **MOTOR**: *Alta calidad* suena mejor y permite cambiar formantes (≈40 ms de latencia); *Baja latencia* responde más rápido.

---

## Problemas comunes (Mac)

| Problema | Solución |
|---|---|
| "No se puede abrir porque es de un desarrollador no identificado" (solo si lo bajaste ya compilado) | `xattr -cr /Applications/VoxFX.app` |
| No entra sonido del micrófono | Ajustes del Sistema → Privacidad y seguridad → Micrófono → activar VoxFX |
| El DAW no ve el plugin AU | `killall -9 AudioComponentRegistrar` y reabrí el DAW |
| `cmake: command not found` | Volvé a correr los comandos que mostró Homebrew al instalarse, o cerrá y abrí la Terminal |
| Error al compilar | Copiá el texto del error y pasalo para corregirlo |

---

## Bajarlo ya compilado (sin compilar)

Cada vez que se sube un cambio, GitHub compila solo para Mac y Windows:

1. Entrá a la pestaña **Actions** del repo.
2. Abrí la última ejecución con tilde verde.
3. Abajo, en **Artifacts**, bajá `VoxFX-mac` o `VoxFX-windows`.
4. En Mac, seguí `LEEME-MAC.txt` que viene dentro del zip.

---

## Compilar en Windows

Necesitás **Visual Studio 2022** (o Build Tools) con "Desarrollo para el escritorio con C++", **CMake** y **Git**.

```powershell
git clone https://github.com/IanF25/voxfx.git
cd voxfx
cmake -B build
cmake --build build --config Release
```

El programa queda en `build\VoxFX_artefacts\Release\Standalone\VoxFX.exe` y el plugin en `build\VoxFX_artefacts\Release\VST3\VoxFX.vst3` (copialo a `C:\Program Files\Common Files\VST3\` para usarlo en un DAW).
