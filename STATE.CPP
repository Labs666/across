#include	"all.h"

#ifdef SARVARI
	int Palyaszam = 17; // End-del egyutt
#else
	int Palyaszam = 48; // Vizittel egyutt
#endif


static void titkosread( void* mut, int hossz, FILE* h ) {
	if( fread( mut, 1, hossz, h ) != hossz )
		hiba( "Nem ment olvasas state file-bol!" );
	unsigned char* pc = (unsigned char*)mut;
	short a = 23, b = 9782, c = 3391;

	for( int i = 0; i < hossz; i++ ) {
		pc[i] ^= a;
		a %= c;
		b += a*c;
		a = 31*b+c;
	}
}

static void titkoswrite( void* mut, int hossz, FILE* h ) {
	unsigned char* pc = (unsigned char*)mut;
	short a = 23, b = 9782, c = 3391;

	for( int i = 0; i < hossz; i++ ) {
		pc[i] ^= a;
		a %= c;
		b += a*c;
		a = 31*b+c;
	}
	if( fwrite( mut, 1, hossz, h ) != hossz )
		hiba( "Nem ment iras state file-ba!" );
	a = 23; b = 9782; c = 3391;

	for( int i = 0; i < hossz; i++ ) {
		pc[i] ^= a;
		a %= c;
		b += a*c;
		a = 31*b+c;
	}
}

static long Magicnumber_state_s = 123432111l;
static long Magicnumber_state_r = 123432222l;

static char Statenev[] = "state.dat";

static void writestats( const state* pst ) {
	FILE* stats = fopen( "statsac.txt", "wt" );
	if( !stats )
		return;

	fprintf( stats, "Across single-player top six times\n\n" );

	for( int level = 0; level < 42 &&
		level < MAXPALYASZAM; level++ ) {
		const palyaidejei* pidok = &pst->palyakidejei[level];
		int count = int( pidok->idokszama );

		if( count < 0 )
			count = 0;
		if( count > MAXIDOK )
			count = MAXIDOK;

		fprintf( stats, "%d. %s\n", level + 1,
				getleveldescription( level ) );

		if( count == 0 )
			fprintf( stats, "\t-\n" );

		for( int i = 0; i < count; i++ ) {
			long nevindex = pidok->nevindexek[i];
			if( nevindex < 0 || nevindex >= pst->jatekosokszama ||
					nevindex >= MAXJATEKOS )
				continue;

			char ido[30];
			ido2string( pidok->idok[i], ido );
			fprintf( stats, "\t%d. %s\t%s\n", i + 1,
					pst->jatekosok[nevindex].nev, ido );
		}
		fprintf( stats, "\n" );
	}

	if( pst->jatekos >= 0 && pst->jatekos < pst->jatekosokszama &&
			pst->jatekos < MAXJATEKOS ) {
		long totalTime = 0;
		int recordedLevels = 0;
		for( int level = 0; level < 42 &&
				level < MAXPALYASZAM; level++ ) {
			const palyaidejei* pidok = &pst->palyakidejei[level];
			int count = int( pidok->idokszama );
			if( count < 0 )
				count = 0;
			if( count > MAXIDOK )
				count = MAXIDOK;
			for( int i = 0; i < count; i++ ) {
				if( pidok->nevindexek[i] == pst->jatekos ) {
					totalTime += pidok->idok[i];
					recordedLevels++;
					break;
				}
			}
		}
		if( recordedLevels == 42 ) {
			char totalTimeText[30];
			ido2string( totalTime, totalTimeText );
			fprintf( stats, "Total Time: %s - %s\n", totalTimeText,
				pst->jatekosok[pst->jatekos].nev );
		}
	}

	fclose( stats );
}

state::state( void ) {
	memset( palyakidejei, 0, sizeof( palyakidejei ) );
	memset( jatekosok, 0, sizeof( jatekosok ) );
	jatekosokszama = 0;
	jatekos = 0;
	res = Win_95 ? 4 : 1;
	fakt = 0.60; // 0.68
	soundvolume = 1.0;
	escalias = SCAN_ESC;
	gas = SCAN_UP;
	brake = SCAN_DOWN;
	brakealias = SCAN_DOWN;
	leftvolt = SCAN_LEFT;
	rightvolt = SCAN_RIGHT;
	alovolt = SCAN_NUMPAD0;
	turn = SCAN_SPACE;
	timer = SCAN_T;
	minimap = SCAN_V;
	replaycamera1 = SCAN_Q;
	replaycamera2 = SCAN_W;
	snapshot = MK_STATE_I;
	soundtoggle = SCAN_S;
	replay2x = SCAN_1;
	replay4x = SCAN_2;
	replayHalf = SCAN_3;
	replayReverse = SCAN_4;
	replayPause = SCAN_5;
	// Itt hagyni kell fopen-t!!!!!!!!!!!!!!!!!!!!:
	//#ifndef VEGLEGES
	if( access( Statenev, 0 ) != 0 )
		return;
	//#endif
	FILE* h = fopen( Statenev, "rb" );
	if( !h )
		hiba( "Nem nyilik state file!: ", Statenev );

	titkosread( palyakidejei, sizeof( palyakidejei ), h );
	titkosread( jatekosok, sizeof( jatekosok ), h );
	titkosread( &jatekosokszama, sizeof( long ), h );
	titkosread( &jatekos, sizeof( long ), h );
	titkosread( &res, 2, h );
	// res konvertalasa, mivel DOS-ban nincs 320x240-es mod:
	if( !Win_95 && res == 2 )
		res = 1;
	if( Win_95 && (res == 1 || res == 2 || res == 3) )
		res = 4;
	short tmp;
	titkosread( &tmp, 2, h );
	fakt = tmp*0.001;
	titkosread( &tmp, 2, h );
	soundvolume = tmp*0.001;

	titkosread( &editfilenev, 10, h );
	editfilenev[10] = 0;
	editfilenev[11] = 0;
	editfilenev[12] = 0;
	titkosread( &escalias, 1, h );
	titkosread( &gas, 1, h );
	titkosread( &brake, 1, h );
	titkosread( &brakealias, 1, h );
	titkosread( &leftvolt, 1, h );
	titkosread( &rightvolt, 1, h );
	titkosread( &alovolt, 1, h );
	titkosread( &turn, 1, h );
	titkosread( &timer, 1, h );
	titkosread( &minimap, 1, h );

	// Magic number:
	long magicnumber = 0;
	if( fread( &magicnumber, 1, sizeof( long ), h ) !=
					sizeof( long ) )
		hiba( "Nem megy beolvasas state file-ba!: ", Statenev );
	if( Sarvari ) {
		if( magicnumber != Magicnumber_state_s )
			uzenet( "Corrupt STATE.DAT file!" );
	}
	else {
		if( magicnumber != Magicnumber_state_s &&
			magicnumber != Magicnumber_state_r )
			uzenet( "Corrupt STATE.DAT file!" );
	}
	long extraPos = ftell( h );
	fseek( h, 0, SEEK_END );
	long fileEnd = ftell( h );
	fseek( h, extraPos, SEEK_SET );

	long extraSize = fileEnd - extraPos;

	if( extraSize >= 3 ) {
		titkosread( &replaycamera1, 1, h );
		titkosread( &replaycamera2, 1, h );
		titkosread( &snapshot, 1, h );
	}
	if( extraSize >= 4 )
		titkosread( &soundtoggle, 1, h );
	if( extraSize >= 5 )
		titkosread( &replay2x, 1, h );
	if( extraSize >= 6 )
		titkosread( &replay4x, 1, h );
	if( extraSize >= 7 )
		titkosread( &replayHalf, 1, h );
	if( extraSize >= 8 )
		titkosread( &replayReverse, 1, h );
	if( extraSize >= 9 )
		titkosread( &replayPause, 1, h );
	if( extraSize < 8 ) {
		if( replaycamera1 == SCAN_1 )
			replaycamera1 = SCAN_Q;
		if( replaycamera2 == SCAN_2 )
			replaycamera2 = SCAN_W;
	}
	// A regi Across a 4-es felbontasazonositot 640x480-kent kezeli.
	// A Windows port sajat felbontasat a fajl vegere mentjuk.
	if( Win_95 && extraSize >= 11 ) {
		short windowsRes = 0;
		titkosread( &windowsRes, 2, h );
		if( windowsRes >= 4 && windowsRes <= 7 )
			res = windowsRes;
	}
	if( Win_95 && extraSize >= 13 ) {
		short windowsFakt = 0;
		titkosread( &windowsFakt, 2, h );
		fakt = windowsFakt*0.001;
	}
	fclose( h );
}

state::~state( void ) {
}

void state::save( void ) {
	// Itt hagyni kell fopen-t!!!!!!!!!!!!!!!!!!!!:
	FILE* h = fopen( Statenev, "wb" );
	if( !h )
		uzenet( "Could not open for write file!: ", Statenev );

	titkoswrite( palyakidejei, sizeof( palyakidejei ), h );
	titkoswrite( jatekosok, sizeof( jatekosok ), h );
	titkoswrite( &jatekosokszama, sizeof( long ), h );
	titkoswrite( &jatekos, sizeof( long ), h );

	short legacyRes = Win_95 ? 4 : res;
	titkoswrite( &legacyRes, 2, h );
	short tmp = 1000*(Win_95 ? 0.5 : fakt);
	titkoswrite( &tmp, 2, h );
	tmp = 1000*soundvolume;
	titkoswrite( &tmp, 2, h );

	titkoswrite( &editfilenev, 10, h );
	titkoswrite( &escalias, 1, h );
	titkoswrite( &gas, 1, h );
	titkoswrite( &brake, 1, h );
	titkoswrite( &brakealias, 1, h );
	titkoswrite( &leftvolt, 1, h );
	titkoswrite( &rightvolt, 1, h );
	titkoswrite( &alovolt, 1, h );
	titkoswrite( &turn, 1, h );
	titkoswrite( &timer, 1, h );
	titkoswrite( &minimap, 1, h );

	long magicnumber = Magicnumber_state_r;
	if( Sarvari )
		magicnumber = Magicnumber_state_s;
	if( fwrite( &magicnumber, 1, sizeof( long ), h ) !=
					sizeof( long ) )
		hiba( "Nem megy beolvasas state file-ba!: ", Statenev );
	titkoswrite( &replaycamera1, 1, h );
	titkoswrite( &replaycamera2, 1, h );
	titkoswrite( &snapshot, 1, h );
	titkoswrite( &soundtoggle, 1, h );
	titkoswrite( &replay2x, 1, h );
	titkoswrite( &replay4x, 1, h );
	titkoswrite( &replayHalf, 1, h );
	titkoswrite( &replayReverse, 1, h );
	titkoswrite( &replayPause, 1, h );
	if( Win_95 ) {
		titkoswrite( &res, 2, h );
		short windowsFakt = 1000*fakt;
		titkoswrite( &windowsFakt, 2, h );
	}
	fclose( h );
	writestats( this );
}








