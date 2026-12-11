/* Traducción al español. Se lee el idioma del sistema al arrancar y cada
   vez que se cambia en System. */
#include <psputility.h>
#include <stdlib.h>
#include <string.h>
#include "lang.h"

typedef struct { const char *en, *es; } Pair;

static Pair es[] = {
	/* Inicio y barra de arriba */
	{ "Hello, %s", "Hola, %s" },
	{ "Photos", "Fotos" }, { "Music", "Música" }, { "Games", "Juegos" },
	{ "Network", "Red" }, { "Browser", "Navegador" }, { "Settings", "Ajustes" },
	{ "Store", "Tienda" },
	{ "Install PSPStore in PSP/GAME/PSPStore", "Instala PSPStore en PSP/GAME/PSPStore" },
	{ "Install Tilefinch in PSP/GAME/TILEFINCH", "Instala Tilefinch en PSP/GAME/TILEFINCH" },
	{ "Resume game", "Continuar juego" },
	{ "No games yet", "Aún no hay juegos" },
	{ "Copy ISOs to ms0:/ISO", "Copia ISO a ms0:/ISO" },
	{ "CONTINUE PLAYING", "SIGUE JUGANDO" },
	{ "READY TO PLAY", "LISTO PARA JUGAR" },
	{ "%s  ·  %02d of %02d", "%s  ·  %02d de %02d" },
	{ "Select", "Elegir" },
	{ "Back", "Atrás" },
	{ "Options", "Opciones" },
	{ "ISOs need ARK-4 running", "Los ISO necesitan ARK-4 activo" },
	{ "Couldn't open it (%08X)", "No se pudo abrir (%08X)" },

	/* Opciones */
	{ "OPTIONS", "OPCIONES" },
	{ "THEME", "TEMA" }, { "PROCESSOR", "PROCESADOR" }, { "ACCENT", "ACENTO" },
	{ "BACKGROUND", "FONDO" }, { "BATTERY", "BATERÍA" }, { "WLAN SWITCH", "INTERRUPTOR WLAN" },
	{ "USB CONNECTION", "CONEXIÓN USB" }, { "SYSTEM", "SISTEMA" }, { "POWER", "ENERGÍA" },
	{ "From theme", "Del tema" },
	{ "No battery", "Sin batería" },
	{ " · charging", " · cargando" },
	{ "Language, clock, buttons", "Idioma, reloj, botones" },
	{ "Connect to a computer", "Conectar a una computadora" },
	{ "Turn off", "Apagar" }, { "Restart", "Reiniciar" },
	{ "On", "Encendido" }, { "Off", "Apagado" },
	{ "Lime", "Lima" }, { "Cyan", "Cian" }, { "Violet", "Violeta" },
	{ "Graphite", "Grafito" }, { "Midnight", "Medianoche" }, { "Forest", "Bosque" },
	{ "Plum", "Ciruela" }, { "Black", "Negro" },

	/* Temas */
	{ "Themes", "Temas" },
	{ "Apply", "Aplicar" },
	{ "Remove photo", "Quitar foto" },
	{ "Photo background removed", "Se quitó la foto de fondo" },
	{ "Built in", "Incluido" },
	{ "Using a photo as background", "Usando una foto como fondo" },

	/* USB */
	{ "USB connection", "Conexión USB" },
	{ "ARK-4 isn't running", "ARK-4 no está activo" },
	{ "Open ARK-4 Loader first, then this shell", "Abre primero ARK-4 Loader y luego este launcher" },
	{ "Couldn't start USB", "No se pudo iniciar el USB" },
	{ "Connected", "Conectado" },
	{ "Copy files from your computer, then press Circle", "Copia los archivos desde tu computadora y presiona Círculo" },
	{ "Connecting...", "Conectando..." },
	{ "Waiting for the computer", "Esperando a la computadora" },
	{ "Plug in the USB cable", "Conecta el cable USB" },
	{ "The Memory Stick will show up on your computer", "La Memory Stick aparecerá en tu computadora" },
	{ "Exit USB mode", "Salir del modo USB" },

	/* Biblioteca */
	{ "Library", "Biblioteca" },
	{ "All", "Todos" },
	{ "PlayStation classic", "PlayStation clásico" },
	{ "PS1 GAME", "JUEGO PS1" },
	{ "PSP game", "Juego de PSP" },
	{ "PSP GAME", "JUEGO PSP" },
	{ "Homebrew app", "App homebrew" },
	{ "PSP game · CSO", "Juego de PSP · CSO" },
	{ "PSP game · ISO", "Juego de PSP · ISO" },
	{ "Nothing here yet", "Aún no hay nada aquí" },
	{ "Press L / R to change the filter", "Presiona L / R para cambiar el filtro" },
	{ "List", "Lista" }, { "Grid", "Cuadrícula" },

	/* Música y radio */
	{ "Songs", "Canciones" }, { "Albums", "Álbumes" }, { "Playlists", "Listas" },
	{ "Your music", "Tu música" },
	{ "ALBUM  /  %d SONGS", "ÁLBUM  /  %d CANCIONES" },
	{ "PLAYLIST  /  %d SONGS", "LISTA  /  %d CANCIONES" },
	{ "Playlist", "Lista" },
	{ "No playlists yet", "Aún no hay listas" },
	{ "No music yet", "Aún no hay música" },
	{ "Add .m3u files to ms0:/MUSIC", "Agrega archivos .m3u a ms0:/MUSIC" },
	{ "Copy MP3s to ms0:/MUSIC", "Copia MP3 a ms0:/MUSIC" },
	{ "Play", "Reproducir" }, { "Pause", "Pausa" }, { "Stop", "Detener" },
	{ "Play / Stop", "Reproducir / Detener" },
	{ "Play / Pause", "Reproducir / Pausa" },
	{ "Unknown artist", "Artista desconocido" },
	{ "Unknown album", "Álbum desconocido" },
	{ "Nothing playing", "No suena nada" },
	{ "NOW PLAYING", "SONANDO" }, { "READY", "LISTO" },
	{ "No stations", "Sin estaciones" },
	{ "CONNECTING TO WI-FI", "CONECTANDO AL WI-FI" },
	{ "CONNECTING", "CONECTANDO" }, { "BUFFERING", "CARGANDO" }, { "ON AIR", "AL AIRE" },
	{ "No Wi-Fi connection", "Sin conexión Wi-Fi" },
	{ "Couldn't find the server", "No se encontró el servidor" },
	{ "The station didn't answer", "La estación no respondió" },
	{ "Couldn't start", "No se pudo iniciar" },
	{ "No audio from the station", "La estación no manda audio" },
	{ "Audio decoder busy", "El decodificador de audio está ocupado" },
	{ "Unsupported stream", "Transmisión no compatible" },
	{ "Audio is busy", "El audio está ocupado" },
	{ "Connection lost", "Se perdió la conexión" },

	/* Video */
	{ "No videos yet", "Aún no hay videos" },
	{ "Copy MP4 files to ms0:/VIDEO", "Copia archivos MP4 a ms0:/VIDEO" },
	{ "Can't play this video", "No se puede reproducir este video" },
	{ "Only H.264 video is supported", "Solo se admite video H.264" },
	{ "Couldn't open the file", "No se pudo abrir el archivo" },
	{ "ARK-4 isn't running: open ARK-4 Loader first", "ARK-4 no está activo: abre primero ARK-4 Loader" },
	{ "Left/Right 10 s  \xc2\xb7  L/R 1 min", "Izq./Der. 10 s  \xc2\xb7  L/R 1 min" },

	/* Fotos y cámara */
	{ "No photos yet", "Aún no hay fotos" },
	{ "Copy JPG, PNG or BMP files to ms0:/PICTURE", "Copia archivos JPG, PNG o BMP a ms0:/PICTURE" },
	{ "%02d OF %02d", "%02d DE %02d" },
	{ "Can't read", "No se puede leer" }, { "Loading", "Cargando" },
	{ "FILE", "ARCHIVO" }, { "DATE", "FECHA" }, { "SIZE", "TAMAÑO" }, { "PIXELS", "PÍXELES" },
	{ "Can't open this photo", "No se puede abrir esta foto" },
	{ "It's too big or in an unsupported format", "Es muy grande o su formato no es compatible" },
	{ "Set as background", "Poner de fondo" },
	{ "Couldn't use this photo", "No se pudo usar esta foto" },
	{ "Browse", "Explorar" }, { "Slideshow", "Presentación" }, { "View", "Ver" },
	{ "Camera", "Cámara" },
	{ "JAN", "ENE" }, { "APR", "ABR" }, { "AUG", "AGO" }, { "DEC", "DIC" },
	{ "Couldn't save the photo", "No se pudo guardar la foto" },
	{ "Starting camera...", "Iniciando la cámara..." },
	{ "Plug in the camera", "Conecta la cámara" },
	{ "Use the USB port on top of the PSP", "Usa el puerto USB de arriba de la PSP" },
	{ "Couldn't start the camera", "No se pudo iniciar la cámara" },
	{ "Take photo", "Tomar foto" },

	/* Red */
	{ "Nearby", "Cercanas" }, { "Saved", "Guardadas" }, { "OPEN", "ABIERTA" },
	{ "Connection %d", "Conexión %d" },
	{ "Couldn't search (%08X)", "No se pudo buscar (%08X)" },
	{ "Disconnected", "Desconectado" },
	{ "Save this network first in the system's Network Settings", "Primero guarda esta red en los Ajustes de red del sistema" },
	{ "Turn on the WLAN switch first", "Primero enciende el interruptor WLAN" },
	{ "Couldn't start Wi-Fi (%08X)", "No se pudo iniciar el Wi-Fi (%08X)" },
	{ "Disconnect to search for networks", "Desconéctate para buscar redes" },
	{ "Connected to %s", "Conectado a %s" },
	{ "Couldn't connect to %s", "No se pudo conectar a %s" },
	{ "%sChannel %d", "%sCanal %d" },
	{ "Saved  ·  ", "Guardada  ·  " },
	{ "Hidden network", "Red oculta" },
	{ "No saved connections", "No hay conexiones guardadas" },
	{ "Searching...", "Buscando..." },
	{ "No networks found", "No se encontraron redes" },
	{ "Add one in the system's Network Settings", "Agrega una en los Ajustes de red del sistema" },
	{ "Press Square to search again", "Presiona Cuadrado para buscar de nuevo" },
	{ "Turn on the WLAN switch", "Enciende el interruptor WLAN" },
	{ "Wi-Fi is off", "El Wi-Fi está apagado" },
	{ "Joining...", "Uniéndose..." },
	{ "Getting address...", "Obteniendo dirección..." },
	{ "Couldn't connect", "No se pudo conectar" },
	{ "Check the password or signal", "Revisa la contraseña o la señal" },
	{ "Looking for networks", "Buscando redes" },
	{ "Not connected", "Sin conexión" },
	{ "SIGNAL", "SEÑAL" }, { "GATEWAY", "PUERTA DE ENLACE" }, { "CHANNEL", "CANAL" },
	{ "Disconnect", "Desconectar" }, { "Connect", "Conectar" }, { "Search", "Buscar" },

	/* Sistema */
	{ "System", "Sistema" }, { "Edit", "Editar" }, { "Change", "Cambiar" },
	{ "Language", "Idioma" }, { "Nickname", "Apodo" },
	{ "Date format", "Formato de fecha" }, { "Time format", "Formato de hora" },
	{ "Time zone", "Zona horaria" }, { "Daylight saving", "Horario de verano" },
	{ "Enter button", "Botón de confirmar" }, { "WLAN power save", "Ahorro de energía WLAN" },
	{ "Games and the XMB use it after a restart", "Los juegos y el XMB lo usan al reiniciar" },
	{ "Shown to other players", "Lo ven otros jugadores" },
	{ "Moves the clock to your local time", "Ajusta el reloj a tu hora local" },
	{ "Adds one hour", "Suma una hora" },
	{ "Button that confirms in system dialogs", "Botón que confirma en los diálogos del sistema" },
	{ "Saves battery on Wi-Fi", "Ahorra batería con el Wi-Fi" },
	{ "Couldn't save (%08X)", "No se pudo guardar (%08X)" },
	{ "Couldn't save the nickname", "No se pudo guardar el apodo" },
	{ "12-hour", "12 horas" }, { "24-hour", "24 horas" },
	{ "Cross", "Equis" }, { "Circle", "Círculo" },
	{ "YYYY/MM/DD", "AAAA/MM/DD" }, { "MM/DD/YYYY", "MM/DD/AAAA" }, { "DD/MM/YYYY", "DD/MM/AAAA" },
	{ "Japanese", "Japonés" }, { "English", "Inglés" }, { "French", "Francés" },
	{ "Spanish", "Español" }, { "German", "Alemán" }, { "Italian", "Italiano" },
	{ "Dutch", "Neerlandés" }, { "Portuguese", "Portugués" }, { "Russian", "Ruso" },
	{ "Korean", "Coreano" }, { "Chinese (Trad.)", "Chino (trad.)" },
	{ "Chinese (Simpl.)", "Chino (simpl.)" },
};
#define PAIRS (int)(sizeof(es) / sizeof(es[0]))

static int spanish;

static int by_en(const void *a, const void *b)
{
	return strcmp(((const Pair *)a)->en, ((const Pair *)b)->en);
}

void lang_init(void)
{
	static int sorted;
	if (!sorted) {
		qsort(es, PAIRS, sizeof(Pair), by_en);
		sorted = 1;
	}
	int v = PSP_SYSTEMPARAM_LANGUAGE_ENGLISH;
	sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_LANGUAGE, &v);
	spanish = v == PSP_SYSTEMPARAM_LANGUAGE_SPANISH;
}

int lang_spanish(void)
{
	return spanish;
}

/* Búsqueda binaria: se llama en cada texto de cada cuadro */
const char *tr(const char *en)
{
	if (!spanish || !en) return en;
	int lo = 0, hi = PAIRS - 1;
	while (lo <= hi) {
		int mid = (lo + hi) / 2, c = strcmp(en, es[mid].en);
		if (!c) return es[mid].es;
		if (c < 0) hi = mid - 1;
		else lo = mid + 1;
	}
	return en;
}
