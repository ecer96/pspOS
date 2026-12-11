# PSP OS

Launcher propio para la PSP. Reemplaza al XMB con una interfaz nueva: biblioteca
de juegos (PSP, ISO/CSO, PS1 y homebrew), música con radio por internet, fotos,
video MP4, cámara, Wi-Fi, conexión USB, temas y ajustes del sistema.

Está hecho en C con el PSPSDK (sceGu) e intraFont, y se probó en una PSP-1000
real con ARK-4. La interfaz sale en español o en inglés según el idioma de la PSP.

---

## Lo que necesitas

- Una PSP con **ARK-4** (sirve el ARK-4 Loader temporal, no hace falta que sea
  permanente).
  - Sin ARK-4 el launcher abre, pero no puede abrir ISO, CSO ni juegos de PS1,
    ni reproducir video, ni activar el modo USB.
- Una Memory Stick con espacio para tus juegos, música y fotos.
- Para la radio, la tienda y la red: Wi-Fi con una conexión guardada en los
  **Ajustes de red** del XMB.

---

## Instalación

### 1. Consigue los archivos

Necesitas dos archivos: `EBOOT.PBP` (el launcher) y `me.prx` (el módulo que usa
el Media Engine para el video).

- Descárgalos de la página **Releases** de este repositorio, o
- compílalos tú (ver [Compilar](#compilar)): quedan en `EBOOT.PBP` y
  `kmod/me.prx`.

### 2. Cópialos a la PSP

1. Conecta la PSP a la computadora desde el XMB: **Ajustes → Conexión USB**.
2. En la Memory Stick crea la carpeta `PSP/GAME/PSPOS/`.
3. Copia ahí `EBOOT.PBP` y `me.prx`:

   ```
   PSP/GAME/PSPOS/EBOOT.PBP
   PSP/GAME/PSPOS/me.prx
   ```

4. (Opcional) Copia los temas de la carpeta `themes/` de este repo a
   `PSP/PSPOS/THEMES/` (ver [Temas](#temas)).
5. Desconecta el USB.

### 3. Ábrelo

1. Carga ARK-4 (con el ARK-4 Loader, si no es permanente).
2. En el XMB entra a **Juego → Memory Stick** y abre **PSP OS**.

### 4. (Opcional) Que reemplace al XMB

ARK-4 tiene un **modo launcher**: en lugar de abrir el XMB abre otro programa.
Con esto la PSP arranca directo en PSP OS y, al salir de un juego, vuelves a PSP
OS y no al XMB.

1. Conecta la PSP por USB desde el XMB.
2. Entra a `PSP/SAVEDATA/ARK_01234/`.
3. Respalda el menú de ARK-4: renombra `VBOOT.PBP` a `VBOOT.PBP.ark`.
4. Copia el `EBOOT.PBP` de PSP OS ahí mismo con el nombre **`VBOOT.PBP`**, y
   copia también `me.prx` en esa carpeta:

   ```
   PSP/SAVEDATA/ARK_01234/VBOOT.PBP      (el EBOOT.PBP de PSP OS)
   PSP/SAVEDATA/ARK_01234/me.prx
   PSP/SAVEDATA/ARK_01234/VBOOT.PBP.ark  (el menú original de ARK-4)
   ```

5. Abre `PSP/SAVEDATA/ARK_01234/SETTINGS.TXT` y cambia la línea

   ```
   always, launcher, off
   ```

   por

   ```
   always, launcher, on
   ```

6. Desconecta el USB y carga ARK-4: abrirá PSP OS en lugar del XMB.

Cosas a saber en este modo:

- El XMB ya no se abre mientras ARK-4 esté cargado. Lo que solo se puede hacer
  en el XMB (por ejemplo **guardar una red Wi-Fi nueva**) hazlo antes, o
  reinicia la PSP.
- Si ARK-4 no es permanente, al apagar la PSP por completo y prenderla arranca el
  firmware normal con su XMB. Para volver a PSP OS carga ARK-4 otra vez.
  Si la suspendes en lugar de apagarla, al despertarla sigues en PSP OS.
- Para conectar el USB y copiar archivos: usa **Options → USB CONNECTION** dentro
  de PSP OS, o reinicia la PSP sin ARK-4 y usa el del XMB.
- **Para quitarlo:** pon `always, launcher, off` en `SETTINGS.TXT` y renombra
  `VBOOT.PBP.ark` otra vez a `VBOOT.PBP`.

---

## Dónde va cada cosa en la Memory Stick

| Qué | Carpeta |
| --- | --- |
| Juegos PSP, homebrew y PS1 en EBOOT | `PSP/GAME/` (también dentro de carpetas `CAT_` de Category Lite) |
| Juegos ISO y CSO | `ISO/` |
| Música (MP3) | `MUSIC/` (las listas `.m3u` también aquí) |
| Fotos (JPG, PNG, BMP) | `PICTURE/` |
| Fotos de la cámara | `PICTURE/CAMERA/` (las crea PSP OS) |
| Videos (MP4/M4V con video H.264 y audio AAC) | `VIDEO/` o `MP_ROOT/100MNV01/` |
| Temas | `PSP/PSPOS/THEMES/` |
| Estaciones de radio propias | `PSP/PSPOS/radio.txt` |
| Ajustes de PSP OS | `PSP/PSPOS/settings.txt` (lo crea solo) |

---

## Uso

En todas las pantallas:

- **△** abre **Options** (el menú de opciones).
- **○** regresa.
- La barra de arriba muestra tu saludo (*Hola, {apodo de la PSP}*), el Wi-Fi, la
  batería y la hora.
- La barra de abajo muestra qué hace cada botón en esa pantalla.

### Inicio

Arriba están las secciones: **Fotos, Música, Video, Juegos, Red, Navegador,
Tienda y Ajustes**. Abajo está el último juego que abriste (o el primero de la
biblioteca).

- **← →** elige una sección y **✕** la abre.
- **↓** baja al juego de abajo; **✕** lo abre; **↑** u **○** vuelven a las
  secciones.

### Juegos (biblioteca)

Junta los juegos de `PSP/GAME`, `ISO/` y las carpetas de Category Lite.

- **← → ↑ ↓** mueven la selección; **✕** abre el juego.
- **L / R** cambian el filtro: Todos, PSP, PS1 u Homebrew.
- **□** cambia entre lista y cuadrícula.

Los ISO, CSO y juegos de PS1 necesitan ARK-4 cargado.

### Música

Pestañas **Canciones, Álbumes, Listas y Radio** (**← →** para cambiar).

- **✕** reproduce. En Álbumes y Listas, **✕** abre el álbum o la lista y **○**
  regresa.
- **L / R** canción anterior / siguiente.
- La música sigue sonando mientras usas el resto del launcher.

**Radio por internet:** necesita Wi-Fi conectado (ver [Red](#red)). Trae varias
estaciones; **✕** reproduce o detiene. Para agregar las tuyas crea
`PSP/PSPOS/radio.txt` con una estación por línea:

```
# nombre = dirección
Mi estación = http://servidor:8000/stream.mp3
```

Solo funcionan transmisiones MP3 por `http://` (no `https://`).

### Fotos

- **← → ↑ ↓** recorren las miniaturas; **✕** abre la foto.
- Con la foto abierta:
  - **← →** o **L / R** pasan a la anterior o la siguiente.
  - **□** inicia o detiene la presentación.
  - **△** muestra los datos de la foto (archivo, fecha, tamaño, píxeles).
  - **✕** la pone como fondo de pantalla.
- En la cuadrícula, **□** abre la **cámara** (Go!Cam por el puerto USB de
  arriba): **✕** toma la foto y la guarda en `PICTURE/CAMERA/`.

### Video

Reproduce MP4 con video **H.264** y audio **AAC**, usando el Media Engine.
Necesita ARK-4 y el archivo `me.prx` junto al launcher.

- **✕** reproduce el video elegido.
- Durante el video:
  - **✕** o **START** pausan o continúan.
  - **← →** adelantan o regresan 10 segundos.
  - **L / R** adelantan o regresan 1 minuto.
  - **△** muestra u oculta los datos de rendimiento.
  - **○** sale.

Para que se vea fluido, convierte los videos a 480×272 (o menos) con perfil
H.264 *Main* o *Baseline*.

### Red

Pestañas **Cercanas** (redes que encuentra la PSP) y **Guardadas** (las
conexiones de los Ajustes de red del sistema). **L / R** para cambiar.

- **✕** conecta o desconecta la red elegida.
- **□** busca redes otra vez.
- A la derecha se ven la señal, la IP, la puerta de enlace, el canal y la MAC.

El interruptor WLAN de la PSP tiene que estar encendido. Para conectarte a una
red nueva, primero guárdala en el XMB (**Ajustes → Ajustes de red**); PSP OS usa
esas conexiones.

### Navegador

Abre **Tilefinch**, un navegador aparte. Instálalo en `PSP/GAME/TILEFINCH/`.

### Tienda

Abre **PSPStore** (<https://pspstore.baboonlabs.io/>), una tienda de homebrew que
descarga e instala apps, juegos, plugins y temas directo en la PSP.

1. Descarga PSPStore desde su página.
2. Copia su `EBOOT.PBP` a `PSP/GAME/PSPStore/`.
3. Ábrelo desde el tile **Tienda**. Necesita Wi-Fi.

### Options (△)

| Opción | Qué hace |
| --- | --- |
| THEME | Abre la lista de temas |
| SYSTEM | Ajustes del sistema (ver abajo) |
| USB CONNECTION | Conecta la Memory Stick a la computadora |
| BACKGROUND | Color de fondo (o el del tema) |
| ACCENT | Color de acento (o el del tema) |
| PROCESSOR | Velocidad del CPU: 222, 266 o 333 MHz |
| POWER | **← →** elige Apagar o Reiniciar; **✕** lo hace |

Lo que elijas se guarda en `PSP/PSPOS/settings.txt`.

### Sistema

Cambia los mismos ajustes que el XMB: **idioma, apodo, formato de fecha y hora,
zona horaria, horario de verano, botón de confirmar y ahorro de energía WLAN**.

- **↑ ↓** eligen el ajuste; **← →** o **✕** lo cambian.
- En **Apodo**, **✕** abre el teclado de la PSP.
- El idioma cambia los textos de PSP OS en ese momento; los juegos y el XMB lo
  usan después de reiniciar.

### Conexión USB

**Options → USB CONNECTION** muestra la Memory Stick en la computadora.

1. Conecta el cable USB.
2. Copia tus archivos.
3. Presiona **○** para salir del modo USB; PSP OS vuelve a buscar tus juegos,
   música y fotos.

Necesita ARK-4.

---

## Temas

Cada tema es una carpeta dentro de `PSP/PSPOS/THEMES/` con un `theme.txt` y, si
quieres, fondo de pantalla, íconos y fuentes. Se elige en **Options → THEME**:
**✕** lo aplica y **□** quita la foto de fondo si pusiste una desde Fotos.

Este repo trae varios en `themes/` (Sakura, Paper, Ocean, Neon PSP, Botones).
Cómo hacer los tuyos: [`themes/README.txt`](themes/README.txt).

---

## Compilar

Necesitas el [PSPDEV](https://github.com/pspdev/pspdev) (toolchain y PSPSDK) con
`intraFont`, `libpng`, `libturbojpeg` y `zlib`.

```sh
export PATH=~/pspdev/bin:$PATH

# El launcher: genera EBOOT.PBP
make

# El módulo del Media Engine: genera kmod/me.prx
make -C kmod

# Comprueba que cada función del sistema quedó en su biblioteca
python3 tools/check_stubs.py      # debe decir "tabla OK"
```

`tools/check_stubs.py` revisa la tabla de importaciones del ELF. Si una
biblioteca del sistema queda partida en dos bloques, la PSP no carga el módulo
y da el error `8002013A`.

### Código

| Archivo | Qué hace |
| --- | --- |
| `src/main.c` | Arranque y bucle principal |
| `src/gfx.c`, `src/gfx_frame.c` | Dibujo con sceGu y triple búfer |
| `src/text.c`, `src/lang.c` | Texto con intraFont y traducción al español |
| `src/ui.c`, `src/widgets.c`, `src/quick.c` | Navegación, barras y menú Options |
| `src/scr_*.c` | Cada pantalla (Inicio, Juegos, Música, Fotos, Video, Red, Sistema, USB, Cámara, Temas) |
| `src/library.c`, `src/iso.c`, `src/launch.c` | Biblioteca de juegos y cómo se abren |
| `src/player.c`, `src/radio.c`, `src/music.c` | Música y radio |
| `src/video.c`, `src/mp4.c`, `kmod/` | Video H.264 con el Media Engine |
| `src/settings.c`, `src/theme.c`, `src/sysconf.c` | Ajustes, temas y ajustes del sistema |

---

## Problemas conocidos

- **Líneas o letras que parpadean:** el plugin `ScanLine.prx` de ARK-4 cargado
  con `game` también entra en el homebrew. En `SEPLUGINS/PLUGINS.TXT` cámbialo a
  `umd` (juegos PSP) y `pops` (PS1).
- **"Couldn't search 8002013A" en Red:** versión vieja del launcher; actualiza
  `EBOOT.PBP`.

## Licencia

GPL-3.0. Ver [LICENSE](LICENSE).
