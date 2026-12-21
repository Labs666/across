#include "w_all.h"
#include "../HANG.H"

static const int HangpufferekSzama = 3;

static HWAVEOUT Hangkimenet = NULL;
static WAVEHDR Hangfejlec[HangpufferekSzama] = {};
static short Hangpuffer[HangpufferekSzama][AUDIO_SAMPLES];
static volatile LONG Leallas = 1;

static void CALLBACK waveout_callback(
	HWAVEOUT kimenet,
	UINT uzenet,
	DWORD_PTR instance,
	DWORD_PTR param1,
	DWORD_PTR param2 ) {
	if( uzenet != WOM_DONE )
		return;

	WAVEHDR* fejlec = (WAVEHDR*)param1;
	if( !fejlec || InterlockedCompareExchange( &Leallas, 0, 0 ) )
		return;

	memset( fejlec->lpData, 0, fejlec->dwBufferLength );
	callbackhang( (short*)fejlec->lpData, NULL );

	if( !InterlockedCompareExchange( &Leallas, 0, 0 ) )
		waveOutWrite( kimenet, fejlec, sizeof( WAVEHDR ) );
}

void init_sound( void ) {
	WAVEFORMATEX format = {};
	format.wFormatTag = WAVE_FORMAT_PCM;
	format.nChannels = 1;
	format.nSamplesPerSec = 11025;
	format.wBitsPerSample = 16;
	format.nBlockAlign = 2;
	format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;
	format.cbSize = 0;

	InterlockedExchange( &Leallas, 0 );

	if( waveOutOpen(
			&Hangkimenet,
			WAVE_MAPPER,
			&format,
			(DWORD_PTR)waveout_callback,
			0,
			CALLBACK_FUNCTION ) != MMSYSERR_NOERROR )
		hiba( "waveOutOpen failed!" );

	for( int i = 0; i < HangpufferekSzama; i++ ) {
		Hangfejlec[i] = {};
		Hangfejlec[i].lpData = (LPSTR)Hangpuffer[i];
		Hangfejlec[i].dwBufferLength = sizeof( Hangpuffer[i] );

		if( waveOutPrepareHeader(
				Hangkimenet,
				&Hangfejlec[i],
				sizeof( WAVEHDR ) ) != MMSYSERR_NOERROR )
			hiba( "waveOutPrepareHeader failed!" );

		memset( Hangpuffer[i], 0, sizeof( Hangpuffer[i] ) );
		callbackhang( Hangpuffer[i], NULL );

		if( waveOutWrite(
				Hangkimenet,
				&Hangfejlec[i],
				sizeof( WAVEHDR ) ) != MMSYSERR_NOERROR )
			hiba( "waveOutWrite failed!" );
	}
}

void finish_sound( void ) {
	if( !Hangkimenet )
		return;

	InterlockedExchange( &Leallas, 1 );
	waveOutReset( Hangkimenet );

	for( int i = 0; i < HangpufferekSzama; i++ ) {
		MMRESULT eredmeny;
		do {
			eredmeny = waveOutUnprepareHeader(
					Hangkimenet,
					&Hangfejlec[i],
					sizeof( WAVEHDR ) );
			if( eredmeny == WAVERR_STILLPLAYING )
				Sleep( 1 );
		} while( eredmeny == WAVERR_STILLPLAYING );
	}

	waveOutClose( Hangkimenet );
	Hangkimenet = NULL;
}