#pragma once

#include <cmath>

// Three short voiced vowels for the shop's customers. Formants are in Hz.
namespace S47MidnightSyllable
{
	constexpr int Rate=22050, Frames=2600;

	inline void Render(float* Out,int Vowel)
	{
		constexpr double Formants[][3]={{720.,1200.,2600.},{420.,1850.,2500.},{380.,900.,2300.}};
		constexpr double Width[]={100.,145.,240.}, Strength[]={1.,.67,.22};
		constexpr double F0=145., Tau=6.283185307179586;
		double Weight[22]={};
		for(int H=1;H<=21;++H)
		{
			for(int K=0;K<3;++K)
			{
				const double D=(H*F0-Formants[Vowel][K])/Width[K];
				Weight[H]+=Strength[K]/(1.+D*D);
			}
			Weight[H]/=std::sqrt(double(H));
		}
		for(int I=0;I<Frames;++I)
		{
			const double U=I/double(Frames-1);
			const double Phase=Tau*F0*Frames/Rate*(U+.045*U*(1.-U));
			double Tone=.23*std::sin(Phase);
			const double Open=std::fmin(1.,U*5.);
			for(int H=1;H<=21;++H) Tone+=Open*Weight[H]*std::sin(H*Phase);
			const double Attack=std::fmin(1.,U*8.), Release=std::fmin(1.,(1.-U)*3.4);
			Out[I]=float(.47*Tone*Attack*Release*Release);
		}
	}
}
