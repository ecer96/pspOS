#ifndef MUSIC_H
#define MUSIC_H

#define MAX_SONGS 512
#define MAX_ALBUMS 128
#define MAX_PLAYLISTS 32

typedef struct {
	char path[192];
	char title[64], artist[48], album[48];
	int secs;
	float anim;
} Song;

typedef struct {
	char name[48], artist[48];
	int count;
	float anim;
} Album;

typedef struct {
	char path[192], name[48];
	float anim;
} Playlist;

extern Song songs[MAX_SONGS];
extern Album albums[MAX_ALBUMS];
extern Playlist playlists[MAX_PLAYLISTS];
extern int song_count, album_count, playlist_count;

/* Empieza a leer ms0:/MUSIC en un hilo (una sola vez); las listas valen
   cuando music_ready() */
void music_scan(void);
int music_ready(void);
int music_album_songs(int album, int *out, int max);
int music_playlist_songs(int pl, int *out, int max);

/* Etiquetas y duración de un MP3 (id3.c) */
void mp3_read_tags(const char *path, Song *s);

#endif
