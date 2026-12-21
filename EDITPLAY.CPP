#include	"all.h"

void editplay( void ) {
	invalidateegesz();
	if( Valtozott || State->editfilenev[0] == 0 || Ptop->hibas )
		if( !tolt_save( 0 ) )
			return;

	if( Ptop->hibas )
		return;

	char utvonal[30];
	strcpy( utvonal, createpath( State->editfilenev, "lev\\" ) );
	palyabe( -1, getbelyeg( utvonal ) );
	int parreplay = 0;
	Korny->prec->erase( 1 );
	lejatszo( Korny->pleiro, &Korny->st, Korny->prec, parreplay );
	Mute = 1;
	nullazhangot();

	mk_emptychar();

	// Visszaallitjuk eredeti allapotot:
	setresdd( 4 ); // 640x480
	Korny->pal_editor->set();
	initmou( 640, 480 );
	setresolmou( 4 );

	// Megprobaljuk kozepre hozni egeret:
	for( int i = 0; i < 1000; i++ )
		getmou( &Moux, &Mouy );
	int mmx = 300;
	int mmy = 255;
	Moux = mmx;
	Mouy = mmy;
	setmou( mmx, mmy );
	Moux = mmx;
	Mouy = mmy;
}



