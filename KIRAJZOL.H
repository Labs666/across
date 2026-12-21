
// Annak eldontesere, hogy kirajzolando doboz nem log-e ki:
// peldaul: Hatarx1 = 2.0, Hatarx2 = 318.0 (resetkirajzol tolti ki):
extern double   Hatarx1,
				Hatarx2,
				Hatary1,
				Hatary2;

void resetkirajzol( void );

struct st320 {
	vekt2 origo;
	int vxelozo, vyelozo;
	magassag *pmviz, *pmfugg;
};

struct motorallapot {
	kor kor1, kor2, kor4;
	int hatra;
	double ugrasnagysag;
	int ugras1volt;
	double forgas;
	unsigned char almaFelszedve[5130];
};

class palyaleiro;

void kirajzol640( double t, targytomb* pttt, double ugrasnagysag );

extern double Mo_y, Mo_bal, Mo_dx; // 320-hoz
void kirajzol320( st320* pst, double t, palyaleiro* pleiro, int view,
		int timeki, double baljobb, double ugrasnagysag, int ugras1volt,
		double forgas, const motorallapot* masodikMotor = NULL,
		int replayCamera = 0 );

// 640-es uzemmodba valt:
void setgraph( void );
void close640( void );

