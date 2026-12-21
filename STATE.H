
#define MAXJATEKOS (50)
#define JATEKOSNEVHOSSZ (14)

#define MAXPALYASZAM (90) // Ennyit soha nem er el

extern int Palyaszam; // Ez fugg attol, hogy shareware, vagy regisztralt

struct jatekos {
	char nev[JATEKOSNEVHOSSZ+2];
	char skippedtomb[((MAXPALYASZAM/4)+1)*4];
	long sikerespalyakszama;
	long jelenlegipalya; // -1 eseten external files
};

#define MAXIDOK (6)

struct palyaidejei {
	long idokszama;
	long idok[MAXIDOK];
	long nevindexek[MAXIDOK];
};

class state {
public:
	palyaidejei palyakidejei[MAXPALYASZAM];
	jatekos jatekosok[MAXJATEKOS];
	long jatekosokszama;
	long jatekos;
	short res;
	double fakt;
	double soundvolume;
	char editfilenev[13];
	unsigned char escalias;
	unsigned char gas;
	unsigned char brake;
	unsigned char brakealias;
	unsigned char leftvolt;
	unsigned char rightvolt;
	unsigned char alovolt;
	unsigned char turn;
	unsigned char timer;
	unsigned char replaycamera1;
	unsigned char replaycamera2;
	unsigned char snapshot;
	unsigned char soundtoggle;
	unsigned char replay2x;
	unsigned char replay4x;
	unsigned char replayHalf;
	unsigned char replayReverse;
	unsigned char replayPause;
	unsigned char minimap;
	char playextfilenev[20];
	state( void );
	~state( void );
	void save( void );
};

extern state* State; // teljes.cpp-ben van inicializalva!


