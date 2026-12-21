#include <windows.h>
extern HWND GhWnd;
extern int WindowedMode;

static int WinMouseWidth = 640;
static int WinMouseHeight = 480;
static int WinMouseScreenWidth = 640;
static int WinMouseScreenHeight = 480;
static int WinMouseLastX = -1;
static int WinMouseLastY = -1;

void initmou( int xsize, int ysize ) {
	WinMouseWidth = xsize > 0 ? xsize : 640;
	WinMouseHeight = ysize > 0 ? ysize : 480;
	WinMouseLastX = -1;
	WinMouseLastY = -1;
}

int getmou( int* px, int* py ) {
	POINT p;
	if( !GetCursorPos( &p ) )
		return 0;

	int coordWidth = WinMouseScreenWidth;
	int coordHeight = WinMouseScreenHeight;

	if( WindowedMode ) {
		ScreenToClient( GhWnd, &p );

		RECT client;
		GetClientRect( GhWnd, &client );
		coordWidth = client.right - client.left;
		coordHeight = client.bottom - client.top;
	}

	int x = (int)((long long)p.x * WinMouseWidth / coordWidth);
	int y = (int)((long long)p.y * WinMouseHeight / coordHeight);

	if( x < 0 )
		x = 0;
	if( x >= WinMouseWidth )
		x = WinMouseWidth - 1;
	if( y < 0 )
		y = 0;
	if( y >= WinMouseHeight )
		y = WinMouseHeight - 1;

	int moved = x != WinMouseLastX || y != WinMouseLastY;
	WinMouseLastX = x;
	WinMouseLastY = y;
	*px = x;
	*py = y;
	return moved;
}

void setmou( int x, int y ) {
	if( x < 0 )
		x = 0;
	if( x >= WinMouseWidth )
		x = WinMouseWidth - 1;
	if( y < 0 )
		y = 0;
	if( y >= WinMouseHeight )
		y = WinMouseHeight - 1;

	int coordWidth = WinMouseScreenWidth;
	int coordHeight = WinMouseScreenHeight;

	if( WindowedMode ) {
		RECT client;
		GetClientRect( GhWnd, &client );
		coordWidth = client.right - client.left;
		coordHeight = client.bottom - client.top;
	}

	POINT p;
	p.x = (int)((long long)x * coordWidth / WinMouseWidth);
	p.y = (int)((long long)y * coordHeight / WinMouseHeight);

	if( WindowedMode )
		ClientToScreen( GhWnd, &p );

	SetCursorPos( p.x, p.y );

	WinMouseLastX = x;
	WinMouseLastY = y;
}

int getbutbmou( void ) {
	return (GetAsyncKeyState( VK_LBUTTON ) & 0x8000) != 0;
}

int getbutjmou( void ) {
	return (GetAsyncKeyState( VK_RBUTTON ) & 0x8000) != 0;
}

void setresolmou( int i ) {
	(void)i;

	WinMouseScreenWidth = GetSystemMetrics( SM_CXSCREEN );
	WinMouseScreenHeight = GetSystemMetrics( SM_CYSCREEN );

	if( WinMouseScreenWidth <= 0 )
		WinMouseScreenWidth = 640;
	if( WinMouseScreenHeight <= 0 )
		WinMouseScreenHeight = 480;
}