#include "w_all.h"
#include <GL/gl.h>
#pragma comment(lib, "opengl32.lib")
extern int WindowedMode;

struct GdiBitmapInfo {
	BITMAPINFOHEADER header;
	RGBQUAD colors[256];
};

static GdiBitmapInfo GdiInfo = {};
static unsigned char* BackBuffer = NULL;
static unsigned char* Mutbuffer[MAX_RES_Y];
static int BufferWidth = 0;
static int BufferHeight = 0;
static int Reswdd = 0;
static int Bufflocked = 0;
static int WindowedWindowPlaced = 0;
static int OpenGLMode = 0;
static HDC OpenGLDC = NULL;
static HGLRC OpenGLRC = NULL;
static GLuint OpenGLTexture = 0;
static GLuint OpenGLPaletteTexture = 0;
static GLuint OpenGLProgram = 0;
static int OpenGLPaletteReady = 0;
static int OpenGLTextureWidth = 0;
static int OpenGLTextureHeight = 0;

typedef GLuint (APIENTRY *PFNGLCREATESHADERPROC_LOCAL)( GLenum );
typedef void (APIENTRY *PFNGLSHADERSOURCEPROC_LOCAL)( GLuint, GLsizei,
		const char* const*, const GLint* );
typedef void (APIENTRY *PFNGLCOMPILESHADERPROC_LOCAL)( GLuint );
typedef void (APIENTRY *PFNGLGETSHADERIVPROC_LOCAL)( GLuint, GLenum, GLint* );
typedef void (APIENTRY *PFNGLDELETESHADERPROC_LOCAL)( GLuint );
typedef GLuint (APIENTRY *PFNGLCREATEPROGRAMPROC_LOCAL)( void );
typedef void (APIENTRY *PFNGLATTACHSHADERPROC_LOCAL)( GLuint, GLuint );
typedef void (APIENTRY *PFNGLLINKPROGRAMPROC_LOCAL)( GLuint );
typedef void (APIENTRY *PFNGLGETPROGRAMIVPROC_LOCAL)( GLuint, GLenum, GLint* );
typedef void (APIENTRY *PFNGLUSEPROGRAMPROC_LOCAL)( GLuint );
typedef void (APIENTRY *PFNGLDELETEPROGRAMPROC_LOCAL)( GLuint );
typedef GLint (APIENTRY *PFNGLGETUNIFORMLOCATIONPROC_LOCAL)( GLuint,
		const char* );
typedef void (APIENTRY *PFNGLUNIFORM1IPROC_LOCAL)( GLint, GLint );
typedef void (APIENTRY *PFNGLACTIVETEXTUREPROC_LOCAL)( GLenum );

static PFNGLCREATESHADERPROC_LOCAL OpenGLCreateShader = NULL;
static PFNGLSHADERSOURCEPROC_LOCAL OpenGLShaderSource = NULL;
static PFNGLCOMPILESHADERPROC_LOCAL OpenGLCompileShader = NULL;
static PFNGLGETSHADERIVPROC_LOCAL OpenGLGetShaderiv = NULL;
static PFNGLDELETESHADERPROC_LOCAL OpenGLDeleteShader = NULL;
static PFNGLCREATEPROGRAMPROC_LOCAL OpenGLCreateProgram = NULL;
static PFNGLATTACHSHADERPROC_LOCAL OpenGLAttachShader = NULL;
static PFNGLLINKPROGRAMPROC_LOCAL OpenGLLinkProgram = NULL;
static PFNGLGETPROGRAMIVPROC_LOCAL OpenGLGetProgramiv = NULL;
static PFNGLUSEPROGRAMPROC_LOCAL OpenGLUseProgram = NULL;
static PFNGLDELETEPROGRAMPROC_LOCAL OpenGLDeleteProgram = NULL;
static PFNGLGETUNIFORMLOCATIONPROC_LOCAL OpenGLGetUniformLocation = NULL;
static PFNGLUNIFORM1IPROC_LOCAL OpenGLUniform1i = NULL;
static PFNGLACTIVETEXTUREPROC_LOCAL OpenGLActiveTexture = NULL;

#define GL_FRAGMENT_SHADER_LOCAL 0x8B30
#define GL_COMPILE_STATUS_LOCAL 0x8B81
#define GL_LINK_STATUS_LOCAL 0x8B82
#define GL_TEXTURE0_LOCAL 0x84C0

static PROC getOpenGLProc( const char* name ) {
	PROC proc = wglGetProcAddress( name );
	if( !proc || proc == (PROC)1 || proc == (PROC)2 ||
			proc == (PROC)3 || proc == (PROC)-1 ) {
		HMODULE module = GetModuleHandleA( "opengl32.dll" );
		if( module )
			proc = GetProcAddress( module, name );
	}
	return proc;
}

static int initOpenGLShader( void ) {
	OpenGLCreateShader = (PFNGLCREATESHADERPROC_LOCAL)
			getOpenGLProc( "glCreateShader" );
	OpenGLShaderSource = (PFNGLSHADERSOURCEPROC_LOCAL)
			getOpenGLProc( "glShaderSource" );
	OpenGLCompileShader = (PFNGLCOMPILESHADERPROC_LOCAL)
			getOpenGLProc( "glCompileShader" );
	OpenGLGetShaderiv = (PFNGLGETSHADERIVPROC_LOCAL)
			getOpenGLProc( "glGetShaderiv" );
	OpenGLDeleteShader = (PFNGLDELETESHADERPROC_LOCAL)
			getOpenGLProc( "glDeleteShader" );
	OpenGLCreateProgram = (PFNGLCREATEPROGRAMPROC_LOCAL)
			getOpenGLProc( "glCreateProgram" );
	OpenGLAttachShader = (PFNGLATTACHSHADERPROC_LOCAL)
			getOpenGLProc( "glAttachShader" );
	OpenGLLinkProgram = (PFNGLLINKPROGRAMPROC_LOCAL)
			getOpenGLProc( "glLinkProgram" );
	OpenGLGetProgramiv = (PFNGLGETPROGRAMIVPROC_LOCAL)
			getOpenGLProc( "glGetProgramiv" );
	OpenGLUseProgram = (PFNGLUSEPROGRAMPROC_LOCAL)
			getOpenGLProc( "glUseProgram" );
	OpenGLDeleteProgram = (PFNGLDELETEPROGRAMPROC_LOCAL)
			getOpenGLProc( "glDeleteProgram" );
	OpenGLGetUniformLocation = (PFNGLGETUNIFORMLOCATIONPROC_LOCAL)
			getOpenGLProc( "glGetUniformLocation" );
	OpenGLUniform1i = (PFNGLUNIFORM1IPROC_LOCAL)
			getOpenGLProc( "glUniform1i" );
	OpenGLActiveTexture = (PFNGLACTIVETEXTUREPROC_LOCAL)
			getOpenGLProc( "glActiveTexture" );

	if( !OpenGLCreateShader || !OpenGLShaderSource ||
			!OpenGLCompileShader || !OpenGLGetShaderiv ||
			!OpenGLDeleteShader || !OpenGLCreateProgram ||
			!OpenGLAttachShader || !OpenGLLinkProgram ||
			!OpenGLGetProgramiv || !OpenGLUseProgram ||
			!OpenGLDeleteProgram || !OpenGLGetUniformLocation ||
			!OpenGLUniform1i || !OpenGLActiveTexture )
		return 0;

	static const char* fragmentSource =
		"#version 110\n"
		"uniform sampler2D indexedTexture;\n"
		"uniform sampler2D paletteTexture;\n"
		"void main() {\n"
		"  float index = texture2D(indexedTexture, gl_TexCoord[0].st).r;\n"
		"  float x = (floor(index * 255.0 + 0.5) + 0.5) / 256.0;\n"
		"  gl_FragColor = texture2D(paletteTexture, vec2(x, 0.5));\n"
		"}\n";

	GLuint shader = OpenGLCreateShader( GL_FRAGMENT_SHADER_LOCAL );
	if( !shader )
		return 0;
	OpenGLShaderSource( shader, 1, &fragmentSource, NULL );
	OpenGLCompileShader( shader );
	GLint compiled = 0;
	OpenGLGetShaderiv( shader, GL_COMPILE_STATUS_LOCAL, &compiled );
	if( !compiled ) {
		OpenGLDeleteShader( shader );
		return 0;
	}

	OpenGLProgram = OpenGLCreateProgram();
	if( !OpenGLProgram ) {
		OpenGLDeleteShader( shader );
		return 0;
	}
	OpenGLAttachShader( OpenGLProgram, shader );
	OpenGLLinkProgram( OpenGLProgram );
	OpenGLDeleteShader( shader );
	GLint linked = 0;
	OpenGLGetProgramiv( OpenGLProgram, GL_LINK_STATUS_LOCAL, &linked );
	if( !linked ) {
		OpenGLDeleteProgram( OpenGLProgram );
		OpenGLProgram = 0;
		return 0;
	}

	OpenGLUseProgram( OpenGLProgram );
	GLint indexedLocation = OpenGLGetUniformLocation(
			OpenGLProgram, "indexedTexture" );
	GLint paletteLocation = OpenGLGetUniformLocation(
			OpenGLProgram, "paletteTexture" );
	if( indexedLocation < 0 || paletteLocation < 0 ) {
		OpenGLUseProgram( 0 );
		OpenGLDeleteProgram( OpenGLProgram );
		OpenGLProgram = 0;
		return 0;
	}
	OpenGLUniform1i( indexedLocation, 0 );
	OpenGLUniform1i( paletteLocation, 1 );
	OpenGLUseProgram( 0 );
	return 1;
}

static void setgdisize( int width, int height ) {
	GdiInfo.header.biSize = sizeof( BITMAPINFOHEADER );
	GdiInfo.header.biWidth = width;
	GdiInfo.header.biHeight = height; // pozitív: bottom-up DIB
	GdiInfo.header.biPlanes = 1;
	GdiInfo.header.biBitCount = 8;
	GdiInfo.header.biCompression = BI_RGB;
	GdiInfo.header.biSizeImage = width * height;
	GdiInfo.header.biClrUsed = 256;
	GdiInfo.header.biClrImportant = 256;
}

void ddfinish( void ) {
	if( OpenGLRC ) {
		if( OpenGLDC )
			wglMakeCurrent( OpenGLDC, OpenGLRC );

		if( OpenGLTexture )
			glDeleteTextures( 1, &OpenGLTexture );
		if( OpenGLPaletteTexture )
			glDeleteTextures( 1, &OpenGLPaletteTexture );
		if( OpenGLProgram && OpenGLDeleteProgram )
			OpenGLDeleteProgram( OpenGLProgram );

		wglMakeCurrent( NULL, NULL );
		wglDeleteContext( OpenGLRC );
		OpenGLRC = NULL;
	}

	if( OpenGLDC ) {
		ReleaseDC( GhWnd, OpenGLDC );
		OpenGLDC = NULL;
	}

	OpenGLTexture = 0;
	OpenGLPaletteTexture = 0;
	OpenGLProgram = 0;
	OpenGLPaletteReady = 0;
	OpenGLTextureWidth = 0;
	OpenGLTextureHeight = 0;
	OpenGLMode = 0;

	delete[] BackBuffer;
	BackBuffer = NULL;
	BufferWidth = 0;
	BufferHeight = 0;
	Reswdd = 0;
	Bufflocked = 0;
}

void setresdd( int res ) {
	if( Reswdd == res )
		return;

	int width = 0;
	int height = 0;

	if( res == 1 ) {
		width = 320;
		height = 200;
	}
	else if( res == 2 ) {
		width = 320;
		height = 240;
	}
	else if( res == 3 ) {
		width = 640;
		height = 400;
	}
	else if( res == 4 ) {
		width = 640;
		height = 480;
	}
	else if( res == 5 ) {
		width = 1600;
		height = 900;
	}
	else if( res == 6 ) {
		width = 1920;
		height = 1080;
	}
	else if( res == 7 ) {
		width = 1360;
		height = 768;
	}
	else {
		hiba( "setresdd-ben ervenytelen felbontas!" );
	}

	if( Bufflocked )
		hiba( "setresdd-ben Bufflocked!" );

	delete[] BackBuffer;
	BackBuffer = new unsigned char[width * height];

	BufferWidth = width;
	BufferHeight = height;
	Reswdd = res;

	for( int y = 0; y < height; y++ )
		Mutbuffer[y] = BackBuffer + y * width;

	setgdisize( width, height );
if( WindowedMode ) {
	if( width == 1920 && height == 1080 ) {
		RECT oldWindow;
		GetWindowRect( GhWnd, &oldWindow );

		int x = oldWindow.left;
		int y = oldWindow.top;
		int screenWidth = GetSystemMetrics( SM_CXSCREEN );
		int screenHeight = GetSystemMetrics( SM_CYSCREEN );

		if( x + width > screenWidth )
			x = screenWidth - width;
		if( y + height > screenHeight )
			y = screenHeight - height;
		if( x < 0 )
			x = 0;
		if( y < 0 )
			y = 0;

		SetWindowLongPtr( GhWnd, GWL_STYLE, WS_POPUP );
		SetWindowPos(
			GhWnd,
			HWND_TOP,
			x, y,
			width, height,
			SWP_SHOWWINDOW | SWP_FRAMECHANGED
		);
	}
	else {
	SetWindowLongPtr( GhWnd, GWL_STYLE, WS_OVERLAPPEDWINDOW );

	RECT workArea;
	if( !SystemParametersInfo(
			SPI_GETWORKAREA, 0, &workArea, 0 ) ) {
		workArea.left = 0;
		workArea.top = 0;
		workArea.right = GetSystemMetrics( SM_CXSCREEN );
		workArea.bottom = GetSystemMetrics( SM_CYSCREEN );
	}

	int workWidth = workArea.right - workArea.left;
	int workHeight = workArea.bottom - workArea.top;

	RECT fullRect = { 0, 0, width, height };
	AdjustWindowRect( &fullRect, WS_OVERLAPPEDWINDOW, FALSE );

	int frameWidth = fullRect.right - fullRect.left - width;
	int frameHeight = fullRect.bottom - fullRect.top - height;
	int maxClientWidth = workWidth - frameWidth;
	int maxClientHeight = workHeight - frameHeight;

	double scaleX = (double)maxClientWidth / width;
	double scaleY = (double)maxClientHeight / height;
	double scale = scaleX < scaleY ? scaleX : scaleY;
	if( scale > 1.0 )
		scale = 1.0;

	int clientWidth = (int)(width * scale);
	int clientHeight = (int)(height * scale);

	RECT windowRect = { 0, 0, clientWidth, clientHeight };
	AdjustWindowRect( &windowRect, WS_OVERLAPPEDWINDOW, FALSE );

	int windowWidth = windowRect.right - windowRect.left;
	int windowHeight = windowRect.bottom - windowRect.top;

	RECT oldWindow;
	GetWindowRect( GhWnd, &oldWindow );

	int x;
	int y;
	if( !WindowedWindowPlaced ) {
		x = workArea.left + (workWidth - windowWidth) / 2;
		y = workArea.top + (workHeight - windowHeight) / 2;
	}
	else {
		x = oldWindow.left;
		y = oldWindow.top;
	}

	if( x + windowWidth > workArea.right )
		x = workArea.right - windowWidth;
	if( y + windowHeight > workArea.bottom )
		y = workArea.bottom - windowHeight;
	if( x < workArea.left )
		x = workArea.left;
	if( y < workArea.top )
		y = workArea.top;

	SetWindowPos(
		GhWnd,
		HWND_TOP,
		x, y,
		windowWidth, windowHeight,
		SWP_SHOWWINDOW | SWP_FRAMECHANGED
	);

	WindowedWindowPlaced = 1;
}
}
}

void ddinit( void ) {
	int screenWidth = GetSystemMetrics( SM_CXSCREEN );
	int screenHeight = GetSystemMetrics( SM_CYSCREEN );

	if( !WindowedMode ) {
		SetWindowPos(
			GhWnd,
			HWND_TOP,
			0, 0,
			screenWidth, screenHeight,
			SWP_SHOWWINDOW
		);
	}
	OpenGLMode = access( "opengl.inf", 0 ) == 0;

	if( OpenGLMode ) {
		OpenGLDC = GetDC( GhWnd );

		if( !OpenGLDC )
			OpenGLMode = 0;

		if( OpenGLMode ) {
			PIXELFORMATDESCRIPTOR pfd = {};
			pfd.nSize = sizeof( pfd );
			pfd.nVersion = 1;
			pfd.dwFlags = PFD_DRAW_TO_WINDOW |
					PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
			pfd.iPixelType = PFD_TYPE_RGBA;
			pfd.cColorBits = 32;
			pfd.cAlphaBits = 8;
			pfd.iLayerType = PFD_MAIN_PLANE;

			int pixelFormat = ChoosePixelFormat( OpenGLDC, &pfd );

			if( !pixelFormat ||
					!SetPixelFormat( OpenGLDC, pixelFormat, &pfd ) )
				OpenGLMode = 0;
		}

		if( OpenGLMode ) {
			OpenGLRC = wglCreateContext( OpenGLDC );

			if( !OpenGLRC ||
					!wglMakeCurrent( OpenGLDC, OpenGLRC ) )
				hiba( "OpenGL inicializalasa nem sikerult!" );
			if( !initOpenGLShader() )
				hiba( "OpenGL shader inicializalasa nem sikerult!" );

			typedef BOOL (WINAPI *WglSwapIntervalProc)( int );
		WglSwapIntervalProc swapInterval =
				(WglSwapIntervalProc)getOpenGLProc(
						"wglSwapIntervalEXT" );
		if( swapInterval )
			swapInterval( 0 );
		}

		if( !OpenGLMode && OpenGLDC ) {
			ReleaseDC( GhWnd, OpenGLDC );
			OpenGLDC = NULL;
		}
	}
	setresdd( 3 );
}

unsigned char** lockbackbuffer( int* pxs, int* pys ) {
	if( Bufflocked )
		hiba( "lockbackbuffer-ben Bufflocked!" );

	if( !BackBuffer )
		hiba( "lockbackbuffer-ben nincs BackBuffer!" );

	Bufflocked = 1;
	*pxs = BufferWidth;
	*pys = BufferHeight;
	return Mutbuffer;
}

static void drawopengl( void ) {
	RECT client;
	GetClientRect( GhWnd, &client );

	int clientWidth = client.right - client.left;
	int clientHeight = client.bottom - client.top;
	if( clientWidth <= 0 || clientHeight <= 0 )
		return;

	if( !wglMakeCurrent( OpenGLDC, OpenGLRC ) )
		return;

	int destWidth;
	int destHeight;

	if( (long long)clientWidth * BufferHeight
			<= (long long)clientHeight * BufferWidth ) {
		destWidth = clientWidth;
		destHeight = (int)((long long)clientWidth
				* BufferHeight / BufferWidth);
	}
	else {
		destHeight = clientHeight;
		destWidth = (int)((long long)clientHeight
				* BufferWidth / BufferHeight);
	}

	int destX = (clientWidth - destWidth) / 2;
	int destY = (clientHeight - destHeight) / 2;
	int bottomY = clientHeight - destY - destHeight;

	unsigned char palettePixels[256 * 4];
	for( int i = 0; i < 256; i++ ) {
		palettePixels[i * 4] = GdiInfo.colors[i].rgbRed;
		palettePixels[i * 4 + 1] = GdiInfo.colors[i].rgbGreen;
		palettePixels[i * 4 + 2] = GdiInfo.colors[i].rgbBlue;
		palettePixels[i * 4 + 3] = 255;
	}

	glViewport( 0, 0, clientWidth, clientHeight );
	glClearColor( 0.0f, 0.0f, 0.0f, 1.0f );
	glClear( GL_COLOR_BUFFER_BIT );

	glMatrixMode( GL_PROJECTION );
	glLoadIdentity();
	glOrtho( 0, clientWidth, 0, clientHeight, -1, 1 );

	glMatrixMode( GL_MODELVIEW );
	glLoadIdentity();

	if( !OpenGLTexture )
		glGenTextures( 1, &OpenGLTexture );
	if( !OpenGLPaletteTexture )
		glGenTextures( 1, &OpenGLPaletteTexture );

	glPixelStorei( GL_UNPACK_ALIGNMENT, 1 );
	OpenGLActiveTexture( GL_TEXTURE0_LOCAL );
	glEnable( GL_TEXTURE_2D );
	glBindTexture( GL_TEXTURE_2D, OpenGLTexture );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP );

	if( OpenGLTextureWidth != BufferWidth ||
			OpenGLTextureHeight != BufferHeight ) {
		glTexImage2D( GL_TEXTURE_2D, 0, GL_LUMINANCE,
				BufferWidth, BufferHeight, 0,
				GL_LUMINANCE, GL_UNSIGNED_BYTE, NULL );
		OpenGLTextureWidth = BufferWidth;
		OpenGLTextureHeight = BufferHeight;
	}

	glTexSubImage2D( GL_TEXTURE_2D, 0, 0, 0,
			BufferWidth, BufferHeight,
			GL_LUMINANCE, GL_UNSIGNED_BYTE, BackBuffer );

	OpenGLActiveTexture( GL_TEXTURE0_LOCAL + 1 );
	glEnable( GL_TEXTURE_2D );
	glBindTexture( GL_TEXTURE_2D, OpenGLPaletteTexture );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP );
	if( !OpenGLPaletteReady ) {
		glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, 256, 1, 0,
				GL_RGBA, GL_UNSIGNED_BYTE, NULL );
		OpenGLPaletteReady = 1;
	}
	glTexSubImage2D( GL_TEXTURE_2D, 0, 0, 0, 256, 1,
		GL_RGBA, GL_UNSIGNED_BYTE, palettePixels );

	OpenGLActiveTexture( GL_TEXTURE0_LOCAL );
	OpenGLUseProgram( OpenGLProgram );
	glBegin( GL_QUADS );
	glTexCoord2f( 0.0f, 0.0f );
	glVertex2i( destX, bottomY );
	glTexCoord2f( 1.0f, 0.0f );
	glVertex2i( destX + destWidth, bottomY );
	glTexCoord2f( 1.0f, 1.0f );
	glVertex2i( destX + destWidth, bottomY + destHeight );
	glTexCoord2f( 0.0f, 1.0f );
	glVertex2i( destX, bottomY + destHeight );
	glEnd();

	OpenGLUseProgram( 0 );
	OpenGLActiveTexture( GL_TEXTURE0_LOCAL + 1 );
	glDisable( GL_TEXTURE_2D );
	OpenGLActiveTexture( GL_TEXTURE0_LOCAL );
	glDisable( GL_TEXTURE_2D );
	SwapBuffers( OpenGLDC );
}

void unlockbackbuffer( void ) {
	if( !Bufflocked )
		hiba( "unlockbackbuffer-ben !Bufflocked!" );

	Bufflocked = 0;

	if( OpenGLMode ) {
		drawopengl();
	}
	else {
		HDC hdc = GetDC( GhWnd );
	if( !hdc )
		hiba( "GetDC nem sikerult!" );

	RECT client;
	GetClientRect( GhWnd, &client );

	int clientWidth = client.right - client.left;
	int clientHeight = client.bottom - client.top;
	int destWidth;
	int destHeight;

	if( (long long)clientWidth * BufferHeight
			<= (long long)clientHeight * BufferWidth ) {
		destWidth = clientWidth;
		destHeight = (int)((long long)clientWidth
				* BufferHeight / BufferWidth);
	}
	else {
		destHeight = clientHeight;
		destWidth = (int)((long long)clientHeight
			* BufferWidth / BufferHeight);
	}

	int destX = (clientWidth - destWidth) / 2;
	int destY = (clientHeight - destHeight) / 2;

	SetStretchBltMode( hdc, COLORONCOLOR );

	StretchDIBits(
		hdc,
		destX, destY,
		destWidth, destHeight,
		0, 0,
		BufferWidth, BufferHeight,
		BackBuffer,
		(BITMAPINFO*)&GdiInfo,
		DIB_RGB_COLORS,
		SRCCOPY
	);

	HBRUSH blackBrush = (HBRUSH)GetStockObject( BLACK_BRUSH );
	RECT bar;

	if( destY > 0 ) {
		bar.left = 0;
		bar.top = 0;
		bar.right = clientWidth;
		bar.bottom = destY;
		FillRect( hdc, &bar, blackBrush );
	}

	if( destY + destHeight < clientHeight ) {
		bar.left = 0;
		bar.top = destY + destHeight;
		bar.right = clientWidth;
		bar.bottom = clientHeight;
		FillRect( hdc, &bar, blackBrush );
	}

	if( destX > 0 ) {
		bar.left = 0;
		bar.top = destY;
		bar.right = destX;
		bar.bottom = destY + destHeight;
		FillRect( hdc, &bar, blackBrush );
	}

	if( destX + destWidth < clientWidth ) {
		bar.left = destX + destWidth;
		bar.top = destY;
		bar.right = clientWidth;
		bar.bottom = destY + destHeight;
		FillRect( hdc, &bar, blackBrush );
	}

		ReleaseDC( GhWnd, hdc );
	}
}

// Paletta

ddpal::ddpal( unsigned char* tomb ) {
	memcpy( this->tomb, tomb, 768 );
}

ddpal::~ddpal( void ) {
}

void ddpal::set( void ) {
	for( int i = 0; i < 256; i++ ) {
		GdiInfo.colors[i].rgbRed =
			(unsigned char)( tomb[3 * i] << 2 );
		GdiInfo.colors[i].rgbGreen =
			(unsigned char)( tomb[3 * i + 1] << 2 );
		GdiInfo.colors[i].rgbBlue =
			(unsigned char)( tomb[3 * i + 2] << 2 );
		GdiInfo.colors[i].rgbReserved = 0;
	}
}
