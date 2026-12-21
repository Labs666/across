#include	"all.h"

kiskep::kiskep( char* pic8nev ) {
	tomb = NULL;
	pic8* ppic = NULL;
	{ ppic = NEW(pic8*) pic8( pic8nev ); }

	lyuk = ppic->gpixel( 0, 0 );

	xsize = ppic->getxsize();
	ysize = ppic->getysize();
	if( xsize > 255 || ysize > 255 )
		hiba( "kiskepben size > 255!" );
	hossz = ysize*256l;
	{ tomb = NEW(unsigned char*) unsigned char[unsigned(hossz)]; }
	if( !tomb )
		uzenet( "memory!" );
	for( int y = 0; y < ysize; y++ )
		for( int x = 0; x < xsize; x++ )
			tomb[y*256+x] = ppic->gpixel( x, y );

	DELETE ppic; }
}

kiskep::kiskep( const kiskep* forras, const unsigned char* szinatiras ) {
	if( !forras || !szinatiras )
		hiba( "kiskep masolatnal hianyzo adat!" );

	lyuk = forras->lyuk;
	xsize = forras->xsize;
	ysize = forras->ysize;
	hossz = forras->hossz;

	{ tomb = NEW(unsigned char*) unsigned char[unsigned(hossz)]; }
	if( !tomb )
		uzenet( "memory!" );

	for( int y = 0; y < ysize; y++ ) {
		for( int x = 0; x < xsize; x++ ) {
			unsigned char szin = forras->tomb[y*256+x];
			if( szin != lyuk ) {
				unsigned char ujSzin = szinatiras[szin];
				if( ujSzin != lyuk )
					szin = ujSzin;
			}
			tomb[y*256+x] = szin;
		}
	}
}

kiskep::~kiskep( void ) {
	if( tomb )
		DELETE tomb; }
}
