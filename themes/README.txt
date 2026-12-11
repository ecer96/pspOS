TEMAS DE PSP OS
===============

Cada tema es una carpeta dentro de ms0:/PSP/PSPOS/THEMES/:

  THEMES/
    MiTema/
      theme.txt          (obligatorio)
      wallpaper.jpg      (opcional: .jpg, .png o .bmp; ideal 480x272)
      icons/             (opcional)
        photos.png  music.png  video.png  games.png  network.png  browser.png  store.png  settings.png
      font.pgf           (opcional)
      font_bold.pgf      (opcional)

Se elige en Options (triángulo) > THEME. Lo elegido se guarda en
ms0:/PSP/PSPOS/settings.txt.


theme.txt
---------
Una línea «clave = valor» por ajuste; las que empiezan con # se ignoran.
Lo que falte se queda como en Horizon.

  name        Nombre que sale en Options (si no, el de la carpeta)
  bg          Fondo
  panel       Tarjetas y filas
  panel_hi    Avisos y tarjetas resaltadas
  line        Bordes y separadores
  text        Texto principal
  dim         Texto secundario
  accent      Color del tema (selección, etiquetas)
  on_accent   Texto encima del color del tema

  wallpaper      Archivo de fondo, si no se llama wallpaper.jpg/png/bmp
  wallpaper_dim  Cuánto color «bg» va encima del fondo, de 0 a 100
                 (por defecto 55; más alto = se lee mejor el texto)
  font           Fuente regular (.pgf)
  font_bold      Fuente negrita (.pgf); si falta se usa la regular

Colores: #RRGGBB, o #RRGGBBAA con transparencia (por ejemplo
panel = #1A1D22B0 para tarjetas que dejan ver el fondo de pantalla).


Íconos
------
PNG blancos sobre transparente, cuadrados (32x32 o 64x64). La interfaz
los pinta del color que toque (texto normal o encima del acento), así que
el dibujo tiene que ser blanco. Si falta alguno, se usa el de Horizon.


Fuentes
-------
Solo .pgf (el formato de la PSP). Las del firmware están en flash0:/font;
ltn0.pgf es la regular y ltn4.pgf la negrita.
