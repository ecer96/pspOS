/* Biblioteca de música: MP3 en ms0:/MUSIC, álbumes por etiqueta y
   listas .m3u. */
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "music.h"

Song songs[MAX_SONGS];
Album albums[MAX_ALBUMS];
Playlist playlists[MAX_PLAYLISTS];
int song_count, album_count, playlist_count;
static int scanned;
static volatile int ready;

static int has_ext(const char *n, const char *ext)
{
	int a = strlen(n), b = strlen(ext);
	return a > b && !strcasecmp(n + a - b, ext);
}

static void base_name(const char *file, char *out, int n)
{
	snprintf(out, n, "%s", file);
	char *dot = strrchr(out, '.');
	if (dot) *dot = 0;
}

static void add_song(const char *dir, const char *name)
{
	if (song_count >= MAX_SONGS) return;
	Song *s = &songs[song_count];
	memset(s, 0, sizeof(*s));
	snprintf(s->path, sizeof(s->path), "%s/%s", dir, name);
	mp3_read_tags(s->path, s);
	if (!s->title[0]) base_name(name, s->title, sizeof(s->title));
	if (!s->artist[0]) snprintf(s->artist, sizeof(s->artist), "Unknown artist");
	if (!s->album[0]) snprintf(s->album, sizeof(s->album), "Unknown album");
	song_count++;
}

static void add_playlist(const char *dir, const char *name)
{
	if (playlist_count >= MAX_PLAYLISTS) return;
	Playlist *p = &playlists[playlist_count++];
	memset(p, 0, sizeof(*p));
	snprintf(p->path, sizeof(p->path), "%s/%s", dir, name);
	base_name(name, p->name, sizeof(p->name));
}

static void scan_dir(const char *dir, int depth)
{
	SceUID d = sceIoDopen(dir);
	if (d < 0) return;
	SceIoDirent ent;
	char sub[192];
	for (;;) {
		memset(&ent, 0, sizeof(ent));
		if (sceIoDread(d, &ent) <= 0) break;
		const char *n = ent.d_name;
		if (n[0] == '.') continue;
		if (FIO_S_ISDIR(ent.d_stat.st_mode)) {
			if (depth < 2) {
				snprintf(sub, sizeof(sub), "%s/%s", dir, n);
				scan_dir(sub, depth + 1);
			}
		} else if (has_ext(n, ".mp3")) {
			add_song(dir, n);
		} else if (has_ext(n, ".m3u")) {
			add_playlist(dir, n);
		}
	}
	sceIoDclose(d);
}

static void sort_songs(void)
{
	static Song tmp;
	for (int i = 1; i < song_count; i++) {
		tmp = songs[i];
		int j = i;
		while (j > 0 && strcasecmp(songs[j - 1].title, tmp.title) > 0) {
			songs[j] = songs[j - 1];
			j--;
		}
		songs[j] = tmp;
	}
}

static void build_albums(void)
{
	for (int i = 0; i < song_count; i++) {
		int a = 0;
		while (a < album_count && strcmp(albums[a].name, songs[i].album)) a++;
		if (a == album_count) {
			if (album_count >= MAX_ALBUMS) continue;
			memset(&albums[a], 0, sizeof(Album));
			snprintf(albums[a].name, sizeof(albums[a].name), "%s", songs[i].album);
			snprintf(albums[a].artist, sizeof(albums[a].artist), "%s", songs[i].artist);
			album_count++;
		}
		albums[a].count++;
	}
}

/* Leer las etiquetas de cada MP3 tarda; se hace en un hilo y la interfaz
   no toca las listas hasta que ready vale 1 */
static int scan_thread(SceSize args, void *argp)
{
	scan_dir("ms0:/MUSIC", 0);
	sort_songs();
	build_albums();
	__sync_synchronize();
	ready = 1;
	return 0;
}

void music_scan(void)
{
	if (scanned) return;
	scanned = 1;
	SceUID th = sceKernelCreateThread("music_scan", scan_thread, 0x38, 0x10000, PSP_THREAD_ATTR_USER, NULL);
	if (th >= 0) sceKernelStartThread(th, 0, NULL);
	else scan_thread(0, NULL);
}

int music_ready(void)
{
	return ready;
}

int music_album_songs(int album, int *out, int max)
{
	int n = 0;
	for (int i = 0; i < song_count && n < max; i++)
		if (!strcmp(songs[i].album, albums[album].name)) out[n++] = i;
	return n;
}

/* Busca la canción por ruta completa o, si no, por nombre de archivo */
static int find_song(const char *dir, const char *line)
{
	char full[192];
	if (strchr(line, ':')) snprintf(full, sizeof(full), "%s", line);
	else snprintf(full, sizeof(full), "%.120s/%.70s", dir, line);
	for (char *p = full; *p; p++)
		if (*p == '\\') *p = '/';
	const char *file = strrchr(full, '/');
	file = file ? file + 1 : full;
	for (int i = 0; i < song_count; i++) {
		if (!strcasecmp(songs[i].path, full)) return i;
		const char *f = strrchr(songs[i].path, '/');
		if (f && !strcasecmp(f + 1, file)) return i;
	}
	return -1;
}

int music_playlist_songs(int pl, int *out, int max)
{
	static char buf[8192];
	SceUID fd = sceIoOpen(playlists[pl].path, PSP_O_RDONLY, 0);
	if (fd < 0) return 0;
	int len = sceIoRead(fd, buf, sizeof(buf) - 1);
	sceIoClose(fd);
	if (len <= 0) return 0;
	buf[len] = 0;

	char dir[192];
	snprintf(dir, sizeof(dir), "%s", playlists[pl].path);
	char *slash = strrchr(dir, '/');
	if (slash) *slash = 0;

	int n = 0;
	for (char *line = strtok(buf, "\r\n"); line && n < max; line = strtok(NULL, "\r\n")) {
		if (line[0] == '#' || !line[0]) continue;
		int s = find_song(dir, line);
		if (s >= 0) out[n++] = s;
	}
	return n;
}
